; =============================================================================
; fermi_pfifo_tbl.inc - Verified GF100 RAMFC & VA_LIMIT Constant Table (Data)
; =============================================================================
align 4
ramfc_const_tbl:
    dd 0x010, 0x0000FACE,  0x030, 0xFFFFF902,  0x054, 0x00000002
    dd 0x084, 0x20400000,  0x094, 0x30000FFF,  0x09C, 0x00000100
    dd 0x0A4, 0x1F1F1F1F,  0x0A8, 0x1F1F1F1F,  0x0AC, 0x0000001F
    dd 0x0B8, 0xF8000000,  0x0F8, 0x10003080,  0x0FC, 0x10000010
    dd 0x208, 0xFFFFFFFF,  0x20C, 0x000000FF,  0xFFFFFFFF, 0
