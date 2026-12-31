/* fermi_bridge_abi_v61.h - v6.1 Ring-0 Telemetry V1, Thermal Cap & HW VBlank UAPI */
#ifndef FERMI_BRIDGE_ABI_V61_H
#define FERMI_BRIDGE_ABI_V61_H

#define FERMI_BRIDGE_CAP_HW_VBLANK    0x80U
#define FERMI_BRIDGE_CAP_SELF_HEAL    0x100U
#define FERMI_PM_CMD_SET_THERM_CAP    4U

/* Versioned lock-minimal telemetry snapshot (88 bytes, /dev/fermi0 & renderD*) */
struct fermi_telem_v1 {
	uint32_t struct_size;        /* 88 */
	uint32_t abi_version;        /* 0x00060200U */
	uint32_t therm_c;            /* live PTHERM C */
	uint32_t mhz;                /* current GPC2 MHz (17 / 540 / 1575) */
	uint32_t power_state;        /* 0=balanced, 1=turbo, 2=deep_idle */
	uint32_t active_clients;     /* open /dev/fermi0 + renderD* contexts */
	uint32_t therm_cap_c;        /* soft thermal ceiling C (60..82, default 75) */
	uint32_t resets;             /* PFIFO watchdog soft-resets */
	uint32_t thermal_throttles;  /* hysteresis throttle trip count */
	uint32_t boost_refs;         /* active per-FD turbo boost refcount */
	uint64_t launches;           /* total Ring-0 compute/3D submits */
	uint64_t gpu_busy_ns;        /* monotonic hardware PTIMER busy ns */
	uint64_t dma_bytes;          /* total Ring-0 userptr DMA bytes */
	uint64_t vram_used_bytes;    /* allocated VRAM heap bytes */
	uint64_t vram_total_bytes;   /* total mapped VRAM bytes (480 MiB) */
	uint64_t vblank_count;       /* hardware NV_PDISP VBlank IRQ counter */
};

#define FERMI_IOC_TELEM_V1          _IOR(FERMI_IOC_MAGIC, 16, struct fermi_telem_v1)
#define DRM_IOCTL_FERMI_TELEM_V1    _IOR('d', 0x47, struct fermi_telem_v1)

#endif
