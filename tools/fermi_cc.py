"""Zero-dependency Python-AST -> Native GF108M (sm_21) 64-bit SASS Compiler v2.
Supports 1D/2D/multi-output kernels, constant folding, FFMA fusion, sum_range.
CB0(1D): out0(0), a(8), b(16), c(24), n(32), k0..k5(36..56), out1(64)
CB0(2D): out0(0), a(8), b(16), c(24), W(32), H(36), k0..k5(40..60)
"""
import sys
sys.dont_write_bytecode = True

import ast
import math
import struct
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import fermi_sass_emit as se


def _fold(node: ast.AST) -> ast.AST:
    """Compile-time constant folding on FP32 AST subexpressions."""
    if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
        op = _fold(node.operand)
        if isinstance(op, ast.Constant) and isinstance(op.value, (int, float)):
            return ast.Constant(-float(op.value))
        return ast.UnaryOp(node.op, op)
    if isinstance(node, ast.BinOp):
        l, r = _fold(node.left), _fold(node.right)
        if isinstance(l, ast.Constant) and isinstance(r, ast.Constant):
            lv, rv = float(l.value), float(r.value)
            if isinstance(node.op, ast.Add): return ast.Constant(lv + rv)
            if isinstance(node.op, ast.Sub): return ast.Constant(lv - rv)
            if isinstance(node.op, ast.Mult): return ast.Constant(lv * rv)
            if isinstance(node.op, ast.Div) and rv != 0.0: return ast.Constant(lv / rv)
        return ast.BinOp(l, node.op, r)
    if isinstance(node, ast.Call):
        return ast.Call(node.func, [_fold(a) for a in node.args], [])
    return node


