; =============================================================================
; fermi_bridge_kms.asm - Pure FASM2 Ring-0 Atomic DRM/KMS Plane/CRTC/VBlank Ops
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn drm_crtc_handle_vblank
extrn hrtimer_cb_get_time
extrn hrtimer_forward
extrn hrtimer_start_range_ns
extrn hrtimer_cancel
extrn hrtimer_try_to_cancel
extrn drm_atomic_helper_check_plane_state
extrn drm_crtc_vblank_on
extrn drm_crtc_vblank_off
extrn drm_crtc_vblank_get
extrn drm_crtc_arm_vblank_event
extrn drm_crtc_send_vblank_event
extrn _raw_spin_lock_irqsave
extrn _raw_spin_unlock_irqrestore
extrn fermi_evo_upload_fb
extrn fermi_evo_modeset
extrn fermi_evo_disable_head
extrn fermi_pm_ensure_scanout_clk

section '.text' executable align 16

; enum hrtimer_restart fermi_vbl_tick(struct hrtimer *t)
; Dual-mode: pure 16.67ms SW timer when HW_VBL_MODE==0; 35ms safety watchdog when
; HW_VBL_MODE==1 (0 duplicate vblanks while HW IRQ ticks; rescues DRM if HW stops!)
kfunc fermi_vbl_tick
    push rbx
    mov rbx, rdi                ; t
    cmp dword [rbx + (HEAD_VBL_ON - HEAD_VBL_TIMER)], 0
    je .norestart
    cmp byte [rbx + (HEAD_HW_VBL_MODE - HEAD_VBL_TIMER)], 0
    je .sw_fire
    xor eax, eax
    xchg al, [rbx + (HEAD_HW_VBL_SEEN - HEAD_VBL_TIMER)]
    test al, al
    jz .sw_fire                 ; HW VBlank missed >=35ms -> watchdog fires DRM vblank!
    mov rdi, rbx
    call PLT.hrtimer_cb_get_time
    mov rdi, rbx
    mov rsi, rax
    mov edx, FERMI_VBLANK_WD_NS
    call PLT.hrtimer_forward
    mov eax, K_HRTIMER_RESTART
    pop rbx
    kret
.sw_fire:
    lea rdi, [rbx - HEAD_VBL_TIMER + HEAD_CRTC]
    call PLT.drm_crtc_handle_vblank
    mov rdi, rbx
    call PLT.hrtimer_cb_get_time
    mov rdi, rbx
    mov rsi, rax
    mov edx, FERMI_VBLANK_NS
    call PLT.hrtimer_forward
    mov eax, K_HRTIMER_RESTART
    pop rbx
    kret
.norestart:
    xor eax, eax                ; K_HRTIMER_NORESTART
    pop rbx
    kret
kendfunc fermi_vbl_tick

; int fermi_plane_check(struct drm_plane *p, struct drm_atomic_state *st)
kfunc fermi_plane_check
    mov ecx, [rdi + OFF_PLANE_IDX]
    imul rcx, rcx, SZ_ST_PLANE_E
    mov rax, [rsi + OFF_ST_PLANES]
    mov rdi, [rax + rcx + OFF_ST_PLANE_NEW] ; ps
    xor eax, eax
    mov rdx, [rdi + OFF_PS_CRTC]
    test rdx, rdx
    jz .do_chk
    mov ecx, [rdx + OFF_CRTC_IDX]
    imul rcx, rcx, SZ_ST_CRTC_E
    mov rax, [rsi + OFF_ST_CRTCS]
    mov rax, [rax + rcx + OFF_ST_CRTC_NEW] ; cs
.do_chk:
    mov rsi, rax
    mov edx, K_DRM_NO_SCALE
    mov ecx, K_DRM_NO_SCALE
    xor r8d, r8d                ; can_position = false
    mov r9d, 1                  ; can_update_disabled = true
    call PLT.drm_atomic_helper_check_plane_state
    kret
kendfunc fermi_plane_check

