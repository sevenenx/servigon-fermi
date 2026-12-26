; fermi_viewer_str.inc - String literals for fermi-viewer (.rodata)

plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_env_sdir
    db 'FERMI_SHADER_DIR', 0
pendobj k_env_sdir
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_def_sdir
    db FERMI_DEFAULT_DIST_DIR, 0
pendobj k_def_sdir
plobj k_s_auto
    db 'auto', 0
pendobj k_s_auto
plobj k_s_x11
    db 'x11', 0
pendobj k_s_x11
plobj k_s_wayland
    db 'wayland', 0
pendobj k_s_wayland
plobj k_a_sock
    db '--sock', 0
pendobj k_a_sock
plobj k_a_shd
    db '--shaders', 0
pendobj k_a_shd
plobj k_a_be
    db '--backend', 0
pendobj k_a_be
plobj k_a_w
    db '--width', 0
pendobj k_a_w
plobj k_a_h
    db '--height', 0
pendobj k_a_h
plobj k_a_hf
    db '--headless-frames', 0
pendobj k_a_hf
plobj k_a_wf
    db '--window-frames', 0
pendobj k_a_wf
plobj k_a_frgba
    db '--full-rgba', 0
pendobj k_a_frgba
plobj k_err_conn
    db '[fermi-viewer] cannot connect %s', 10, 0
pendobj k_err_conn
plobj k_err_3d
    db '3d_init fail', 10, 0
pendobj k_err_3d
plobj k_err_img
    db 'headless image check failed', 10, 0
pendobj k_err_img
plobj k_err_dpy
    db '[fermi-viewer] no Wayland/X11 display available', 10, 0
pendobj k_err_dpy
plobj k_init_title
    db 'Fermi-Servigon GF108M 0x9197 Live 3D', 0
pendobj k_init_title
plobj k_wl_lbl
    db 'Wayland wl_shm', 0
pendobj k_wl_lbl
plobj k_x11_lbl
    db 'X11 XShm', 0
pendobj k_x11_lbl
plobj k_wl_be
    db 'wayland-wl_shm', 0
pendobj k_wl_be
plobj k_x11_be
    db 'x11-xshm', 0
pendobj k_x11_be
plobj k_pm_gtt
    db 'turbo-xrgb8888', 0
pendobj k_pm_gtt
plobj k_pm_565
    db 'rgb565-2x2', 0
pendobj k_pm_565
plobj k_pm_bar1
    db 'bar1-rgba', 0
pendobj k_pm_bar1
plobj k_fmt_hl
    db '[VIEWER-HEADLESS] %ux%u %u frames: %.1f FPS wall (%.1f FPS GPU+Detile), '
    db '%.2f Mtri/s, lit=%u, %u MHz, %uC', 10, 0
pendobj k_fmt_hl
plobj k_fmt_title
    db 'Fermi-Servigon GF108M [%s %ux%u] GPU %.0f FPS | Win %.1f FPS | '
    db '%.2f Mtri/s | %u MHz | %uC', 0
pendobj k_fmt_title
plobj k_fmt_win
    db '[VIEWER-WINDOW] backend=%s prime=%s %ux%u %u frames: '
    db '%.1f FPS present, %.1f FPS GPU+Detile, %u MHz, %uC', 10, 0
pendobj k_fmt_win