class _Emitter:
    """AST-to-SASS lowerer with constant folding, FFMA fusion & unrolled reductions."""

    def __init__(self, used: set[str], mode_2d: bool = False) -> None:
        self.ins: list[int] = []
        self.next_reg = 16
        self.env: dict[str, int] = {}
        self.kbase = 0x28 if mode_2d else 0x24
        if not mode_2d:
            self.ins += [
                se.s2r(0, 0x25), se.s2r(1, 0x29), se.s2r(2, 0x21), se.imad(0, 0, 1, 2),
                se.ldc32(1, 0x20), se.isetp_ge(0, 0, 1), se.exit_p(0),
            ]
        else:
            # 2D: r6 = x = ctaid.x*ntid.x+tid.x, r7 = y = ctaid.y*ntid.y+tid.y, r0 = y*W + x
            self.ins += [
                se.s2r(6, 0x25), se.s2r(8, 0x29), se.s2r(9, 0x21), se.imad(6, 6, 8, 9),
                se.s2r(7, 0x26), se.s2r(8, 0x2A), se.s2r(9, 0x22), se.imad(7, 7, 8, 9),
                se.ldc32(8, 0x20), se.isetp_ge(0, 6, 8), se.exit_p(0),
                se.ldc32(9, 0x24), se.isetp_ge(1, 7, 9), se.exit_p(1),
                se.imad(0, 7, 8, 6),
            ]
        self.ins += [se.shl(2, 0, 2), se.shr(3, 0, 30)]  # byte offset r2:r3 = idx * 4
        for name, cb_off, dst in (('a', 0x08, 10), ('b', 0x10, 11), ('c', 0x18, 12)):
            if name in used:
                self.ins += [se.ldc64(4, cb_off), se.iadd_cc(4, 4, 2), se.iadd_x(5, 5, 3), se.ld32(dst, 4)]
                self.env[name] = dst

    def alloc(self) -> int:
        r = self.next_reg
        assert r < 62, 'Expression exceeded sm_21 register budget'
        self.next_reg += 1
        return r

    def _emit_sigmoid(self, x: int) -> int:
        r = self.alloc()
        c_l2e, c_1, t = self.alloc(), self.alloc(), self.alloc()
        self.ins += [
            se.mov32i(c_l2e, se.f32_bits(-1.44269504)), se.mov32i(c_1, se.f32_bits(1.0)),
            se.fmul(t, x, c_l2e), se.preex2(t, t), se.mufu(t, t, 0x08000000),
            se.fadd(t, t, c_1), se.mufu(r, t, 0x10000000),
        ]
        return r

    def _emit_call(self, fn: str, args_ast: list[ast.AST]) -> int:
        if fn == 'sum_range' and len(args_ast) == 2 and isinstance(args_ast[0], ast.Constant):
            n = int(args_ast[0].value)
            acc = self.alloc()
            self.ins.append(se.mov32i(acc, 0))
            for idx in range(n):
                prev = self.env.get('i')
                ri = self.alloc()
                self.ins.append(se.mov32i(ri, se.f32_bits(float(idx))))
                self.env['i'] = ri
                term = self.lower(args_ast[1])
                self.ins.append(se.fadd(acc, acc, term))
                if prev is None: self.env.pop('i', None)
                else: self.env['i'] = prev
            return acc
        args = [self.lower(a) for a in args_ast]
        if fn == 'sigmoid' and len(args) == 1: return self._emit_sigmoid(args[0])
        if fn == 'silu' and len(args) == 1:
            sig, r = self._emit_sigmoid(args[0]), self.alloc()
            self.ins.append(se.fmul(r, args[0], sig)); return r
        if fn == 'tanh' and len(args) == 1:
            t, c2, c1, r = self.alloc(), self.alloc(), self.alloc(), self.alloc()
            self.ins += [se.mov32i(c2, se.f32_bits(2.0)), se.mov32i(c1, se.f32_bits(1.0)), se.fmul(t, args[0], c2)]
            sig = self._emit_sigmoid(t)
            self.ins += [se.fmul(r, sig, c2), se.fadd(r, r, c1, 1 << 8)]  # 2*sigmoid(2x) - 1
            return r
        if fn == 'gelu' and len(args) == 1:
            x, c0, c1, k, t, r = args[0], self.alloc(), self.alloc(), self.alloc(), self.alloc(), self.alloc()
            self.ins += [
                se.mov32i(c0, se.f32_bits(0.044715)), se.mov32i(c1, se.f32_bits(1.0)),
                se.mov32i(k, se.f32_bits(1.59576912)), se.fmul(t, x, x),
                se.ffma(t, t, c0, c1), se.fmul(t, t, x), se.fmul(t, t, k),
            ]
            sig = self._emit_sigmoid(t)
            self.ins.append(se.fmul(r, x, sig)); return r
        r = self.alloc()
        if fn == 'relu' and len(args) == 1: self.ins.append(se.fmax(r, args[0], se.RZ))
        elif fn == 'max' and len(args) == 2: self.ins.append(se.fmax(r, args[0], args[1]))
        elif fn == 'min' and len(args) == 2: self.ins.append(se.fmin(r, args[0], args[1]))
        elif fn == 'abs' and len(args) == 1: self.ins.append(se.fadd(r, args[0], se.RZ, 1 << 7))
        elif fn == 'rcp' and len(args) == 1: self.ins.append(se.mufu(r, args[0], 0x10000000))
        elif fn == 'rsqrt' and len(args) == 1: self.ins.append(se.mufu(r, args[0], 0x14000000))
        elif fn == 'exp2' and len(args) == 1:
            self.ins += [se.preex2(r, args[0]), se.mufu(r, r, 0x08000000)]
        else:
            raise ValueError(f'Unsupported GPU intrinsic: {fn}/{len(args)}')
        return r

    def lower(self, node: ast.AST) -> int:
        if isinstance(node, ast.Constant) and isinstance(node.value, (int, float)):
            r = self.alloc(); self.ins.append(se.mov32i(r, se.f32_bits(float(node.value)))); return r
        if isinstance(node, ast.Name):
            if node.id in self.env: return self.env[node.id]
            kmap = {f'k{j}': self.kbase + j * 4 for j in range(6)}
            if node.id in kmap:
                r = self.alloc(); self.ins.append(se.ldc32(r, kmap[node.id])); self.env[node.id] = r; return r
            raise ValueError(f'Unknown GPU identifier: {node.id}')
        if isinstance(node, ast.UnaryOp) and isinstance(node.op, ast.USub):
            x, r = self.lower(node.operand), self.alloc()
            self.ins.append(se.fadd(r, x, se.RZ, 1 << 9)); return r
        if isinstance(node, ast.BinOp):
            if isinstance(node.op, ast.Add):
                if isinstance(node.left, ast.BinOp) and isinstance(node.left.op, ast.Mult):
                    a, b, c = self.lower(node.left.left), self.lower(node.left.right), self.lower(node.right)
                    r = self.alloc(); self.ins.append(se.ffma(r, a, b, c)); return r
                if isinstance(node.right, ast.BinOp) and isinstance(node.right.op, ast.Mult):
                    a, b, c = self.lower(node.right.left), self.lower(node.right.right), self.lower(node.left)
                    r = self.alloc(); self.ins.append(se.ffma(r, a, b, c)); return r
            lx, rx, r = self.lower(node.left), self.lower(node.right), self.alloc()
            if isinstance(node.op, ast.Add): self.ins.append(se.fadd(r, lx, rx))
            elif isinstance(node.op, ast.Sub): self.ins.append(se.fadd(r, lx, rx, 1 << 8))
            elif isinstance(node.op, ast.Mult): self.ins.append(se.fmul(r, lx, rx))
            elif isinstance(node.op, ast.Div):
                inv = self.alloc(); self.ins += [se.mufu(inv, rx, 0x10000000), se.fmul(r, lx, inv)]
            else:
                raise ValueError(f'Unsupported binary op: {type(node.op).__name__}')
            return r
        if isinstance(node, ast.Call) and isinstance(node.func, ast.Name):
            return self._emit_call(node.func.id, node.args)
        raise ValueError(f'Unsupported AST node: {type(node).__name__}')


