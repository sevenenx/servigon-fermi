; =============================================================================
; fermi_bridge_kms_init.asm - Pure FASM2 Ring-0 DRM/KMS Tables & Lifecycle
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn __this_module
extrn param_ops_int
extrn fermi_vbl_tick
extrn fermi_plane_check
extrn fermi_plane_update
extrn fermi_crtc_enable
extrn fermi_crtc_disable
extrn fermi_crtc_flush
extrn fermi_vbl_en
extrn fermi_vbl_dis
extrn fermi_conns_init
extrn fermi_hpd_start
extrn fermi_hpd_stop
extrn fermi_evo_init
extrn fermi_evo_fini
extrn fermi_dp_hpd_mask
extrn fermi_drm_open
extrn fermi_drm_postclose
extrn fermi_drm_ioctls
extrn drm_gem_begin_shadow_fb_access
extrn drm_gem_end_shadow_fb_access
extrn drm_atomic_helper_update_plane
extrn drm_atomic_helper_disable_plane
extrn drm_plane_cleanup
extrn drm_gem_reset_shadow_plane
extrn drm_gem_duplicate_shadow_plane_state
extrn drm_gem_destroy_shadow_plane_state
extrn drm_atomic_helper_set_config
extrn drm_atomic_helper_page_flip
extrn drm_atomic_helper_crtc_reset
extrn drm_crtc_cleanup
extrn drm_atomic_helper_crtc_duplicate_state
extrn drm_atomic_helper_crtc_destroy_state
extrn drm_gem_fb_create
extrn drm_atomic_helper_check
extrn drm_atomic_helper_commit
extrn noop_llseek
extrn drm_read
extrn drm_poll
extrn drm_ioctl
extrn drm_compat_ioctl
extrn drm_gem_mmap
extrn drm_open
extrn drm_release
extrn drm_gem_get_unmapped_area
extrn drm_gem_shmem_dumb_create
extrn drm_gem_shmem_prime_import_no_map
extrn drm_gem_shmem_prime_import_sg_table
extrn __devm_drm_dev_alloc
extrn drmm_mode_config_init
extrn hrtimer_setup
extrn drm_universal_plane_init
extrn drm_plane_enable_fb_damage_clips
extrn drm_crtc_init_with_planes
extrn drm_vblank_init
extrn drm_mode_config_reset
extrn drm_kms_helper_poll_init
extrn drm_kms_helper_poll_fini
extrn drm_kms_helper_hotplug_event
extrn drm_dev_register
extrn drm_atomic_helper_shutdown
extrn drm_dev_unplug
extrn hrtimer_cancel

section '.bss' writeable align 4
klobj no_evo
    rd 1
kendobj no_evo

section '.rodata' align 8
klobj str_param_ne
    db 'fermi_bridge.no_evo', 0
kendobj str_param_ne
klobj str_drm_name
    db 'fermi_bridge', 0
kendobj str_drm_name
klobj str_drm_desc
    db 'Fermi-Servigon GF108M Dual-Head DP/TMDS Atomic KMS Bridge (100% FASM2)', 0
kendobj str_drm_desc
klobj fermi_formats
    dd K_DRM_FMT_XRGB8888, K_DRM_FMT_ARGB8888
kendobj fermi_formats

align 8
klobj fermi_plane_hfuncs
    sfield fermi_plane_hfuncs, OFF_PHF_BEGIN_FB, dq drm_gem_begin_shadow_fb_access
    sfield fermi_plane_hfuncs, OFF_PHF_END_FB,   dq drm_gem_end_shadow_fb_access
    sfield fermi_plane_hfuncs, OFF_PHF_CHECK,    dq fermi_plane_check
    sfield fermi_plane_hfuncs, OFF_PHF_UPDATE,   dq fermi_plane_update
    send   fermi_plane_hfuncs, SZ_DRM_PLANE_HF
kendobj fermi_plane_hfuncs

align 8
klobj fermi_plane_funcs
    sfield fermi_plane_funcs, OFF_PF_UPD,     dq drm_atomic_helper_update_plane
    sfield fermi_plane_funcs, OFF_PF_DIS,     dq drm_atomic_helper_disable_plane
    sfield fermi_plane_funcs, OFF_PF_DESTROY, dq drm_plane_cleanup
    sfield fermi_plane_funcs, OFF_PF_RESET,   dq drm_gem_reset_shadow_plane
    sfield fermi_plane_funcs, OFF_PF_DUP,     dq drm_gem_duplicate_shadow_plane_state
    sfield fermi_plane_funcs, OFF_PF_DSTATE,  dq drm_gem_destroy_shadow_plane_state
    send   fermi_plane_funcs, SZ_DRM_PLANE_F
kendobj fermi_plane_funcs

align 8
klobj fermi_crtc_hfuncs
    sfield fermi_crtc_hfuncs, OFF_CHF_FLUSH, dq fermi_crtc_flush
    sfield fermi_crtc_hfuncs, OFF_CHF_EN,    dq fermi_crtc_enable
    sfield fermi_crtc_hfuncs, OFF_CHF_DIS,   dq fermi_crtc_disable
    send   fermi_crtc_hfuncs, SZ_DRM_CRTC_HF
