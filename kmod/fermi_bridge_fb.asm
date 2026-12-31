; =============================================================================
; fermi_bridge_fb.asm - Double-Buffered EVO Tear-Free FB Upload + 0x9039 DMA
; Small updates (<64 KiB): PRAMIN to FB_back (<0.1ms, stays at 17 MHz idle).
; Large drags (>=64 KiB): unlocks DISP_LOCK -> 0x9039 M2MF DMA (~1.6 GB/s) ->
; re-locks DISP_LOCK -> 4-dword VBlank-interlocked EVO page flip! (0 BAR3!)
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

NV_PBUS_BAR0_WIN = 0x001700

extrn fermi_vram_flush
extrn fermi_pramin_write_span
extrn fermi_evo_flip_nl
extrn fermi_disp_dma_band
extrn mutex_lock
extrn mutex_unlock
extrn vzalloc_noprof
extrn __cond_resched

section '.text' executable align 16

; void fermi_evo_upload_fb(rdi=fdev, sil=head, rdx=src, ecx=src_pitch, r8d=w, r9d=h)
kfunc fermi_evo_upload_fb
    push rbx
    push r12
    push r13
    push r14
    push r15
    sub rsp, 376                ; [0]=fb_phys, [8]=src, [16]=sh, [24]=sp, [28]=dp, [32]=cb,
                                ; [36]=h, [40]=full, [44]=chg, [48]=ymin, [52]=ymax,
                                ; [56]=oldw, [60]=curw, [64]=fb_off, [72]=drows, [80..335]=cur_bmp
    test rdi, rdi
    jz .exit
    cmp dword [rdi + FDEV_VRAM_RDY], 0
    je .exit
    test rdx, rdx
    jz .exit
    movzx r12d, sil
    cmp r12d, FERMI_HEADS
    jae .exit
    mov rbx, rdi
    mov [rsp + 8], rdx
    mov [rsp + 24], ecx
    mov [rsp + 36], r9d
    mov eax, [rbx + FDEV_HEAD_PITCH + r12*4]
    test eax, eax
    jnz .have_dp
    lea eax, [r8*4 + 255]
    and eax, -256
.have_dp:
    mov [rsp + 28], eax         ; dst_pitch
    cmp ecx, eax
    cmovb eax, ecx
    and eax, -8
    jz .exit
    mov [rsp + 32], eax         ; copy_b
    mov eax, [rsp + 28]
    mov edx, [rsp + 36]
    imul rax, rdx
    cmp rax, FERMI_DISP_FB_MAXSZ
    jbe .h_ok
    mov eax, FERMI_DISP_FB_MAXSZ
    xor edx, edx
    div dword [rsp + 28]
    mov [rsp + 36], eax
.h_ok:
    cmp dword [rsp + 36], 2048  ; clamp bitmap height safely
    jbe .h_bmp_ok
    mov dword [rsp + 36], 2048
.h_bmp_ok:
    lea rdi, [rsp + 80]
    xor eax, eax
    mov ecx, 32
    rep stosq                   ; zero cur_bmp[256B]
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    ; Select double-buffered back buffer (FB_A vs FB_B) for this head
    mov eax, FERMI_DISP_FB0_OFF
    mov edx, FERMI_DISP_FB0_B_OFF
    test r12d, r12d
    jz .h0_fb
    mov eax, FERMI_DISP_FB1_OFF
    mov edx, FERMI_DISP_FB1_B_OFF
.h0_fb:
    cmp dword [rbx + FDEV_FB_BACK + r12*4], 0
    cmovne eax, edx
    mov [rsp + 64], rax         ; fb_off
    add rax, FERMI_DISP_VRAM_BASE
    mov [rsp + 0], rax          ; fb_phys
    mov rax, [rbx + FDEV_FB_SHADOW + r12*8]
    test rax, rax
    jnz .have_sh
    mov edi, FERMI_DISP_FB_MAXSZ
    call PLT.vzalloc_noprof
    mov [rbx + FDEV_FB_SHADOW + r12*8], rax
.have_sh:
    mov [rsp + 16], rax         ; sh_base
    mov dword [rsp + 40], 0     ; full = 0
    mov dword [rsp + 44], 0     ; chg = 0
    mov dword [rsp + 48], 0xFFFFFFFF ; y_min
    mov dword [rsp + 52], 0     ; y_max
    mov dword [rsp + 72], 0     ; dirty_rows
    mov ecx, [rsp + 28]
    mov edx, [rsp + 36]
    test rax, rax
    jz .no_sh_fallback
    cmp [rbx + FDEV_SH_PITCH + r12*4], ecx
    jne .set_full
    cmp [rbx + FDEV_SH_H + r12*4], edx
    je .scan_start
.set_full:
    mov [rbx + FDEV_SH_PITCH + r12*4], ecx
    mov [rbx + FDEV_SH_H + r12*4], edx
    mov dword [rsp + 40], 1
.scan_start:
    ; Pass 1: pure RAM diff src vs shadow, copy dirty rows -> shadow, track cur_bmp & band
    mov r8, r12
    shl r8, 8
    lea r8, [rbx + FDEV_FB_PDIRTY + r8] ; prev_bmp ptr
    xor r13d, r13d              ; y = 0..h-1
.scan_lp:
    cmp r13d, [rsp + 36]
    jae .scan_done
    mov eax, [rsp + 24]
    imul rax, r13
    add rax, [rsp + 8]
    mov r14, rax                ; sr
    mov eax, [rsp + 28]
    imul rax, r13
    add rax, [rsp + 16]
    mov r15, rax                ; sh
    cmp dword [rsp + 40], 0
    jne .row_changed
    mov ecx, [rsp + 32]
    shr ecx, 3
    mov rdi, r15
    mov rsi, r14
    repe cmpsq
    je .chk_prev_dirty
.row_changed:
    mov rdi, r15
    mov rsi, r14
    mov ecx, [rsp + 32]
    shr ecx, 3
    rep movsq
    bts [rsp + 80], r13         ; mark row in cur_bmp
    mov dword [rsp + 44], 1     ; chg = 1
    jmp .mark_band
.chk_prev_dirty:
    bt [r8], r13
    jnc .scan_next
.mark_band:
    inc dword [rsp + 72]
    cmp r13d, [rsp + 48]
    jae .chk_ym
    mov [rsp + 48], r13d
.chk_ym:
    cmp r13d, [rsp + 52]
    jbe .scan_next
    mov [rsp + 52], r13d
.scan_next:
    inc r13d
    jmp .scan_lp

include 'fermi_bridge_fb_p2.inc'
