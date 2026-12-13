/* fermi_bridge_abi.h - Shared Ring-0/Ring-3 UAPI Contract for fermi_bridge.ko */
#ifndef FERMI_BRIDGE_ABI_H
#define FERMI_BRIDGE_ABI_H

#ifdef __KERNEL__
#include <linux/ioctl.h>
#include <linux/types.h>
#else
#include <stdint.h>
#include <sys/ioctl.h>
#endif

#define FERMI_BRIDGE_ABI_VER      0x00030000U
#define FERMI_BRIDGE_MAX_BUFS     64U
#define FERMI_BRIDGE_MAX_ALLOC    (128ULL * 1024ULL * 1024ULL)
#define FERMI_BRIDGE_MAX_GTT      (512ULL * 1024ULL * 1024ULL)
#define FERMI_BRIDGE_MMAP_SHIFT   28U
#define FERMI_BRIDGE_MMAP_BAR0    (0xF0ULL << FERMI_BRIDGE_MMAP_SHIFT)
#define FERMI_BRIDGE_MMAP_BAR1_WC (0xF1ULL << FERMI_BRIDGE_MMAP_SHIFT)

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
	uint32_t msi_enabled;    /* bit0: MSI allocated, bit1: IRQ armed */
	uint32_t irq_num;
	uint64_t irq_count;
	uint64_t gtt_used_bytes;
	uint64_t gtt_max_bytes;
	uint32_t active_bufs;
	uint32_t pcie_link_gen;
};

struct fermi_dma_alloc {
	uint64_t size;           /* in: requested bytes; out: page-aligned bytes */
	uint32_t flags;          /* in: reserved (0) */
	uint32_t handle;         /* out: buffer handle (1..64) */
	uint32_t n_pages;        /* out: number of 4 KiB pages */
	uint32_t pad;
	uint64_t mmap_offset;    /* out: byte offset for mmap(/dev/fermi0) */
	uint64_t first_dma_addr; /* out: bus address of page 0 */
};

struct fermi_dma_pages {
	uint32_t handle;         /* in: buffer handle */
	uint32_t start_page;     /* in: first page index */
	uint32_t count;          /* in: number of pages to fetch */
	uint32_t pad;
	uint64_t user_ptr;       /* in: uint64_t __user *dma_addrs[count] */
};

struct fermi_dma_free {
	uint32_t handle;
	uint32_t pad;
};

struct fermi_dma_export {
	uint32_t handle;         /* in: buffer handle */
	uint32_t flags;          /* in: O_CLOEXEC | O_RDWR */
	int32_t  dmabuf_fd;      /* out: exported Linux dma-buf FD */
	uint32_t pad;
};

struct fermi_irq_ctl {
	uint32_t enable;         /* in: 1=arm PGRAPH MSI, 0=disarm */
	uint32_t mask;           /* in: 0=default (stall+nonstall), bit0=stall, bit1=nonstall */
};

struct fermi_irq_wait {
	uint64_t min_seq;        /* in: wait until irq_count >= min_seq */
	uint32_t timeout_ms;     /* in: max wait ms (1..10000) */
	uint32_t last_intr;      /* out: last PMC_INTR_0 | (PMC_INTR_1 << 16) */
	uint64_t irq_count;      /* out: current hardware MSI count */
};

#define FERMI_IOC_MAGIC         'F'
#define FERMI_IOC_INFO          _IOR(FERMI_IOC_MAGIC, 1, struct fermi_bridge_info)
#define FERMI_IOC_ALLOC_DMA     _IOWR(FERMI_IOC_MAGIC, 2, struct fermi_dma_alloc)
#define FERMI_IOC_GET_PAGES     _IOWR(FERMI_IOC_MAGIC, 3, struct fermi_dma_pages)
#define FERMI_IOC_FREE_DMA      _IOW(FERMI_IOC_MAGIC, 4, struct fermi_dma_free)
#define FERMI_IOC_EXPORT_DMABUF _IOWR(FERMI_IOC_MAGIC, 5, struct fermi_dma_export)
#define FERMI_IOC_IRQ_CTL       _IOW(FERMI_IOC_MAGIC, 6, struct fermi_irq_ctl)
#define FERMI_IOC_WAIT_IRQ      _IOWR(FERMI_IOC_MAGIC, 7, struct fermi_irq_wait)

#endif
