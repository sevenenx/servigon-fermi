; =============================================================================
; fermi_3d_regs.inc - Authoritative GF108 (NVC1, 0x9197) 3D Graphics Engine
; Source: Mesa nvc0_3d.xml.h + nvc0_screen.c (MIT). Bound on NV_SUBCH_3D = 1!
; =============================================================================

NV_CLASS_FERMI_3D_A             = 0x9097
NV_CLASS_FERMI_3D_B             = 0x9197     ; Native GF108 (0xC1) 3D Engine
NV_SUBCH_3D                     = 1

; --- 0x9197 Hardware 3D Methods ---
NV9197_LINE_WIDTH_SEPARATE      = 0x020C
NV9197_CACHE_SPLIT              = 0x0308
NV9197_RASTERIZE_ENABLE         = 0x037C
NV9197_LOCAL_BASE               = 0x077C
NV9197_TEMP_ADDR_HIGH           = 0x0790
NV9197_WARP_TEMP_ALLOC          = 0x07A0
NV9197_RT0_ADDR_HIGH            = 0x0800
NV9197_VP_SCALE_X               = 0x0A00
NV9197_VP_HORIZ                 = 0x0C00
NV9197_DEPTH_RANGE_NEAR         = 0x0C08
NV9197_CALL_LIMIT_LOG           = 0x0D64
NV9197_VB_FIRST                 = 0x0D74
NV9197_VB_COUNT                 = 0x0D78
NV9197_CLEAR_COLOR              = 0x0D80
NV9197_POLY_MODE_FRONT          = 0x0DAC
NV9197_POLY_MODE_BACK           = 0x0DB0
NV9197_WATCHDOG_TIMER           = 0x0DE4
NV9197_PRIM_RESTART_DRAW        = 0x0DE8
NV9197_WIN_OFFSET_X             = 0x0DF8
NV9197_SCISSOR_EN               = 0x0E00
NV9197_VTX_RUNOUT_HIGH          = 0x0F84
NV9197_COLOR_MASK_COMMON        = 0x0F90
NV9197_RT_SEP_FRAG_DATA         = 0x0FAC
NV9197_SCREEN_SCISSOR_H         = 0x0FF4
NV9197_CLEAR_FLAGS              = 0x10F8
NV9197_WRCACHE_FLUSH            = 0x1114
NV9197_VTX_ATTRIB_FMT           = 0x1160
NV9197_RT_CONTROL               = 0x121C
NV9197_DEPTH_TEST_EN            = 0x12CC
NV9197_SHADE_MODEL              = 0x12D4
NV9197_BLEND_SEP_ALPHA          = 0x133C
NV9197_BLEND_EN_COMMON          = 0x135C
NV9197_STENCIL_EN               = 0x1380
NV9197_SCREEN_Y_CONTROL         = 0x13AC
NV9197_ZCULL_STATCTRS_EN        = 0x151C
NV9197_MS_EN                    = 0x1534
NV9197_ZETA_EN                  = 0x1538
NV9197_MS_CTRL                  = 0x153C
NV9197_COND_MODE                = 0x1558
NV9197_TSC_ADDR_HIGH            = 0x155C
NV9197_TIC_ADDR_HIGH            = 0x1574
NV9197_ZCULL_REGION             = 0x1590
NV9197_CSAA_EN                  = 0x15B4
NV9197_MS_MODE                  = 0x15D0
NV9197_CODE_ADDR_HIGH           = 0x1608
NV9197_VERTEX_END_GL            = 0x1614
NV9197_VERTEX_BEGIN_GL          = 0x1618
NV9197_VTX_ID_GEN_MODE          = 0x164C
NV9197_TEX_MISC                 = 0x1664
NV9197_VTX_QUAR_HIGH            = 0x17BC
NV9197_CULL_FACE_EN             = 0x1918
NV9197_VP_TRANSFORM_EN          = 0x192C
NV9197_VIEW_VOL_CLIP            = 0x193C
NV9197_CLIP_RECTS_EN            = 0x194C
NV9197_CLIPID_EN                = 0x197C
NV9197_ZETA_COMP_EN             = 0x19CC
NV9197_CLEAR_BUFFERS            = 0x19D0
NV9197_RT_COMP_EN               = 0x19E0
NV9197_COLOR_MASK0              = 0x1A00
NV9197_QUERY_ADDR_HIGH          = 0x1B00
NV9197_VTX_ARR_FETCH            = 0x1C00
NV9197_VTX_ARR_LIMIT            = 0x1F00
NV9197_SP_SELECT0               = 0x2000

