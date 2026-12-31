/* fermi_bridge_abi.h - Shared Ring-0/Ring-3 UAPI Contract for fermi_bridge.ko v6.0 */
#ifndef FERMI_BRIDGE_ABI_H
#define FERMI_BRIDGE_ABI_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <stdint.h>
#include <sys/ioctl.h>
#endif

#define FERMI_BRIDGE_ABI_VER       0x00060100U
#define FERMI_BRIDGE_MAX_BUFS      64U
#define FERMI_BRIDGE_MAX_ALLOC     (128ULL * 1024ULL * 1024ULL)
#define FERMI_BRIDGE_MAX_GTT       (512ULL * 1024ULL * 1024ULL)
#define FERMI_BRIDGE_MMAP_SHIFT    28U
#define FERMI_BRIDGE_MMAP_BAR0     (0xF0ULL << FERMI_BRIDGE_MMAP_SHIFT)
#define FERMI_BRIDGE_MMAP_BAR1_WC  (0xF1ULL << FERMI_BRIDGE_MMAP_SHIFT)

#define FERMI_BRIDGE_CAP_PRAMIN_LOCK  0x08U
#define FERMI_BRIDGE_CAP_RING0_PM     0x10U
#define FERMI_BRIDGE_CAP_RING0_ENGINE 0x20U
#define FERMI_BRIDGE_CAP_DRM_RENDER   0x40U

struct fermi_bridge_info {
	uint32_t abi_version;
	uint16_t vendor_id;
	uint16_t device_id;
	uint32_t pci_bus;
	uint32_t pci_devfn;
	uint64_t bar0_phys;
	uint64_t bar0_size;
	uint64_t bar1_phys;
	uint64_t bar1_size;
	uint32_t msi_enabled;    /* bit0:MSI, 1:ARM, 2:KMS, 3:PRAMIN, 4:PM, 5:ENG, 6:RENDER */
	uint32_t irq_num;
	uint64_t irq_count;
	uint64_t gtt_used_bytes;
	uint64_t gtt_max_bytes;
	uint32_t active_bufs;
	uint32_t pcie_link_gen;
};

struct fermi_dma_alloc {
	uint64_t size;
	uint32_t flags;
	uint32_t handle;
	uint32_t n_pages;
	uint32_t pad;
	uint64_t mmap_offset;
	uint64_t first_dma_addr;
};

struct fermi_dma_pages {
	uint32_t handle;
	uint32_t start_page;
	uint32_t count;
	uint32_t pad;
	uint64_t user_ptr;
};

struct fermi_dma_free {
	uint32_t handle;
	uint32_t pad;
};

struct fermi_dma_export {
	uint32_t handle;
	uint32_t flags;
	int32_t  dmabuf_fd;
	uint32_t pad;
};

struct fermi_irq_ctl {
	uint32_t enable;
	uint32_t mask;
};

struct fermi_irq_wait {
	uint64_t min_seq;
	uint32_t timeout_ms;
	uint32_t last_intr;
	uint64_t irq_count;
};

struct fermi_pramin_op {
	uint64_t vram_addr;      /* < 0x20000000, 4B aligned */
	uint64_t val64;
	uint32_t op;             /* 0=RD32, 1=WR32, 2=WR64, 3=ZERO_4K */
	uint32_t flags;          /* bit0=NV_PBFB_FLUSH */
};

/* --- v6.0 Full Ring-0 Engine UAPI Structs (shared by /dev/fermi0 & /dev/dri/renderD*) --- */
struct fermi_pm_ctl {
	uint32_t cmd;            /* 0=status, 1=turbo(1575), 2=balanced(540), 3=deep_idle(17) */
	uint32_t arg;
	uint32_t mhz;            /* out: current GPC2 MHz */
	uint32_t therm_c;        /* out: live PTHERM C */
	uint32_t pm_mode;        /* out: 0=balanced, 1=turbo, 2=deep_idle */
	uint32_t throttle_cnt;   /* out: thermal guard triggers */
};

struct fermi_submit_req {
	uint64_t pb_user_ptr;    /* in: userspace uint32_t[pb_dwords] */
	uint32_t pb_dwords;      /* in: 1..3800 dwords */
	uint32_t flags;          /* in: bit0=ASYNC, bit1=NO_BOOST, bit2=FORCE_RESET */
	uint32_t wait_ms;        /* in: timeout ms (0->2000) */
	uint32_t status;         /* out: 0=ok, <0 errno */
	uint64_t fence_seq;      /* out: monotonic Ring-0 fence token */
	uint64_t gpu_ns;         /* out: hardware PTIMER elapsed ns */
	uint64_t aux_va;         /* in/out: optional scratch/code VA */
	uint64_t aux_len;        /* in: optional payload length */
};