; void fermi_plane_update(struct drm_plane *p, struct drm_atomic_state *st)
kfunc fermi_plane_update
    mov ecx, [rdi + OFF_PLANE_IDX]
    imul rcx, rcx, SZ_ST_PLANE_E
    mov rax, [rsi + OFF_ST_PLANES]
    mov rax, [rax + rcx + OFF_ST_PLANE_NEW] ; ps (= sps)
    mov r11, [rax + OFF_PS_FB]
    test r11, r11
    jz .done
    cmp byte [rax + OFF_SPS_IOMEM], 0
    jne .done
    mov r8, [rax + OFF_SPS_VADDR]
    test r8, r8
    jz .done
    lea r10, [rdi - HEAD_PLANE] ; h
    mov rcx, [r10 + HEAD_KMS]
    mov rdi, [rcx + KMS_FDEV]
    movzx esi, byte [r10 + HEAD_ID]
    mov eax, [r11 + OFF_FB_OFF0]
    lea rdx, [r8 + rax]         ; src = vaddr + offsets[0]
    mov ecx, [r11 + OFF_FB_PITCH0]
    mov r8d, [r11 + OFF_FB_W]
    mov r9d, [r11 + OFF_FB_H]
    call PLT.fermi_evo_upload_fb
.done:
    kret
kendfunc fermi_plane_update

; void fermi_crtc_enable(struct drm_crtc *crtc, struct drm_atomic_state *st)
kfunc fermi_crtc_enable
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 64                 ; [rsp] = struct fermi_evo_mode (56B)
    mov rbx, rdi                ; h (= crtc, HEAD_CRTC == 0)
    mov r12, [rbx + OFF_CRTC_STATE]
    add r12, OFF_CS_ADJMODE     ; dm
    mov r13, [rsi + OFF_ST_CONNS]
    mov ecx, [rsi + OFF_ST_NCONNS]
    xor r14d, r14d              ; tgt = NULL
    xor edx, edx                ; i = 0
.find_conn:
    cmp edx, ecx
    jae .chk_tgt
    imul rax, rdx, SZ_ST_CONN_E
    mov r8, [r13 + rax + OFF_ST_CONN_NEW]
    test r8, r8
    jz .next_c
    cmp [r8 + OFF_CONNST_CRTC], rbx
    jne .next_c
    mov r14, [r13 + rax + OFF_ST_CONN_PTR] ; cc (CONN_DRM == 0)
    jmp .chk_tgt
.next_c:
    inc edx
    jmp .find_conn
.chk_tgt:
    test r14, r14
    jz .no_ms
    cmp dword [r14 + CONN_PORT + DP_SINK_TYPE], FERMI_SINK_NONE
    je .no_ms
    movzx eax, word [r12 + OFF_DM_HDISP]
    mov [rsp + EM_HACTIVE], eax
    movzx ecx, word [r12 + OFF_DM_VDISP]
    mov [rsp + EM_VACTIVE], ecx
    movzx r8d, word [r12 + OFF_DM_HTOT]
    mov [rsp + EM_HTOTAL], r8d
    movzx r9d, word [r12 + OFF_DM_VTOT]
    mov [rsp + EM_VTOTAL], r9d
    movzx edx, word [r12 + OFF_DM_HSS]
    movzx eax, word [r12 + OFF_DM_HSE]
    sub eax, edx
    dec eax
    mov [rsp + EM_HSYNC_END], eax
    movzx eax, word [r12 + OFF_DM_HBE]
    sub eax, edx
    dec eax
    mov [rsp + EM_HBLK_END], eax
    add eax, [rsp + EM_HACTIVE]
    mov [rsp + EM_HBLK_START], eax
    movzx edx, word [r12 + OFF_DM_VSS]
    movzx eax, word [r12 + OFF_DM_VSE]
    sub eax, edx
    dec eax
    mov [rsp + EM_VSYNC_END], eax
    movzx eax, word [r12 + OFF_DM_VBE]
    sub eax, edx
    dec eax
    mov [rsp + EM_VBLK_END], eax
    add eax, [rsp + EM_VACTIVE]
    mov [rsp + EM_VBLK_START], eax
    mov r10d, [r12 + OFF_DM_CLK]
    mov [rsp + EM_PCLK_KHZ], r10d
    mov eax, [r12 + OFF_DM_FLAGS]
    test eax, K_DRM_FLAG_NHSYNC
    setnz dl
    mov [rsp + EM_NHSYNC], dl
    test eax, K_DRM_FLAG_NVSYNC
    setnz dl
    mov [rsp + EM_NVSYNC], dl

include 'fermi_bridge_kms_p2.inc'
