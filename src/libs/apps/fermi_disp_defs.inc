; =============================================================================
; fermi_disp_defs.inc - Shared ABI Struct Offsets for Pure FASM2 fermi-display
; =============================================================================

FDCB_MAX_OUTS    = 16
FDCB_MAX_CONNS   = 16
FDCB_MAX_I2C     = 16
FDP_MAX_PORTS    = 3

FDP_SINK_NONE    = 0
FDP_SINK_DP      = 1
FDP_SINK_TMDS    = 2

; fdcb_out_t (16 bytes)
DO_IDX           = 0
DO_TYPE          = 1
DO_I2C_IDX       = 2
DO_HEADS         = 3
DO_CONN_IDX      = 4
DO_LOC           = 5
DO_ORS           = 6
DO_RAW0          = 8
DO_RAW1          = 12
SZ_FDCB_OUT      = 16

; fdcb_conn_t (12 bytes)
DC_IDX           = 0
DC_TYPE          = 1
DC_LOC           = 2
DC_HPD           = 3
DC_HPD_GPIO      = 4
DC_RAW           = 8
SZ_FDCB_CONN     = 12

; fdcb_i2c_t (8 bytes)
DI_IDX           = 0
DI_ACCESS        = 1
DI_RD_PORT       = 2
DI_WR_PORT       = 3
DI_RAW           = 4
SZ_FDCB_I2C      = 8

; fdcb_info_t (592 bytes)
DF_DCB_VER       = 0
DF_N_OUTS        = 4
DF_N_CONNS       = 8
DF_N_I2C         = 12
DF_OUTS          = 16
DF_CONNS         = 272
DF_I2CS          = 464
SZ_FDCB_INFO     = 592

; fedid_info_t (88 bytes)
ED_VALID         = 0
ED_MFG           = 4
ED_MODEL         = 8
ED_SERIAL        = 24
ED_PROD_CODE     = 40
ED_PCLK_KHZ      = 44
ED_HACTIVE       = 48
ED_VACTIVE       = 52
ED_HTOTAL        = 56
ED_VTOTAL        = 60
ED_HSYNC_OFF     = 64
ED_HSYNC_W       = 68
ED_VSYNC_OFF     = 72
ED_VSYNC_W       = 76
ED_NHSYNC        = 80
ED_NVSYNC        = 81
ED_REFRESH_HZ    = 84
SZ_FEDID_INFO    = 88

; fdp_port_state_t (272 bytes)
DP_PORT_IDX      = 0
DP_SOR_IDX       = 4
DP_AUX_CH        = 8
DP_I2C_REG       = 12
DP_HPD_GPIO      = 16
DP_HPD_HIGH      = 20
DP_AUX_STAT      = 24
DP_SINK_TYPE     = 28
DP_DPCD          = 32
DP_EDID_RAW      = 48
DP_EDID          = 176
DP_TRAIN_LANES   = 264
DP_TRAIN_BW      = 265
DP_TRAIN_OK      = 268
SZ_FDP_PORT      = 272

; fevo_mode_t (48 bytes)
EM_HACTIVE       = 0
EM_VACTIVE       = 4
EM_HSYNC_END     = 8
EM_HBLANK_START  = 12
EM_HBLANK_END    = 16
EM_HTOTAL        = 20
EM_VSYNC_END     = 24
EM_VBLANK_START  = 28
EM_VBLANK_END    = 32
EM_VTOTAL        = 36
EM_PCLK_KHZ      = 40
EM_NHSYNC        = 44
EM_NVSYNC        = 45
SZ_FEVO_MODE     = 48

; fevo_report_t (128 bytes)
ER_EVO_CLASS     = 0
ER_CORE_PB_DW    = 4
ER_BASE_PB_DW    = 8
ER_FB_VA0        = 16
ER_FB_VA1        = 24
ER_FB_PITCH      = 32
ER_CURS_BEFORE   = 36
ER_CURS_ACTIVE   = 40
ER_CURS_AFTER    = 44
ER_CURS_POS      = 48
ER_HEAD0_RG_CTRL = 52
ER_HEAD0_RG_SIZE = 56
ER_HEAD0_VLINE   = 60
ER_HEAD0_HLINE   = 64
ER_VBLANK_MASK   = 68
ER_FLIPS_OK      = 72
ER_SINK_CONN     = 76
ER_MODE          = 80
SZ_FEVO_REPORT   = 128
