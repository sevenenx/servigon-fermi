; =============================================================================
; fermi_drm_abi.inc - Minimal Zero-libc Linux DRM/Nouveau Channel & BO Syscalls
; Used by fermi-run-sm21 to validate OUR 0x9039/0x90C0 pushbuffer & sm_21 SASS
; directly on live GF108M silicon with 0 libc, 0 libdrm, 0 Mesa, 0 CUDA, 0 sudo!
; =============================================================================

SYS_IOCTL                       = 16

DRM_IOCTL_GEM_CLOSE             = 0x40086409
DRM_IOCTL_NOUVEAU_CHANNEL_ALLOC = 0xC0586442
DRM_IOCTL_NOUVEAU_CHANNEL_FREE  = 0x40046443
DRM_IOCTL_NOUVEAU_GROBJ_ALLOC   = 0x400C6444
DRM_IOCTL_NOUVEAU_GEM_NEW       = 0xC0306480
DRM_IOCTL_NOUVEAU_GEM_PUSHBUF   = 0xC0406481
DRM_IOCTL_NOUVEAU_GEM_CPU_PREP  = 0x40086482
DRM_IOCTL_NOUVEAU_GEM_CPU_FINI  = 0x40046483

NOUVEAU_GEM_DOMAIN_VRAM         = 0x02
NOUVEAU_GEM_DOMAIN_GART         = 0x04
NOUVEAU_GEM_DOMAIN_MAPPABLE     = 0x08
NOUVEAU_GEM_DOMAIN_COHERENT     = 0x10

; BoDesc struct (32 bytes)
BO_HANDLE   = 0      ; dword GEM handle
BO_DOMAIN   = 4      ; dword domain bitmask (VRAM=2, GART=4)
BO_SIZE     = 8      ; qword size bytes
BO_GPU_VA   = 16     ; qword 40-bit GPU virtual address
BO_CPU_PTR  = 24     ; qword CPU mmap pointer
BO_DESC_SZ  = 32

; drm_ioctl(edi=fd, rsi=req, rdx=arg) -> rax
drm_ioctl:
    mov eax, SYS_IOCTL
    syscall
    ret

; drm_alloc_channel(edi=fd) -> eax=channel_id (or <0 errno)
drm_alloc_channel:
    push rbx
    sub rsp, 96
    mov ebx, edi
    ; Zero 88-byte drm_nouveau_channel_alloc
    mov rdi, rsp
    xor eax, eax
    mov ecx, 11
    rep stosq
    mov edi, ebx
    mov esi, DRM_IOCTL_NOUVEAU_CHANNEL_ALLOC
    mov rdx, rsp
    call drm_ioctl
    test rax, rax
    js .fail
    mov eax, dword [rsp + 8]                 ; .channel
.fail:
    add rsp, 96
    pop rbx
    ret

; drm_bind_grobj(edi=fd, esi=channel, edx=class_id) -> rax
drm_bind_grobj:
    sub rsp, 16
    mov dword [rsp + 0], esi                 ; channel
    mov dword [rsp + 4], edx                 ; handle == class_id
    mov dword [rsp + 8], edx                 ; class
    mov esi, DRM_IOCTL_NOUVEAU_GROBJ_ALLOC
    mov rdx, rsp
    call drm_ioctl
    add rsp, 16
    ret

; drm_bo_alloc_map(edi=fd, rsi=size, edx=domain_flags, rcx=bo_desc_out) -> rax
drm_bo_alloc_map:
    push rbx
    push r12
    push r13
    push r14
    sub rsp, 56
    mov ebx, edi                             ; fd
    mov r12, rsi                             ; size
    mov r13d, edx                            ; domain_flags
    mov r14, rcx                             ; bo_desc_out
    mov rdi, rsp
    xor eax, eax
    mov ecx, 6
    rep stosq
    mov dword [rsp + 4], r13d                ; info.domain
    mov qword [rsp + 8], r12                 ; info.size
    mov dword [rsp + 44], 4096               ; align = 4096
    mov edi, ebx
    mov esi, DRM_IOCTL_NOUVEAU_GEM_NEW
    mov rdx, rsp
    call drm_ioctl
    test rax, rax
    js .fail
    mov eax, dword [rsp + 0]                 ; info.handle
    mov dword [r14 + BO_HANDLE], eax
    mov eax, dword [rsp + 4]                 ; info.domain
    and eax, 0x06                            ; VRAM or GART bit
    mov dword [r14 + BO_DOMAIN], eax
    mov qword [r14 + BO_SIZE], r12
    mov rax, qword [rsp + 16]                ; info.offset (40-bit GPU VA)
    mov qword [r14 + BO_GPU_VA], rax
    ; mmap(NULL, size, PROT_READ|PROT_WRITE, MAP_SHARED, fd, info.map_handle)
    mov r9, qword [rsp + 24]                 ; info.map_handle
    mov eax, SYS_MMAP
    xor edi, edi
    mov rsi, r12
    mov edx, PROT_READ or PROT_WRITE
    mov r10d, MAP_SHARED
    mov r8d, ebx
    syscall
    cmp rax, -4096
    ja .fail
    mov qword [r14 + BO_CPU_PTR], rax
    xor eax, eax