kendobj fermi_crtc_hfuncs

align 8
klobj fermi_crtc_funcs
    sfield fermi_crtc_funcs, OFF_CF_RESET,   dq drm_atomic_helper_crtc_reset
    sfield fermi_crtc_funcs, OFF_CF_DESTROY, dq drm_crtc_cleanup
    sfield fermi_crtc_funcs, OFF_CF_SETCFG,  dq drm_atomic_helper_set_config
    sfield fermi_crtc_funcs, OFF_CF_FLIP,    dq drm_atomic_helper_page_flip
    sfield fermi_crtc_funcs, OFF_CF_DUP,     dq drm_atomic_helper_crtc_duplicate_state
    sfield fermi_crtc_funcs, OFF_CF_DSTATE,  dq drm_atomic_helper_crtc_destroy_state
    sfield fermi_crtc_funcs, OFF_CF_ENVBL,   dq fermi_vbl_en
    sfield fermi_crtc_funcs, OFF_CF_DISVBL,  dq fermi_vbl_dis
    send   fermi_crtc_funcs, SZ_DRM_CRTC_F
kendobj fermi_crtc_funcs

align 8
klobj fermi_mode_funcs
    sfield fermi_mode_funcs, OFF_MCF_FBCREATE, dq drm_gem_fb_create
    sfield fermi_mode_funcs, OFF_MCF_CHECK,    dq drm_atomic_helper_check
    sfield fermi_mode_funcs, OFF_MCF_COMMIT,   dq drm_atomic_helper_commit
    send   fermi_mode_funcs, SZ_DRM_MC_F
kendobj fermi_mode_funcs

align 8
klobj fermi_drm_fops
    sfield fermi_drm_fops, OFF_FOPS_OWNER,  dq __this_module
    sfield fermi_drm_fops, OFF_FOPS_FLAGS,  dd K_FOP_UNSIGNED_OFF
    sfield fermi_drm_fops, OFF_FOPS_LLSEEK, dq noop_llseek
    sfield fermi_drm_fops, OFF_FOPS_READ,   dq drm_read
    sfield fermi_drm_fops, OFF_FOPS_POLL,   dq drm_poll
    sfield fermi_drm_fops, OFF_FOPS_IOCTL,  dq drm_ioctl
    sfield fermi_drm_fops, OFF_FOPS_COMPAT, dq drm_compat_ioctl
    sfield fermi_drm_fops, OFF_FOPS_MMAP,   dq drm_gem_mmap
    sfield fermi_drm_fops, OFF_FOPS_OPEN,   dq drm_open
    sfield fermi_drm_fops, OFF_FOPS_REL,    dq drm_release
    sfield fermi_drm_fops, OFF_FOPS_UNMAP,  dq drm_gem_get_unmapped_area
    send   fermi_drm_fops, SZ_FILE_OPERATIONS
kendobj fermi_drm_fops

align 8
klobj fermi_drm_driver
    sfield fermi_drm_driver, OFF_DDRV_OPEN,      dq fermi_drm_open
    sfield fermi_drm_driver, OFF_DDRV_POSTCLOSE, dq fermi_drm_postclose
    sfield fermi_drm_driver, OFF_DDRV_PRIME_IMP, dq drm_gem_shmem_prime_import_no_map
    sfield fermi_drm_driver, OFF_DDRV_PRIME_SG,  dq drm_gem_shmem_prime_import_sg_table
    sfield fermi_drm_driver, OFF_DDRV_DUMB,      dq drm_gem_shmem_dumb_create
    sfield fermi_drm_driver, OFF_DDRV_MAJ,       dd 6
    sfield fermi_drm_driver, OFF_DDRV_MIN,       dd 0
    sfield fermi_drm_driver, OFF_DDRV_PATCH,     dd 0
    sfield fermi_drm_driver, OFF_DDRV_NAME,      dq str_drm_name
    sfield fermi_drm_driver, OFF_DDRV_DESC,      dq str_drm_desc
    sfield fermi_drm_driver, OFF_DDRV_FEATS,     dd K_DRM_FEATS
    sfield fermi_drm_driver, OFF_DDRV_IOCTLS,    dq fermi_drm_ioctls
    sfield fermi_drm_driver, OFF_DDRV_NIOCTLS,   dd 7
    sfield fermi_drm_driver, OFF_DDRV_FOPS,      dq fermi_drm_fops
    send   fermi_drm_driver, SZ_DRM_DRIVER
kendobj fermi_drm_driver

section '__param' align 8
klobj __param_no_evo
    dq str_param_ne
    dq __this_module
    dq param_ops_int
    dw 0x01A4
    db 0xFF, 0
    dd 0
    dq no_evo
kendobj __param_no_evo

section '.modinfo' align 1
    db 'parmtype=no_evo:int', 0
    db 'parm=no_evo:Skip hardware EVO display init (default 0)', 0


include 'fermi_bridge_kms_init_p2.inc'
