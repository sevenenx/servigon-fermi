"""Emit stable versioned dist/fermi_uapi.h & Pure-FASM2 dist/fermi_uapi.inc."""
from pathlib import Path


def emit_dist_uapi(root: Path) -> list[Path]:
    dist = root / "dist"
    kmod = root / "kmod"
    dist.mkdir(parents=True, exist_ok=True)
    # 1. dist/fermi_uapi.h (standalone merged C UAPI header)
    h1 = (kmod / "fermi_bridge_abi.h").read_text(encoding="utf-8")
    h2 = (kmod / "fermi_bridge_abi_v61.h").read_text(encoding="utf-8")
    h2_body = "\n".join(
        l for l in h2.splitlines()
        if not l.startswith(("#ifndef", "#define FERMI_BRIDGE_ABI_V61_H", "#endif"))
    )
    merged_h = h1.replace('#include "fermi_bridge_abi_v61.h"', h2_body)
    merged_h = "\n".join(l for l in merged_h.splitlines() if l.strip()) + "\n"
    out_h = dist / "fermi_uapi.h"
    out_h.write_text(merged_h, encoding="utf-8")

    # 2. dist/fermi_uapi.inc (Pure-FASM2 UAPI constants + ioctl numbers + struct offsets)
    inc_uapi = (kmod / "fermi_bridge_uapi.inc").read_text(encoding="utf-8")
    inc_out = [
        "; =============================================================================",
        "; dist/fermi_uapi.inc - Auto-Generated Pure-FASM2 Ring-0 UAPI Contract (v6.2)",
        "; Include directly in FASM2 consumers (0 hardcoded ioctl numbers or offsets!)",
        "; =============================================================================",
        "FERMI_BRIDGE_ABI_VER    = 0x00060200",
        "FERMI_CAP_SELF_HEAL     = 0x100",
        "FERMI_IOC_INFO          = 0x80584601",
        "FERMI_IOC_ALLOC_DMA     = 0xC0284602",
        "FERMI_IOC_GET_PAGES     = 0xC0184603",
        "FERMI_IOC_FREE_DMA      = 0x40084604",
        "FERMI_IOC_EXPORT_DMABUF = 0xC0104605",
        "FERMI_IOC_IRQ_CTL       = 0x40084606",
        "FERMI_IOC_WAIT_IRQ      = 0xC0184607",
        "FERMI_IOC_PRAMIN_OP     = 0xC0184608",
        "FERMI_IOC_PM_CTL        = 0xC0184609",
        "FERMI_IOC_SUBMIT        = 0xC038460A",
        "FERMI_IOC_USERPTR_DMA   = 0xC028460B",
        "FERMI_IOC_FENCE_WAIT    = 0xC018460C",
        "FERMI_IOC_VRAM_ALLOC    = 0xC020460D",
        "FERMI_IOC_VRAM_FREE     = 0x4010460E",
        "FERMI_IOC_GPU_STAT      = 0x8060460F",
        "FERMI_IOC_TELEM_V1      = 0x80584610",
        "DRM_IOC_FERMI_PM_CTL    = 0xC0186440",
        "DRM_IOC_FERMI_SUBMIT    = 0xC0386441",
        "DRM_IOC_FERMI_USERPTR   = 0xC0286442",
        "DRM_IOC_FERMI_FENCE     = 0xC0186443",
        "DRM_IOC_FERMI_VALLOC    = 0xC0206444",
        "DRM_IOC_FERMI_VFREE     = 0x40106445",
        "DRM_IOC_FERMI_STAT      = 0x80606446",
        "DRM_IOC_FERMI_TELEM_V1  = 0x80586447",
        "FERMI_PM_CMD_STATUS     = 0",
        "FERMI_PM_CMD_TURBO      = 1",
        "FERMI_PM_CMD_BALANCED   = 2",
        "FERMI_PM_CMD_DEEP_IDLE  = 3",
        "FERMI_PM_CMD_THERM_CAP  = 4",
        "FERMI_SGEMM_TRANS_B     = 1",
        "FERMI_SGEMM_ADD_BIAS    = 2",
        "FERMI_SGEMM_TRANS_A     = 4",
        "FERMI_SGEMM_BETA_ADD_C  = 8",
        "",
        inc_uapi,
    ]
    out_inc = dist / "fermi_uapi.inc"
    out_inc.write_text("\n".join(inc_out) + "\n", encoding="utf-8")
    return [out_h, out_inc]
