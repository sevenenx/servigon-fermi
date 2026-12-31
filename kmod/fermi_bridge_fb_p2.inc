; =============================================================================
; fermi_bridge_fb_p2.inc - Hybrid 0x9039 DMA / PRAMIN Upload & EVO Double-Flip
; =============================================================================
.scan_done:
    cmp dword [rsp + 44], 0
    je .unlock                  ; 0 changed pixels -> 0 MMIO, 0 DMA, 0 flip!
    ; Decide fast 0x9039 4 KiB SPT DMA vs light PRAMIN based on actual dirty bytes (>= 128 KiB)
    cmp dword [rbx + FDEV_DISP_DMA_OK], 0
    je .pramin_path
    cmp qword [rbx + FDEV_BAR1], 0
    je .pramin_path
    mov eax, [rsp + 72]         ; dirty_rows (keeps small clock+cursor updates in PRAMIN @ 17 MHz!)
    imul eax, [rsp + 28]        ; dirty_bytes = dirty_rows * dst_pitch
    cmp eax, 131072
    jb .pramin_path
    ; Copy cur_bmp -> prev_bmp BEFORE unlocking DISP_LOCK!
    mov r8, r12
    shl r8, 8
    lea rdi, [rbx + FDEV_FB_PDIRTY + r8]
    lea rsi, [rsp + 80]
    mov ecx, 32
    rep movsq
    ; Strict lock order: UNLOCK DISP_LOCK(3) before acquiring PFIFO_LOCK(1)!
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
    mov eax, [rsp + 28]
    mov edx, [rsp + 48]
    imul rax, rdx               ; band_off = y_min * dst_pitch
    mov rsi, [rsp + 16]
    add rsi, rax                ; shadow + band_off
    mov rdx, [rsp + 64]
    add rdx, FERMI_DISP_DMA_VA
    add rdx, rax                ; 0x58000000 + fb_off + band_off
    mov ecx, [rsp + 52]
    sub ecx, [rsp + 48]
    inc ecx
    imul ecx, [rsp + 28]        ; band_bytes
    mov rdi, rbx
    call PLT.fermi_disp_dma_band
    mov r14d, eax
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_lock
    test r14d, r14d
    jz .do_flip                 ; DMA succeeded -> atomic VBlank EVO page flip!
    jmp .pramin_band_fb         ; rare DMA error fallback -> PRAMIN band
.pramin_path:
    ; Light PRAMIN upload for rows in (cur_bmp | prev_bmp)
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + NV_PBUS_BAR0_WIN]
    mov [rsp + 56], eax
    mov [rsp + 60], eax
    mov r14, r12
    shl r14, 8
    lea r14, [rbx + FDEV_FB_PDIRTY + r14]
    mov r13d, [rsp + 48]
.pr_lp:
    cmp r13d, [rsp + 52]
    ja .pr_done
    bt [rsp + 80], r13
    jc .pr_wr
    bt [r14], r13
    jnc .pr_nx
.pr_wr:
    mov eax, [rsp + 28]
    imul rax, r13
    mov rcx, [rsp + 16]
    add rcx, rax                ; sh[y]
    mov rdx, [rsp + 0]
    add rdx, rax                ; fb_phys + y*dst_pitch
    mov r8d, [rsp + 32]
    mov rdi, rbx
    lea rsi, [rsp + 60]
    call PLT.fermi_pramin_write_span
.pr_nx:
    mov eax, r13d
    and eax, 63
    cmp eax, 63
    jne .pr_inc
    mov rax, [rbx + FDEV_BAR0]
    mov ecx, [rsp + 56]
    mov [rax + NV_PBUS_BAR0_WIN], ecx
    mov [rsp + 60], ecx
    call PLT.__cond_resched
.pr_inc:
    inc r13d
    jmp .pr_lp
.pr_done:
    mov rax, [rbx + FDEV_BAR0]
    mov ecx, [rsp + 56]
    mov [rax + NV_PBUS_BAR0_WIN], ecx
    mov rdi, r14
    lea rsi, [rsp + 80]
    mov ecx, 32
    rep movsq                   ; prev_bmp = cur_bmp
    mov rdi, rbx
    call PLT.fermi_vram_flush
    jmp .do_flip
.pramin_band_fb:
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + NV_PBUS_BAR0_WIN]
    mov [rsp + 56], eax
    mov [rsp + 60], eax
    mov r13d, [rsp + 48]
.pbf_lp:
    cmp r13d, [rsp + 52]
    ja .pbf_done
    mov eax, [rsp + 28]
    imul rax, r13
    mov rcx, [rsp + 16]
    add rcx, rax
    mov rdx, [rsp + 0]
    add rdx, rax
    mov r8d, [rsp + 32]
    mov rdi, rbx
    lea rsi, [rsp + 60]
    call PLT.fermi_pramin_write_span
    inc r13d
    jmp .pbf_lp
.pbf_done:
    mov rax, [rbx + FDEV_BAR0]
    mov ecx, [rsp + 56]
    mov [rax + NV_PBUS_BAR0_WIN], ecx
    mov rdi, rbx
    call PLT.fermi_vram_flush
    jmp .do_flip
.no_sh_fallback:
    mov rax, [rbx + FDEV_BAR0]
    mov eax, [rax + NV_PBUS_BAR0_WIN]
    mov [rsp + 56], eax
    mov [rsp + 60], eax
    xor r13d, r13d
.nsf_lp:
    cmp r13d, [rsp + 36]
    jae .pbf_done
    mov eax, [rsp + 24]
    imul rax, r13
    mov rcx, [rsp + 8]
    add rcx, rax
    mov eax, [rsp + 28]
    imul rax, r13
    mov rdx, [rsp + 0]
    add rdx, rax
    mov r8d, [rsp + 32]
    mov rdi, rbx
    lea rsi, [rsp + 60]
    call PLT.fermi_pramin_write_span
    inc r13d
    jmp .nsf_lp
.do_flip:
    mov rdi, rbx
    mov esi, r12d
    mov rdx, [rsp + 0]          ; fb_phys (newly completed back buffer!)
    call PLT.fermi_evo_flip_nl
    xor dword [rbx + FDEV_FB_BACK + r12*4], 1
.unlock:
    lea rdi, [rbx + FDEV_DISP_LOCK]
    call PLT.mutex_unlock
.exit:
    add rsp, 376
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_evo_upload_fb
kmod_noexec_stack
