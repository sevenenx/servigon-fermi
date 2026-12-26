; fermi_disp_dp_p4.inc - fdp_program_activesym implementation

; void fdp_program_activesym(gpu, sor_idx, lanes, bw, ef, pclk_khz,
;                            hblank=[rbp+16], vblank=[rbp+24])
; Locals (5 callee=40B, sub rsp, 72 -> 112B aligned):
;  [rsp+0]=soff, [rsp+4]=link_kbps, [rsp+8]=lanes, [rsp+12]=ef,
;  [rsp+16]=pclk_khz, [rsp+20]=hblank, [rsp+24]=vblank, [rsp+32]=ratio(8B),
;  [rsp+40]=btu, [rsp+44]=bvi, [rsp+48]=bvf, [rsp+52]=bva, [rsp+56]=bdiff
pfunc fdp_program_activesym
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72
    test rdi, rdi
    jz .ret
    movzx edx, dl               ; lanes
    movzx ecx, cl               ; bw
    test edx, edx
    jz .ret
    test ecx, ecx
    jz .ret
    test r9d, r9d               ; pclk_khz
    jz .ret
    cmp esi, 1
    jb .ret
    cmp esi, 3
    ja .ret
    mov rbx, rdi                ; gpu
    shl esi, 11                 ; soff = sor_idx * 0x800
    mov [rsp], esi
    imul eax, ecx, 27000        ; link_kbps = bw * 27000
    mov [rsp + 4], eax
    mov [rsp + 8], edx          ; lanes
    mov [rsp + 12], r8d         ; ef
    mov [rsp + 16], r9d         ; pclk_khz
    mov r10d, [rbp + 16]        ; hblank
    mov r11d, [rbp + 24]        ; vblank
    mov [rsp + 20], r10d
    mov [rsp + 24], r11d
    ; rate = (pclk_khz * 3) / lanes; ratio = (rate * 100000) / link_kbps
    mov eax, r9d
    imul rax, rax, 3
    xor edx, edx
    mov ecx, [rsp + 8]
    div rcx                     ; rate
    imul rax, rax, 100000
    xor edx, edx
    mov ecx, [rsp + 4]          ; link_kbps
    div rcx                     ; ratio
    mov [rsp + 32], rax
    mov r12, rax                ; r12 = ratio
    mov dword [rsp + 40], 64    ; btu = 64
    mov dword [rsp + 44], 0     ; bvi = 0
    mov dword [rsp + 48], 0     ; bvf = 0
    mov dword [rsp + 52], 0     ; bva = 0
    mov dword [rsp + 56], 6400000 ; bdiff = 6400000
    mov r13d, 64                ; tu = 64..32
.tu_l:
    cmp r13d, 32
    jb .tu_done
    mov rax, r12
    imul rax, r13               ; ratio * tu
    mov r14d, eax               ; tv = (uint32_t)(ratio * tu)
    mov eax, r14d
    xor edx, edx
    mov ecx, 100000
    div ecx                     ; eax = vi, edx = diff
    mov r8d, eax                ; vi
    mov r9d, edx                ; diff
    imul r10d, eax, 100000      ; calc = vi * 100000
    xor r11d, r11d              ; vf = 0
    xor r15d, r15d              ; va = 0
    cmp r9d, 50000
    jb .chk_diff_nz
    mov ecx, 100000
    sub ecx, r9d
    mov eax, 100000
    xor edx, edx
    div ecx                     ; vf = 100000 / (100000 - diff)
    mov r11d, eax
    cmp r11d, 15
    ja .vf_gt15
    mov r15d, 1                 ; va = 1
    mov eax, 100000
    xor edx, edx
    div r11d
    mov ecx, 100000
    sub ecx, eax
    add r10d, ecx               ; calc += 100000 - (100000 / vf)
    jmp .chk_best
.vf_gt15:
    xor r15d, r15d              ; va = 0
    mov r11d, 1                 ; vf = 1
    add r10d, 100000
    jmp .chk_best
.chk_diff_nz:
    test r9d, r9d
    jz .chk_vi_nz
    mov eax, 100000
    xor edx, edx
    div r9d
    mov r11d, eax
    cmp r11d, 15
    jbe .vf_ok
    mov r11d, 15
.vf_ok:
    mov eax, 100000
    xor edx, edx
    div r11d
    add r10d, eax
    jmp .chk_best
.chk_vi_nz:
    test r8d, r8d
    jz .chk_best
    xor r15d, r15d
    mov r11d, 1
    dec r8d
.chk_best:
    cmp r10d, r14d
    jb .tu_next
    mov eax, r10d
    sub eax, r14d
    cmp eax, [rsp + 56]
    jae .tu_next
    mov [rsp + 56], eax         ; bdiff
    mov [rsp + 40], r13d        ; btu
    mov [rsp + 44], r8d         ; bvi
    mov [rsp + 48], r11d        ; bvf
    mov [rsp + 52], r15d        ; bva
.tu_next:
    dec r13d
    jmp .tu_l

include 'fermi_disp_dp_p4b.inc'