struct fermi_userptr_dma {
	uint64_t user_ptr;       /* in: userspace virtual buffer */
	uint64_t vram_va;        /* in: GPU VRAM VA (< 0x60000000) */
	uint64_t size;           /* in: bytes (4..128 MiB) */
	uint32_t dir;            /* in: 0=H2D (write), 1=D2H (read) */
	uint32_t flags;          /* in: reserved (0) */
	uint64_t gpu_ns;         /* out: hardware DMA elapsed ns */
};

struct fermi_fence_wait {
	uint64_t fence_seq;      /* in: target sequence (0=latest) */
	uint32_t timeout_ms;     /* in: wait timeout ms (1..10000) */
	uint32_t status;         /* out: 0=done, -110=timeout */
	uint64_t completed_seq;  /* out: hardware completed seq */
};

struct fermi_vram_alloc {
	uint64_t size;           /* in: requested bytes */
	uint64_t align;          /* in: alignment (0->4096) */
	uint32_t flags;          /* in: bit0=BAR1_DIRECT, bit1=UPPER_VRAM */
	uint32_t pad;
	uint64_t gpu_va;         /* out: allocated GPU VA */
};

struct fermi_vram_free {
	uint64_t gpu_va;         /* in: GPU VA to release */
	uint64_t pad;
};

struct fermi_gpu_stat {
	uint32_t abi_ver;        /* 0x0600 */
	uint32_t mhz;
	uint32_t therm_c;
	uint32_t pm_mode;
	uint32_t clients;
	uint32_t resets;
	uint32_t caps;
	uint32_t irq_num;
	uint64_t vram_used;
	uint64_t vram_total;
	uint64_t gtt_used;
	uint64_t gtt_total;
	uint64_t launches;
	uint64_t dmas;
	uint64_t gpu_ns;
	uint64_t irq_count;
};

#define FERMI_IOC_MAGIC          'F'
#define FERMI_IOC_INFO           _IOR(FERMI_IOC_MAGIC,  1, struct fermi_bridge_info)
#define FERMI_IOC_ALLOC_DMA      _IOWR(FERMI_IOC_MAGIC, 2, struct fermi_dma_alloc)
#define FERMI_IOC_GET_PAGES      _IOWR(FERMI_IOC_MAGIC, 3, struct fermi_dma_pages)
#define FERMI_IOC_FREE_DMA       _IOW(FERMI_IOC_MAGIC,  4, struct fermi_dma_free)
#define FERMI_IOC_EXPORT_DMABUF  _IOWR(FERMI_IOC_MAGIC, 5, struct fermi_dma_export)
#define FERMI_IOC_IRQ_CTL        _IOW(FERMI_IOC_MAGIC,  6, struct fermi_irq_ctl)
#define FERMI_IOC_WAIT_IRQ       _IOWR(FERMI_IOC_MAGIC, 7, struct fermi_irq_wait)
#define FERMI_IOC_PRAMIN_OP      _IOWR(FERMI_IOC_MAGIC, 8, struct fermi_pramin_op)
#define FERMI_IOC_PM_CTL         _IOWR(FERMI_IOC_MAGIC, 9, struct fermi_pm_ctl)
#define FERMI_IOC_SUBMIT         _IOWR(FERMI_IOC_MAGIC, 10, struct fermi_submit_req)
#define FERMI_IOC_USERPTR_DMA    _IOWR(FERMI_IOC_MAGIC, 11, struct fermi_userptr_dma)
#define FERMI_IOC_FENCE_WAIT     _IOWR(FERMI_IOC_MAGIC, 12, struct fermi_fence_wait)
#define FERMI_IOC_VRAM_ALLOC     _IOWR(FERMI_IOC_MAGIC, 13, struct fermi_vram_alloc)
#define FERMI_IOC_VRAM_FREE      _IOW(FERMI_IOC_MAGIC,  14, struct fermi_vram_free)
#define FERMI_IOC_GPU_STAT       _IOR(FERMI_IOC_MAGIC,  15, struct fermi_gpu_stat)

#define DRM_IOCTL_FERMI_PM_CTL      _IOWR('d', 0x40, struct fermi_pm_ctl)
#define DRM_IOCTL_FERMI_SUBMIT      _IOWR('d', 0x41, struct fermi_submit_req)
#define DRM_IOCTL_FERMI_USERPTR_DMA _IOWR('d', 0x42, struct fermi_userptr_dma)
#define DRM_IOCTL_FERMI_FENCE_WAIT  _IOWR('d', 0x43, struct fermi_fence_wait)
#define DRM_IOCTL_FERMI_VRAM_ALLOC  _IOWR('d', 0x44, struct fermi_vram_alloc)
#define DRM_IOCTL_FERMI_VRAM_FREE   _IOW('d',  0x45, struct fermi_vram_free)
#define DRM_IOCTL_FERMI_GPU_STAT    _IOR('d',  0x46, struct fermi_gpu_stat)

#include "fermi_bridge_abi_v61.h"

#endif