def _collect_names(trees: list[ast.AST]) -> set[str]:
    return {n.id for t in trees for n in ast.walk(t) if isinstance(n, ast.Name)}


def compile_elemwise_fp32(expr: str) -> tuple[bytes, int]:
    """Compile a 1D Python FP32 expression into (sm_21 SASS bytes, gpr_count)."""
    tree = _fold(ast.parse(expr, mode='eval').body)
    em = _Emitter(_collect_names([tree]), mode_2d=False)
    res = em.lower(tree)
    em.ins += [se.ldc64(4, 0x00), se.iadd_cc(4, 4, 2), se.iadd_x(5, 5, 3), se.st32(4, res), se.exit_uncond()]
    return struct.pack(f'<{len(em.ins)}Q', *em.ins), max(20, em.next_reg)


def compile_2d_fp32(expr: str) -> tuple[bytes, int]:
    """Compile a 2D (W x H) Python FP32 expression into (sm_21 SASS bytes, gpr_count)."""
    tree = _fold(ast.parse(expr, mode='eval').body)
    em = _Emitter(_collect_names([tree]), mode_2d=True)
    res = em.lower(tree)
    em.ins += [se.ldc64(4, 0x00), se.iadd_cc(4, 4, 2), se.iadd_x(5, 5, 3), se.st32(4, res), se.exit_uncond()]
    return struct.pack(f'<{len(em.ins)}Q', *em.ins), max(20, em.next_reg)


def compile_multi_fp32(expr0: str, expr1: str) -> tuple[bytes, int]:
    """Compile a 2-output fused kernel (out0 @ CB0[0x00], out1 @ CB0[0x40]) -> (bytes, gpr)."""
    t0, t1 = _fold(ast.parse(expr0, mode='eval').body), _fold(ast.parse(expr1, mode='eval').body)
    em = _Emitter(_collect_names([t0, t1]), mode_2d=False)
    r0, r1 = em.lower(t0), em.lower(t1)
    em.ins += [
        se.ldc64(4, 0x00), se.iadd_cc(4, 4, 2), se.iadd_x(5, 5, 3), se.st32(4, r0),
        se.ldc64(4, 0x40), se.iadd_cc(4, 4, 2), se.iadd_x(5, 5, 3), se.st32(4, r1),
        se.exit_uncond(),
    ]
    return struct.pack(f'<{len(em.ins)}Q', *em.ins), max(20, em.next_reg)
