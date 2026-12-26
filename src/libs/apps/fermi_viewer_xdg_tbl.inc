; fermi_viewer_xdg_tbl.inc - Pure FASM2 xdg-shell wl_interface descriptors (.data.rel.ro)

section '.data.rel.ro' writeable align 8

plobj xdg_shell_types
    dq 0, 0, 0, 0
    dq xdg_positioner_interface
    dq xdg_surface_interface
    dq wl_surface_interface
    dq xdg_toplevel_interface
    dq xdg_popup_interface
    dq xdg_surface_interface
    dq xdg_positioner_interface
    dq xdg_toplevel_interface
    dq wl_seat_interface
    dq 0, 0, 0
    dq wl_seat_interface
    dq 0
    dq wl_seat_interface
    dq 0, 0
    dq wl_output_interface
    dq wl_seat_interface
    dq 0
    dq xdg_positioner_interface
    dq 0
pendobj xdg_shell_types

plobj xdg_wm_base_reqs
    dq xs_destroy,    xs_empty, xdg_shell_types
    dq xs_create_pos, xs_n,     xdg_shell_types + 32
    dq xs_get_xs,     xs_no,    xdg_shell_types + 40
    dq xs_pong,       xs_u,     xdg_shell_types
pendobj xdg_wm_base_reqs

plobj xdg_wm_base_evts
    dq xs_ping,       xs_u,     xdg_shell_types
pendobj xdg_wm_base_evts

plobj xdg_wm_base_interface
    dq xs_if_wmb
    dd 7, 4
    dq xdg_wm_base_reqs
    dd 1, 0
    dq xdg_wm_base_evts
pendobj xdg_wm_base_interface

plobj xdg_pos_reqs
    dq xs_destroy,    xs_empty, xdg_shell_types
    dq xs_set_size,   xs_ii,    xdg_shell_types
    dq xs_set_ar,     xs_iiii,  xdg_shell_types
    dq xs_set_anch,   xs_u,     xdg_shell_types
    dq xs_set_grav,   xs_u,     xdg_shell_types
    dq xs_set_ca,     xs_u,     xdg_shell_types
    dq xs_set_off,    xs_ii,    xdg_shell_types
    dq xs_set_react,  xs_3,     xdg_shell_types
    dq xs_set_ps,     xs_3ii,   xdg_shell_types
    dq xs_set_pc,     xs_3u,    xdg_shell_types
pendobj xdg_pos_reqs

plobj xdg_positioner_interface
    dq xs_if_pos
    dd 7, 10
    dq xdg_pos_reqs
    dd 0, 0
    dq 0
pendobj xdg_positioner_interface

plobj xdg_surf_reqs
    dq xs_destroy,    xs_empty, xdg_shell_types
    dq xs_get_top,    xs_n,     xdg_shell_types + 56
    dq xs_get_pop,    xs_nqoo,  xdg_shell_types + 64
    dq xs_set_wg,     xs_iiii,  xdg_shell_types
    dq xs_ack_cfg,    xs_u,     xdg_shell_types
pendobj xdg_surf_reqs

plobj xdg_surf_evts
    dq xs_configure,  xs_u,     xdg_shell_types
pendobj xdg_surf_evts

plobj xdg_surface_interface
    dq xs_if_surf
    dd 7, 5
    dq xdg_surf_reqs
    dd 1, 0
    dq xdg_surf_evts
pendobj xdg_surface_interface

plobj xdg_top_reqs
    dq xs_destroy,    xs_empty, xdg_shell_types
    dq xs_set_par,    xs_qo,    xdg_shell_types + 88
    dq xs_set_title,  xs_s,     xdg_shell_types
    dq xs_set_appid,  xs_s,     xdg_shell_types
    dq xs_show_wm,    xs_ouii,  xdg_shell_types + 96
    dq xs_move,       xs_ou,    xdg_shell_types + 128
    dq xs_resize,     xs_ouu,   xdg_shell_types + 144
    dq xs_set_max,    xs_ii,    xdg_shell_types
    dq xs_set_min,    xs_ii,    xdg_shell_types
    dq xs_set_maxd,   xs_empty, xdg_shell_types
    dq xs_unset_maxd, xs_empty, xdg_shell_types
    dq xs_set_fs,     xs_qo,    xdg_shell_types + 168
    dq xs_unset_fs,   xs_empty, xdg_shell_types
    dq xs_set_mind,   xs_empty, xdg_shell_types
pendobj xdg_top_reqs

plobj xdg_top_evts
    dq xs_configure,  xs_iia,   xdg_shell_types
    dq xs_close,      xs_empty, xdg_shell_types
    dq xs_cfg_bnds,   xs_4ii,   xdg_shell_types
    dq xs_wm_caps,    xs_5a,    xdg_shell_types
pendobj xdg_top_evts

plobj xdg_toplevel_interface
    dq xs_if_top
    dd 7, 14
    dq xdg_top_reqs
    dd 4, 0
    dq xdg_top_evts
pendobj xdg_toplevel_interface

plobj xdg_pop_reqs
    dq xs_destroy,    xs_empty, xdg_shell_types
    dq xs_grab,       xs_ou,    xdg_shell_types + 176
    dq xs_repos,      xs_3ou,   xdg_shell_types + 192
pendobj xdg_pop_reqs

plobj xdg_pop_evts
    dq xs_configure,  xs_iiii,  xdg_shell_types
    dq xs_pop_done,   xs_empty, xdg_shell_types
    dq xs_reposd,     xs_3u,    xdg_shell_types
pendobj xdg_pop_evts

plobj xdg_popup_interface
    dq xs_if_pop
    dd 7, 3
    dq xdg_pop_reqs
    dd 3, 0
    dq xdg_pop_evts
pendobj xdg_popup_interface

; Wayland listener tables (function pointers in RELRO)
plobj wl_wm_ls
    dq wl_cb_wm_ping
pendobj wl_wm_ls
plobj wl_reg_ls
    dq wl_cb_reg_global
    dq wl_cb_reg_rem
pendobj wl_reg_ls
plobj wl_xs_ls
    dq wl_cb_xs_cfg
pendobj wl_xs_ls
plobj wl_top_ls
    dq wl_cb_top_cfg
    dq wl_cb_top_close
    dq 0, 0
pendobj wl_top_ls
plobj wl_buf_ls
    dq wl_cb_buf_rel
pendobj wl_buf_ls
