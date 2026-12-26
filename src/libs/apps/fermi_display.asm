; =============================================================================
; fermi_display.asm - Pure FASM2 GF108M Display / DCB / HPD / DP-AUX / EVO CLI
; =============================================================================
format ELF64
include 'pic_abi.inc'
include 'fermi_disp_defs.inc'

extrn getenv
extrn strcmp
extrn atoi
extrn memset
extrn printf
extrn fprintf
extrn fflush
extrn usleep
extrn stdout
extrn stderr
extrn fermi_open
extrn fermi_close
extrn fermi_disp_rd32
extrn fdcb_parse_vbios
extrn fdcb_out_type_name
extrn fdcb_conn_type_name
extrn fdp_read_hpd
extrn fdp_probe_port
extrn fdp_train_link
extrn fevo_mode_720p
extrn fevo_mode_1080p
extrn fevo_mode_from_edid
extrn fevo_run_scanout_test

section '.rodata' align 8
plobj k_env_sock
    db 'FERMI_SOCK', 0
pendobj k_env_sock
plobj k_def_sock
    db '/tmp/fermi_drv.sock', 0
pendobj k_def_sock
plobj k_def_vbios
    db '/var/lib/fermi-drv/gf108m_vbios.rom', 0
pendobj k_def_vbios
plobj k_a_json
    db '--json', 0
pendobj k_a_json
plobj k_a_noaux
    db '--no-aux', 0
pendobj k_a_noaux
plobj k_a_evo
    db '--evo-test', 0
pendobj k_a_evo
plobj k_a_train
    db '--train', 0
pendobj k_a_train
plobj k_a_1080p
    db '--1080p', 0
pendobj k_a_1080p
plobj k_a_watch
    db '--watch-hpd', 0
pendobj k_a_watch
plobj k_a_sock
    db '--sock', 0
pendobj k_a_sock
plobj k_a_vbios
    db '--vbios', 0
pendobj k_a_vbios
plobj k_a_help
    db '--help', 0
pendobj k_a_help
plobj k_a_h
    db '-h', 0
pendobj k_a_h
plobj k_usage
    db 'Usage: fermi-display [--json|--no-aux|--evo-test|--train|--1080p|--watch-hpd SEC|--sock PATH|--vbios PATH|--help]', 10, 0
pendobj k_usage
plobj k_empty
    db 0
pendobj k_empty
plobj k_comma
    db ',', 0
pendobj k_comma
plobj k_err_vbios
    db 'fermi-display: bad VBIOS %s', 10, 0
pendobj k_err_vbios
plobj k_err_conn
    db 'fermi-display: cannot connect to %s', 10, 0
pendobj k_err_conn
plobj k_err_evo
    db 'fermi-display: EVO scanout test failed (%d)', 10, 0
pendobj k_err_evo
plobj k_fmt_j_hdr
    db '{"pdisp_cap":"0x%08x","evo_class":"0x%04x","evo_ch":[%u,%u,%u],'
    db '"gpio_ext":["0x%08x","0x%08x"],"sor_pwr":["0x%08x","0x%08x","0x%08x","0x%08x"],'
    db '"dcb_ver":"0x%02x","connectors":[', 0
pendobj k_fmt_j_hdr
plobj k_fmt_j_conn
    db '%s{"idx":%u,"type":"%s","raw_type":%u,"hpd":%u,"hpd_gpio":%u}', 0
pendobj k_fmt_j_conn
plobj k_fmt_j_m1
    db '],"outputs":[', 0
pendobj k_fmt_j_m1
plobj k_fmt_j_out
    db '%s{"idx":%u,"type":"%s","conn":%u,"i2c":%u,"ors":%u}', 0
pendobj k_fmt_j_out
plobj k_fmt_j_m2
    db '],"dp_aux":[', 0
pendobj k_fmt_j_m2
plobj k_fmt_j_dp
    db '%s{"ch":%d,"hpd":%d,"sink":%d,"stat":"0x%08x","edid_valid":%d,'
    db '"mfg":"%s","model":"%s","serial":"%s","w":%u,"h":%u,"hz":%u}', 0
pendobj k_fmt_j_dp
plobj k_fmt_j_end
    db ']}', 10, 0
pendobj k_fmt_j_end
plobj k_fmt_watch
    db 'HPD[DP-%d] t=%.1fs: hpd=%d (gpio=%d aux_stat=0x%08x)', 10, 0
pendobj k_fmt_watch
plobj k_fmt_evo
    db 'EVO_TEST_OK class=0x%04x mode=%ux%u@%ukHz core_dw=%u base_dw=%u '
    db 'curs_ch=(0x%x->0x%x->0x%x) head0_rg=(0x%x,0x%x) pos=(%u,%u) flips=%u sink=%d', 10, 0
pendobj k_fmt_evo
plobj k_fmt_t1
    db '=== Fermi-Servigon GF108M Display Engine (NV_PDISP EVO 0x%04X, DCB 0x%02X) ===', 10, 0
pendobj k_fmt_t1
plobj k_fmt_t2
    db '  PDISP_CAP=0x%08x  EVO_CH[0..2]=(0x%08x, 0x%08x, 0x%08x)', 10, 0
pendobj k_fmt_t2
plobj k_fmt_t3
    db '  PMGR_GPIO_EXT=(0x%08x, 0x%08x)  SOR_PWR[0..3]=(0x%x,0x%x,0x%x,0x%x)', 10, 0
pendobj k_fmt_t3
plobj k_fmt_t4
    db '  Physical Connectors (%u):', 10, 0
pendobj k_fmt_t4
plobj k_fmt_tc
    db '    CONN[%u]: %-7s (type=0x%02x, hpd=0x%02x, gpio=%u) %s', 10, 0
pendobj k_fmt_tc
plobj k_mux_prot
    db '[i915-muxed: PROTECTED]', 0
pendobj k_mux_prot
plobj k_gf_dir
    db '[GF108M-direct]', 0
pendobj k_gf_dir
plobj k_s_dp
    db 'DP', 0
pendobj k_s_dp
plobj k_s_tmds
    db 'TMDS/DVI', 0
pendobj k_s_tmds
plobj k_s_disc
    db 'disconnected', 0
pendobj k_s_disc
plobj k_s_trn
    db ' [LINK-TRAINED]', 0
pendobj k_s_trn
plobj k_fmt_dp_ok
    db '  DP-%d (SOR%u/AUX%u/GPIO%u): CONNECTED [%s] %s %s (%s) %ux%u@%uHz pclk=%ukHz%s', 10, 0
pendobj k_fmt_dp_ok
plobj k_fmt_dp_no
    db '  DP-%d (SOR%u/AUX%u/GPIO%u): %s (HPD=%d, AUX_STAT=0x%08x)', 10, 0
pendobj k_fmt_dp_no
align 8
plobj k_half
    dq 0x3FE0000000000000       ; 0.5
pendobj k_half

section '.text' executable align 16

include 'fermi_display_p2.inc'