.fail:
    add rsp, 56
    pop r14
    pop r13
    pop r12
    pop rbx
    ret

; drm_submit_and_wait(edi=fd, esi=ch, rdx=bo_push, rcx=bo_vram, r8d=pb_bytes) -> rax
drm_submit_and_wait:
    push rbx
    push r12
    push r13
    sub rsp, 176
    ; Stack layout: [rsp+0]=bo_arr(80B: 2*40), [rsp+80]=push(24B), [rsp+104]=req(64B)
    mov ebx, edi
    mov r12d, esi
    mov r13, rcx                             ; bo_vram
    mov rdi, rsp
    xor eax, eax
    mov ecx, 22
    rep stosq
    ; buffers[0] = bo_push (read only)
    mov eax, dword [rdx + BO_HANDLE]
    mov dword [rsp + 8], eax
    mov eax, dword [rdx + BO_DOMAIN]
    mov dword [rsp + 12], eax                ; read_domains
    mov dword [rsp + 20], eax                ; valid_domains
    mov dword [rsp + 24], 1                  ; presumed.valid
    mov dword [rsp + 28], eax                ; presumed.domain
    mov rax, qword [rdx + BO_GPU_VA]
    mov qword [rsp + 32], rax                ; presumed.offset
    ; buffers[1] = bo_vram (read + write)
    mov eax, dword [r13 + BO_HANDLE]
    mov dword [rsp + 48], eax
    mov eax, dword [r13 + BO_DOMAIN]
    mov dword [rsp + 52], eax                ; read_domains
    mov dword [rsp + 56], eax                ; write_domains
    mov dword [rsp + 60], eax                ; valid_domains
    mov dword [rsp + 64], 1                  ; presumed.valid
    mov dword [rsp + 68], eax                ; presumed.domain
    mov rax, qword [r13 + BO_GPU_VA]
    mov qword [rsp + 72], rax                ; presumed.offset
    ; push[0] = { bo_index=0, offset=0, length=pb_bytes }
    mov dword [rsp + 80], 0
    mov qword [rsp + 88], 0
    mov eax, r8d
    mov qword [rsp + 96], rax
    ; req = drm_nouveau_gem_pushbuf (64 bytes at rsp+104)
    mov dword [rsp + 104], r12d              ; channel
    mov dword [rsp + 108], 2                 ; nr_buffers
    lea rax, [rsp + 0]
    mov qword [rsp + 112], rax               ; buffers
    mov dword [rsp + 120], 0                 ; nr_relocs
    mov dword [rsp + 124], 1                 ; nr_push
    lea rax, [rsp + 80]
    mov qword [rsp + 136], rax               ; push
    mov edi, ebx
    mov esi, DRM_IOCTL_NOUVEAU_GEM_PUSHBUF
    lea rdx, [rsp + 104]
    call drm_ioctl
    test rax, rax
    js .fail
    ; Wait for GPU completion via GEM_CPU_PREP(bo_vram, WRITE)
    mov eax, dword [r13 + BO_HANDLE]
    mov dword [rsp + 0], eax
    mov dword [rsp + 4], 4                   ; NOUVEAU_GEM_CPU_PREP_WRITE
    mov edi, ebx
    mov esi, DRM_IOCTL_NOUVEAU_GEM_CPU_PREP
    mov rdx, rsp
    call drm_ioctl
.fail:
    add rsp, 176
    pop r13
    pop r12
    pop rbx
    ret
