/* fermi_bridge_priv.h - Internal Kernel Structures for fermi_bridge.ko v4.1 */
#ifndef FERMI_BRIDGE_PRIV_H
#define FERMI_BRIDGE_PRIV_H

#include <linux/atomic.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/interrupt.h>
#include <linux/kref.h>
#include <linux/mm.h>
#include <linux/mutex.h>
#include <linux/pci.h>
#include <linux/poll.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>
#include <linux/workqueue.h>

#include "fermi_bridge_abi.h"

#define FERMI_DP_PORTS      3U /* DP-1(SOR1/AUX0), DP-2(SOR2/AUX1), DP-3(SOR3/AUX2) */
#define FERMI_HEADS         2U /* GF108M has 2 hardware display heads (HEAD 0 & 1) */
#define FERMI_SINK_NONE     0
#define FERMI_SINK_DP       1
#define FERMI_SINK_TMDS     2

/* Dedicated 32 MiB VRAM display partition accessed purely via PRAMIN (ZERO BAR3/MMU!) */
#define FERMI_DISP_VRAM_BASE 0x20000000ULL
#define FERMI_DISP_INST_OFF  0x00000000U /* 64 KiB EVO inst + RAMHT + DMAOBJ */
#define FERMI_DISP_PB_OFF    0x00040000U /*  4 KiB EVO Core pushbuffer */
#define FERMI_DISP_FB0_OFF   0x00100000U /* 15 MiB HEAD 0 scanout framebuffer */
#define FERMI_DISP_FB1_OFF   0x01000000U /* 15 MiB HEAD 1 scanout framebuffer */
#define FERMI_DISP_FB_MAXSZ  0x00F00000U /* 15 MiB max per head */

struct fermi_dev;
struct fermi_kms;

struct fermi_dp_port {
	u8  port_idx;     /* 0..2 */
	u8  sor_idx;      /* 1..3 (NEVER SOR0 LVDS!) */
	u8  aux_ch;       /* 0..2 */
	u8  hpd_gpio;     /* 1, 19, 15 */
	u32 i2c_reg;      /* 0x00E764, 0x00E780, 0x00E79C */
	int sink_type;    /* FERMI_SINK_NONE / DP / TMDS */
	int edid_valid;
	u8  dpcd[16];
	u8  edid[128];
	u8  lanes;
	u8  bw;           /* 0x06=RBR, 0x0A=HBR */
	u8  ef;
	int trained;
};

struct fermi_evo_mode {
	u32 hactive, vactive;
	u32 hsync_end, hblank_end, hblank_start, htotal;
	u32 vsync_end, vblank_end, vblank_start, vtotal;
	u32 blankus, pclk_khz;
	u8  nhsync, nvsync;
};

struct fermi_dma_buf {
	struct kref       ref;
	struct fermi_dev *fdev;
	struct page     **pages;
	dma_addr_t       *dma_addrs;
	uint32_t          n_pages;
	uint64_t          size;
	uint32_t          handle;
};

struct fermi_file_ctx {
	struct fermi_dev     *fdev;
	struct mutex          lock;
	struct fermi_dma_buf *bufs[FERMI_BRIDGE_MAX_BUFS];
	int                   armed_irq;
	uint64_t              seen_irq;
};

struct fermi_dev {
	struct pci_dev   *pdev;
	void __iomem     *bar0;
	int               vram_ready;
	int               evo_ready;
	u32               evo_put;
	u32               head_pitch[FERMI_HEADS];
	u8               *fb_shadow[FERMI_HEADS];
	u32               fb_shadow_pitch[FERMI_HEADS];
	u32               fb_shadow_h[FERMI_HEADS];
	struct mutex      disp_lock;
	dev_t             devt;
	struct cdev       cdev;
	struct class     *cls;
	struct device    *devnode;
	int               msi_enabled;
	int               irq_num;
	atomic_t          irq_armed;
	atomic_t          spurious_run;
	atomic64_t        irq_cnt;
	u32               last_intr;
	u32               irq_mode;
	wait_queue_head_t irq_wq;
	struct mutex      gtt_lock;
	uint64_t          gtt_used;
	uint32_t          active_bufs;
	struct fermi_kms *kms;
	int               kms_active;
};

void fermi_buf_release(struct kref *ref);
struct fermi_dma_buf *fermi_get_buf(struct fermi_file_ctx *ctx, uint32_t h);
long fermi_dma_ioctl_alloc(struct fermi_file_ctx *ctx, unsigned long arg);
long fermi_dma_ioctl_pages(struct fermi_file_ctx *ctx, unsigned long arg);
long fermi_dma_ioctl_free(struct fermi_file_ctx *ctx, unsigned long arg);
int  fermi_dma_mmap(struct fermi_file_ctx *ctx, struct vm_area_struct *vma);
void fermi_dma_release_all(struct fermi_file_ctx *ctx);
long fermi_dmabuf_ioctl_export(struct fermi_file_ctx *ctx, unsigned long arg);

int  fermi_bridge_irq_set(struct fermi_dev *fdev, int enable, u32 mode);
irqreturn_t fermi_bridge_isr(int irq, void *data);
long fermi_ioctl_wait_irq(struct fermi_file_ctx *ctx, unsigned long arg);
ssize_t fermi_irq_read(struct file *filp, char __user *ubuf, size_t len, loff_t *ppos);
__poll_t fermi_irq_poll(struct file *filp, poll_table *wait);

u32  fermi_dp_hpd_mask(struct fermi_dev *fdev);
void fermi_dp_init_port(struct fermi_dp_port *p, int idx);
int  fermi_dp_aux_xfer(struct fermi_dev *d, u8 ch, u8 type, u32 addr, u8 *buf, u8 len);
int  fermi_dp_probe_port(struct fermi_dev *fdev, struct fermi_dp_port *p);
int  fermi_dp_train_link(struct fermi_dev *fdev, struct fermi_dp_port *p, u32 pclk_khz);
void fermi_dp_setup_sor(struct fermi_dev *fdev, struct fermi_dp_port *p,
			const struct fermi_evo_mode *m);
void fermi_dp_sor_power(struct fermi_dev *fdev, u8 sor_idx, int on);

int  fermi_vram_probe(struct fermi_dev *fdev);
void fermi_vram_fini(struct fermi_dev *fdev);
void fermi_vram_flush(struct fermi_dev *fdev);
void fermi_vram_wr32(struct fermi_dev *fdev, u64 phys, u32 val);
u32  fermi_vram_rd32(struct fermi_dev *fdev, u64 phys);
void fermi_vram_zero(struct fermi_dev *fdev, u64 phys, u32 bytes);
void fermi_vram_copy_in(struct fermi_dev *fdev, u64 phys, const void *src, u32 bytes);
int  fermi_evo_init(struct fermi_dev *fdev);
void fermi_evo_fini(struct fermi_dev *fdev);
int  fermi_evo_modeset(struct fermi_dev *fdev, u8 head, struct fermi_dp_port *p,
		       const struct fermi_evo_mode *m, u32 pitch);
void fermi_evo_disable_head(struct fermi_dev *fdev, u8 head, u8 sor_idx);
void fermi_evo_upload_fb(struct fermi_dev *fdev, u8 head, const void *src,
			 u32 src_pitch, u32 w, u32 h);

int  fermi_kms_init(struct fermi_dev *fdev);
void fermi_kms_resume(struct fermi_dev *fdev);
void fermi_kms_fini(struct fermi_dev *fdev);

#endif