; Internal helper: emit single INC1 method on subch 1 (3D) -> advances rdi+=8
pb_3d1:
    push rax
    mov esi, NV_SUBCH_3D
    mov ecx, 1
    call pb_put_inc
    pop rax
    mov dword [rdi], eax
    add rdi, 4
    ret

; pb_emit_3d_init(rdi=pb_cur, rsi=code_va, rdx=tls_va, rcx=runout_va, r8=tic_va, r9=poly_va) -> rax
; Authoritative Mesa nvc0_screen_init_3d() + nvc0_magic_3d_init() for GF108!
pb_emit_3d_init:
    push rbx
    push r12
    push r13
    push r14
    push r15
    mov r12, rsi                             ; code_va
    mov r13, rdx                             ; tls_va
    mov r14, rcx                             ; runout_va
    mov r15, r8                              ; tic_va
    push r9                                  ; [rsp] = poly_va
    ; 1. Bind FERMI_B (0x9197) on subch 1 & replay static init table
    mov esi, NV_SUBCH_3D
    mov edx, NV_CLASS_FERMI_3D_B
    call pb_emit_bind
    mov rdi, rax
    lea rbx, [fermi_3d_init_tbl]
.tlp:
    mov edx, dword [rbx + 0]
    cmp edx, 0xFFFFFFFF
    je .tdone
    mov eax, dword [rbx + 4]
    call pb_3d1
    add rbx, 8
    jmp .tlp
.tdone:
    ; 2. Disable RT compression on all 8 RT slots
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_RT_COMP_EN
    mov ecx, 8
    call pb_put_inc
    xor eax, eax
    mov ecx, 8
    rep stosd
    ; 3. Program CODE_ADDR, RUNOUT, TEMP/TLS, POLY_CACHE (QUARANTINE), TIC/TSC
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_CODE_ADDR_HIGH
    mov ecx, 2
    call pb_put_inc
    mov rax, r12
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], r12d
    add rdi, 8
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_VTX_RUNOUT_HIGH
    mov ecx, 2
    call pb_put_inc
    mov rax, r14
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], r14d
    add rdi, 8
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_TEMP_ADDR_HIGH
    mov ecx, 5
    call pb_put_inc
    mov rax, r13
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], r13d
    mov dword [rdi + 8], 0
    mov dword [rdi + 12], 0x20000
    mov dword [rdi + 16], 0
    add rdi, 20
    pop r9                                   ; poly_va
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_VTX_QUAR_HIGH
    mov ecx, 3
    call pb_put_inc
    mov rax, r9
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], r9d
    mov dword [rdi + 8], 3
    add rdi, 12
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_TIC_ADDR_HIGH
    mov ecx, 3
    call pb_put_inc
    mov rax, r15
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], r15d
    mov dword [rdi + 8], 2047
    add rdi, 12
    lea r15, [r15 + 65536]
    mov esi, NV_SUBCH_3D
    mov edx, NV9197_TSC_ADDR_HIGH
    mov ecx, 3
    call pb_put_inc
    mov rax, r15
    shr rax, 32
    mov dword [rdi + 0], eax
    mov dword [rdi + 4], r15d
    mov dword [rdi + 8], 2047
    lea rax, [rdi + 12]
    pop r15
    pop r14
    pop r13
    pop r12
    pop rbx
    ret
