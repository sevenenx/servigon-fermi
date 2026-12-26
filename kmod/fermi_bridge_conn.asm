; =============================================================================
; fermi_bridge_conn.asm - Pure FASM2 Ring-0 DP-1/DP-2/DP-3 Connectors & HPD
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

K_TIMER_IRQSAFE = 0x200000

extrn __this_module
extrn param_ops_int
extrn fermi_dp_hpd_mask
extrn fermi_dp_init_port
extrn fermi_dp_probe_port
extrn _dev_info
extrn drm_kms_helper_hotplug_event
extrn drm_edid_alloc
extrn drm_edid_connector_update
extrn drm_edid_connector_add_modes
extrn drm_edid_free
extrn drm_add_modes_noedid
extrn drm_set_preferred_mode
extrn drm_helper_probe_single_connector_modes
extrn drm_connector_cleanup
extrn drm_atomic_helper_connector_reset
extrn drm_atomic_helper_connector_duplicate_state
extrn drm_atomic_helper_connector_destroy_state
extrn drm_connector_init
extrn drm_simple_encoder_init
extrn drm_connector_attach_encoder
extrn delayed_work_timer_fn
extrn timer_init_key
extrn system_percpu_wq
extrn queue_delayed_work_on
extrn __msecs_to_jiffies
extrn cancel_delayed_work_sync

section '.bss' writeable align 4
klobj force_dp
    rd 1
kendobj force_dp

section '.rodata' align 8
klobj str_param_fdp
    db 'fermi_bridge.force_dp', 0
kendobj str_param_fdp
klobj str_hpd_log
    db 'fermi_bridge: live HPD 0x%x -> 0x%x (DP-1=%u DP-2=%u DP-3=%u)', 10, 0
kendobj str_hpd_log

align 8
klobj fermi_conn_hfuncs
    sfield fermi_conn_hfuncs, OFF_CONNHF_MODES, dq fermi_conn_get_modes
    send   fermi_conn_hfuncs, SZ_DRM_CONN_HF
kendobj fermi_conn_hfuncs

align 8
klobj fermi_conn_funcs
    sfield fermi_conn_funcs, OFF_CONNF_RESET,   dq drm_atomic_helper_connector_reset
    sfield fermi_conn_funcs, OFF_CONNF_DETECT,  dq fermi_conn_detect
    sfield fermi_conn_funcs, OFF_CONNF_FILL,    dq drm_helper_probe_single_connector_modes
    sfield fermi_conn_funcs, OFF_CONNF_DESTROY, dq drm_connector_cleanup
    sfield fermi_conn_funcs, OFF_CONNF_DUP,     dq drm_atomic_helper_connector_duplicate_state
    sfield fermi_conn_funcs, OFF_CONNF_DSTATE,  dq drm_atomic_helper_connector_destroy_state
    send   fermi_conn_funcs, SZ_DRM_CONN_F
kendobj fermi_conn_funcs

section '__param' align 8
klobj __param_force_dp
    dq str_param_fdp
    dq __this_module
    dq param_ops_int
    dw 0x01A4
    db 0xFF, 0
    dd 0
    dq force_dp
kendobj __param_force_dp

section '.modinfo' align 1
    db 'parmtype=force_dp:int', 0
    db 'parm=force_dp:Force virtual DP-1 connected for headless KMS testing (default 0)', 0

section '.text' executable align 16

; static void fermi_hpd_poll(struct work_struct *w)
klfunc fermi_hpd_poll
    push rbx
    push r12
    lea rbx, [rdi - KMS_HPD_WORK - OFF_DW_WORK] ; kms
    cmp dword [rbx + KMS_HPD_ACTIVE], 0
    je .done
    mov rdi, [rbx + KMS_FDEV]
    call PLT.fermi_dp_hpd_mask
    mov r12d, eax               ; cur
    cmp r12d, [rbx + KMS_LAST_HPD]
    je .resched
    mov rcx, [rbx + KMS_FDEV]
    mov rcx, [rcx + FDEV_PDEV]
    lea rdi, [rcx + OFF_PCI_DEV_DEV]
    lea rsi, [str_hpd_log]
    mov edx, [rbx + KMS_LAST_HPD]
    mov ecx, r12d
    mov r8d, r12d
    and r8d, 1
    mov r9d, r12d
    shr r9d, 1
    and r9d, 1
    mov eax, r12d
    shr eax, 2
    and eax, 1
    sub rsp, 16
    mov [rsp], rax
    xor eax, eax
    call PLT._dev_info
    add rsp, 16
    mov [rbx + KMS_LAST_HPD], r12d
    lea rdi, [rbx + KMS_DRM]
    call PLT.drm_kms_helper_hotplug_event
.resched:
    mov edi, 500
    call PLT.__msecs_to_jiffies
    mov rcx, rax
    mov edi, K_WORK_CPU_UNBOUND
    mov rsi, [system_percpu_wq]
    lea rdx, [rbx + KMS_HPD_WORK]
    call PLT.queue_delayed_work_on
.done:
    pop r12
    pop rbx
    kret
kendfunc fermi_hpd_poll

; static int fermi_conn_get_modes(struct drm_connector *c)
klfunc fermi_conn_get_modes
    push rbx
    push r12
    push r13
    mov rbx, rdi                ; cc (CONN_DRM == 0)
    cmp dword [rbx + CONN_PORT + DP_EDID_VALID], 0
    je .fallback
    lea rdi, [rbx + CONN_PORT + DP_EDID]
    mov esi, 128
    call PLT.drm_edid_alloc
    test rax, rax
    jz .fallback
    mov r12, rax
    mov rdi, rbx
    mov rsi, r12
    call PLT.drm_edid_connector_update
    mov rdi, rbx
    call PLT.drm_edid_connector_add_modes
    mov r13d, eax
    mov rdi, r12
    call PLT.drm_edid_free
    test r13d, r13d
    jle .fallback
    mov eax, r13d
    jmp .ret
.fallback:
    mov rdi, rbx
    xor esi, esi
    call PLT.drm_edid_connector_update
    mov rdi, rbx
    mov esi, 1920
    mov edx, 1200
    call PLT.drm_add_modes_noedid
    mov rdi, rbx
    mov esi, 1280
    mov edx, 720
    call PLT.drm_set_preferred_mode
    mov eax, 1
.ret:
    pop r13
    pop r12
    pop rbx
    kret
kendfunc fermi_conn_get_modes

; static enum drm_connector_status fermi_conn_detect(c, force)

include 'fermi_bridge_conn_p2.inc'
