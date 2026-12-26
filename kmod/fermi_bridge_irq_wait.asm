; =============================================================================
; fermi_bridge_irq_wait.asm - Pure FASM2 Ring-0 MSI wait_irq, read & poll
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn _copy_from_user
extrn _copy_to_user
extrn __msecs_to_jiffies
extrn init_wait_entry
extrn prepare_to_wait_event
extrn finish_wait
extrn schedule
extrn schedule_timeout
extrn __x86_indirect_thunk_rax

section '.text' executable align 16

; long fermi_ioctl_wait_irq(struct fermi_file_ctx *ctx, unsigned long arg)
; Locals: [rsp]=req(24B), [rsp+24]=wq_entry(SZ_WAIT_QUEUE_ENTRY<=48B) -> sub rsp, 88
kfunc fermi_ioctl_wait_irq
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 88
    mov rbx, rdi                ; ctx
    mov r12, rsi                ; arg
    mov r13, [rbx + FCTX_FDEV]  ; fdev
    mov rdi, rsp
    mov rsi, r12
    mov edx, SZ_UAPI_IRQ_WAIT
    call PLT._copy_from_user
    test rax, rax
    jnz .efault
    mov edi, [rsp + UIWAIT_TMO_MS]
    lea eax, [rdi - 1]
    cmp eax, 9999
    jbe .tmo_ok
    mov edi, 1000
    mov [rsp + UIWAIT_TMO_MS], edi
.tmo_ok:
    call PLT.__msecs_to_jiffies
    mov r14, rax                ; rem jiffies
    mov rax, [r13 + FDEV_IRQ_CNT]
    cmp rax, [rsp + UIWAIT_MIN_SEQ]
    jae .copy_out               ; already reached!
    test r14, r14
    jz .copy_out                ; 0 timeout
    lea rdi, [rsp + 24]
    xor esi, esi
    call PLT.init_wait_entry
.wait_loop:
    lea rdi, [r13 + FDEV_IRQ_WQ]
    lea rsi, [rsp + 24]
    mov edx, K_TASK_INT
    call PLT.prepare_to_wait_event
    mov r15, rax                ; err (<0 if signal)
    mov rax, [r13 + FDEV_IRQ_CNT]
    cmp rax, [rsp + UIWAIT_MIN_SEQ]
    jae .finish_ok
    test r15, r15
    jnz .finish_sig
    test r14, r14
    jz .finish_ok
    mov rdi, r14
    call PLT.schedule_timeout
    mov r14, rax
    jmp .wait_loop
.finish_sig:
    lea rdi, [r13 + FDEV_IRQ_WQ]
    lea rsi, [rsp + 24]
    call PLT.finish_wait
    mov rax, r15
    jmp .ret
.finish_ok:
    lea rdi, [r13 + FDEV_IRQ_WQ]
    lea rsi, [rsp + 24]
    call PLT.finish_wait
.copy_out:
    mov rax, [r13 + FDEV_IRQ_CNT]
    mov [rsp + UIWAIT_IRQ_CNT], rax
    mov [rbx + FCTX_SEEN_IRQ], rax
    mov ecx, [r13 + FDEV_LAST_INTR]
    mov [rsp + UIWAIT_LAST_INTR], ecx
    mov rdi, r12
    mov rsi, rsp
    mov edx, SZ_UAPI_IRQ_WAIT
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    xor eax, eax
    mov rcx, -ETIMEDOUT
    test r14, r14
    cmovz rax, rcx
    jmp .ret
.efault:
    mov rax, -EFAULT
.ret:
    add rsp, 88
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_ioctl_wait_irq

; ssize_t fermi_irq_read(filp, ubuf, len, ppos)
kfunc fermi_irq_read
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 72                 ; [rsp]=cnt(8B), [rsp+8]=wq_entry(48B)
    cmp rdx, 8
    jb .einval
    mov rbx, [rdi + OFF_FILE_PRIV] ; ctx
    mov r12, [rbx + FCTX_FDEV]  ; fdev
    mov r13, rsi                ; ubuf
    mov r14d, [rdi + OFF_FILE_FLAGS]
    mov rax, [r12 + FDEV_IRQ_CNT]
    cmp rax, [rbx + FCTX_SEEN_IRQ]
    ja .have_cnt
    test r14d, K_O_NONBLOCK
    jnz .eagain
    lea rdi, [rsp + 8]
    xor esi, esi
    call PLT.init_wait_entry
.rd_wait:
    lea rdi, [r12 + FDEV_IRQ_WQ]
    lea rsi, [rsp + 8]
    mov edx, K_TASK_INT
    call PLT.prepare_to_wait_event
    mov r15, rax
    mov rax, [r12 + FDEV_IRQ_CNT]
    cmp rax, [rbx + FCTX_SEEN_IRQ]
    ja .rd_finish
    test r15, r15
    jnz .rd_sig
    call PLT.schedule
    jmp .rd_wait
.rd_sig:
    lea rdi, [r12 + FDEV_IRQ_WQ]
    lea rsi, [rsp + 8]
    call PLT.finish_wait
    mov rax, r15
    jmp .ret
.rd_finish:
    lea rdi, [r12 + FDEV_IRQ_WQ]
    lea rsi, [rsp + 8]
    call PLT.finish_wait
    mov rax, [r12 + FDEV_IRQ_CNT]
.have_cnt:
    mov [rbx + FCTX_SEEN_IRQ], rax
    mov [rsp], rax
    mov rdi, r13
    mov rsi, rsp
    mov edx, 8
    call PLT._copy_to_user
    test rax, rax
    jnz .efault
    mov eax, 8
    jmp .ret
.einval:
    mov rax, -EINVAL
    jmp .ret
.eagain:
    mov rax, -EAGAIN
    jmp .ret
.efault:
    mov rax, -EFAULT

include 'fermi_bridge_irq_wait_p2.inc'
