"""Extended Linux 7.x DRM/KMS & Kernel Constants for gen_kmod_offsets.py."""

PROBE_HDR = r"""
#include <linux/atomic.h>
#include <linux/capability.h>
#include <linux/cdev.h>
#include <linux/delay.h>
#include <linux/dma-buf.h>
#include <linux/dma-mapping.h>
#include <linux/hrtimer.h>
#include <linux/interrupt.h>
#include <linux/kref.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/mutex.h>
#include <linux/pci.h>
#include <linux/poll.h>
#include <linux/ratelimit.h>
#include <linux/scatterlist.h>
#include <linux/slab.h>
#include <linux/uaccess.h>
#include <linux/vmalloc.h>
#include <linux/wait.h>
#include <linux/workqueue.h>
#include <drm/drm_atomic.h>
#include <drm/drm_atomic_helper.h>
#include <drm/drm_crtc_helper.h>
#include <drm/drm_damage_helper.h>
#include <drm/drm_drv.h>
#include <drm/drm_edid.h>
#include <drm/drm_file.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_gem.h>
#include <drm/drm_gem_atomic_helper.h>
#include <drm/drm_gem_framebuffer_helper.h>
#include <drm/drm_gem_shmem_helper.h>
#include <drm/drm_ioctl.h>
#include <drm/drm_mode_config.h>
#include <drm/drm_modeset_helper_vtables.h>
#include <drm/drm_probe_helper.h>
#include <drm/drm_simple_kms_helper.h>
#include <drm/drm_vblank.h>

#define D(sym, val) asm volatile("\n.ascii \"->" #sym " %0\"\n" : : "i" ((long long)(val)))
"""

DEFS_EXT = [
    # DRM vtable offsets
    ('OFF_PHF_BEGIN_FB', 'offsetof(struct drm_plane_helper_funcs, begin_fb_access)'),
    ('OFF_PHF_END_FB', 'offsetof(struct drm_plane_helper_funcs, end_fb_access)'),
    ('OFF_PHF_CHECK', 'offsetof(struct drm_plane_helper_funcs, atomic_check)'),
    ('OFF_PHF_UPDATE', 'offsetof(struct drm_plane_helper_funcs, atomic_update)'),
    ('OFF_PF_UPD', 'offsetof(struct drm_plane_funcs, update_plane)'),
    ('OFF_PF_DIS', 'offsetof(struct drm_plane_funcs, disable_plane)'),
    ('OFF_PF_DESTROY', 'offsetof(struct drm_plane_funcs, destroy)'),
    ('OFF_PF_RESET', 'offsetof(struct drm_plane_funcs, reset)'),
    ('OFF_PF_DUP', 'offsetof(struct drm_plane_funcs, atomic_duplicate_state)'),
    ('OFF_PF_DSTATE', 'offsetof(struct drm_plane_funcs, atomic_destroy_state)'),
    ('OFF_CHF_EN', 'offsetof(struct drm_crtc_helper_funcs, atomic_enable)'),
    ('OFF_CHF_DIS', 'offsetof(struct drm_crtc_helper_funcs, atomic_disable)'),
    ('OFF_CHF_FLUSH', 'offsetof(struct drm_crtc_helper_funcs, atomic_flush)'),
    ('OFF_CF_SETCFG', 'offsetof(struct drm_crtc_funcs, set_config)'),
    ('OFF_CF_FLIP', 'offsetof(struct drm_crtc_funcs, page_flip)'),
    ('OFF_CF_RESET', 'offsetof(struct drm_crtc_funcs, reset)'),
    ('OFF_CF_DESTROY', 'offsetof(struct drm_crtc_funcs, destroy)'),
    ('OFF_CF_DUP', 'offsetof(struct drm_crtc_funcs, atomic_duplicate_state)'),
    ('OFF_CF_DSTATE', 'offsetof(struct drm_crtc_funcs, atomic_destroy_state)'),
    ('OFF_CF_ENVBL', 'offsetof(struct drm_crtc_funcs, enable_vblank)'),
    ('OFF_CF_DISVBL', 'offsetof(struct drm_crtc_funcs, disable_vblank)'),
    ('OFF_CONNHF_MODES', 'offsetof(struct drm_connector_helper_funcs, get_modes)'),
    ('OFF_CONNF_DETECT', 'offsetof(struct drm_connector_funcs, detect)'),
    ('OFF_CONNF_FILL', 'offsetof(struct drm_connector_funcs, fill_modes)'),
    ('OFF_CONNF_DESTROY', 'offsetof(struct drm_connector_funcs, destroy)'),
    ('OFF_CONNF_RESET', 'offsetof(struct drm_connector_funcs, reset)'),
    ('OFF_CONNF_DUP', 'offsetof(struct drm_connector_funcs, atomic_duplicate_state)'),
    ('OFF_CONNF_DSTATE', 'offsetof(struct drm_connector_funcs, atomic_destroy_state)'),
    ('OFF_MCF_FBCREATE', 'offsetof(struct drm_mode_config_funcs, fb_create)'),
    ('OFF_MCF_CHECK', 'offsetof(struct drm_mode_config_funcs, atomic_check)'),
    ('OFF_MCF_COMMIT', 'offsetof(struct drm_mode_config_funcs, atomic_commit)'),
    ('OFF_DDRV_FEATS', 'offsetof(struct drm_driver, driver_features)'),
    ('OFF_DDRV_FOPS', 'offsetof(struct drm_driver, fops)'),
    ('OFF_DDRV_NAME', 'offsetof(struct drm_driver, name)'),
    ('OFF_DDRV_DESC', 'offsetof(struct drm_driver, desc)'),
    ('OFF_DDRV_MAJ', 'offsetof(struct drm_driver, major)'),
    ('OFF_DDRV_MIN', 'offsetof(struct drm_driver, minor)'),
    ('OFF_DDRV_PATCH', 'offsetof(struct drm_driver, patchlevel)'),
    ('OFF_DDRV_DUMB', 'offsetof(struct drm_driver, dumb_create)'),
    ('OFF_DDRV_PRIME_IMP', 'offsetof(struct drm_driver, gem_prime_import)'),
    ('OFF_DDRV_PRIME_SG', 'offsetof(struct drm_driver, gem_prime_import_sg_table)'),
    ('OFF_DDRV_OPEN', 'offsetof(struct drm_driver, open)'),
    ('OFF_DDRV_POSTCLOSE', 'offsetof(struct drm_driver, postclose)'),
    ('OFF_DDRV_IOCTLS', 'offsetof(struct drm_driver, ioctls)'),
    ('OFF_DDRV_NIOCTLS', 'offsetof(struct drm_driver, num_ioctls)'),
    ('OFF_DFILE_PRIV', 'offsetof(struct drm_file, driver_priv)'),
    ('OFF_DFILE_MINOR', 'offsetof(struct drm_file, minor)'),
    ('OFF_DMINOR_TYPE', 'offsetof(struct drm_minor, type)'),
    ('OFF_DRM_MASTER', 'offsetof(struct drm_device, master)'),
    ('K_DRM_MINOR_PRI', 'DRM_MINOR_PRIMARY'),
    ('K_CAP_SYS_ADMIN', 'CAP_SYS_ADMIN'),
    ('SZ_DRM_IOCTL_DESC', 'sizeof(struct drm_ioctl_desc)'),
    ('OFF_DIOC_CMD', 'offsetof(struct drm_ioctl_desc, cmd)'),
    ('OFF_DIOC_FLAGS', 'offsetof(struct drm_ioctl_desc, flags)'),
    ('OFF_DIOC_FUNC', 'offsetof(struct drm_ioctl_desc, func)'),
    ('OFF_DIOC_NAME', 'offsetof(struct drm_ioctl_desc, name)'),
    ('K_DRM_RENDER_ALLOW', 'DRM_RENDER_ALLOW'),
    ('K_DRM_COMMAND_BASE', 'DRM_COMMAND_BASE'),
    ('K_FOLL_WRITE', 'FOLL_WRITE'),
    ('K_DMA_TO_DEV', 'DMA_TO_DEVICE'),
    ('K_DMA_FROM_DEV', 'DMA_FROM_DEVICE'),
    ('OFF_KP_NAME', 'offsetof(struct kernel_param, name)'),
    ('OFF_KP_MOD', 'offsetof(struct kernel_param, mod)'),
    ('OFF_KP_OPS', 'offsetof(struct kernel_param, ops)'),
    ('OFF_KP_PERM', 'offsetof(struct kernel_param, perm)'),
    ('OFF_KP_LEVEL', 'offsetof(struct kernel_param, level)'),
    ('OFF_KP_FLAGS', 'offsetof(struct kernel_param, flags)'),
    ('OFF_KP_ARG', 'offsetof(struct kernel_param, arg)'),
    ('OFF_RECT_X1', 'offsetof(struct drm_rect, x1)'),
    ('OFF_RECT_Y1', 'offsetof(struct drm_rect, y1)'),
    ('OFF_RECT_X2', 'offsetof(struct drm_rect, x2)'),
    ('OFF_RECT_Y2', 'offsetof(struct drm_rect, y2)'),
    ('OFF_ST_PLANE_OLD', 'offsetof(struct __drm_planes_state, old_state)'),
    ('OFF_SGT_SGL', 'offsetof(struct sg_table, sgl)'),
    ('OFF_SGT_ORIGNENTS', 'offsetof(struct sg_table, orig_nents)'),
    ('OFF_PLANE_HPRIV', 'offsetof(struct drm_plane, helper_private)'),
    ('OFF_CRTC_HPRIV', 'offsetof(struct drm_crtc, helper_private)'),
    ('OFF_CONN_HPRIV', 'offsetof(struct drm_connector, helper_private)'),
    ('OFF_PID_VEN', 'offsetof(struct pci_device_id, vendor)'),
    ('OFF_PID_DEV', 'offsetof(struct pci_device_id, device)'),
    ('OFF_PID_SVEN', 'offsetof(struct pci_device_id, subvendor)'),
    ('OFF_PID_SDEV', 'offsetof(struct pci_device_id, subdevice)'),
    ('K_WORK_DATA_INIT_VAL', '(unsigned long)WORK_DATA_INIT()'),
    ('K_DMA_ERR_VAL', '(unsigned long)DMA_MAPPING_ERROR'),
    # Kernel constants
    ('K_GFP_KERNEL', 'GFP_KERNEL'),
    ('K_GFP_ZERO', '__GFP_ZERO'),
    ('K_NUMA_NO_NODE', 'NUMA_NO_NODE'),
    ('K_DMA_BIDIR', 'DMA_BIDIRECTIONAL'),
    ('K_O_CLOEXEC', 'O_CLOEXEC'),
    ('K_O_RDWR', 'O_RDWR'),
    ('K_O_NONBLOCK', 'O_NONBLOCK'),
    ('K_VM_DONTCOPY', 'VM_DONTCOPY'),
    ('K_VM_DONTEXPAND', 'VM_DONTEXPAND'),
    ('K_VM_DONTDUMP', 'VM_DONTDUMP'),
    ('K_TASK_INT', 'TASK_INTERRUPTIBLE'),
    ('K_TASK_UNINT', 'TASK_UNINTERRUPTIBLE'),
    ('K_EPOLLIN', 'EPOLLIN'),
    ('K_EPOLLRDNORM', 'EPOLLRDNORM'),
    ('K_PCI_IRQ_MSI', 'PCI_IRQ_MSI'),
    ('K_PCI_EXP_LNKSTA', 'PCI_EXP_LNKSTA'),
    ('K_PCI_EXP_CLS', 'PCI_EXP_LNKSTA_CLS'),
    ('K_PCI_ANY_ID', 'PCI_ANY_ID'),
    ('K_DRM_FMT_XRGB8888', 'DRM_FORMAT_XRGB8888'),
    ('K_DRM_FMT_ARGB8888', 'DRM_FORMAT_ARGB8888'),
    ('K_DRM_FEATS', 'DRIVER_GEM | DRIVER_MODESET | DRIVER_ATOMIC | DRIVER_RENDER'),
    ('K_DRM_PLANE_PRI', 'DRM_PLANE_TYPE_PRIMARY'),
    ('K_DRM_NO_SCALE', 'DRM_PLANE_NO_SCALING'),
    ('K_DRM_CONN_DP', 'DRM_MODE_CONNECTOR_DisplayPort'),
    ('K_DRM_ENC_TMDS', 'DRM_MODE_ENCODER_TMDS'),
    ('K_DRM_POLL_HPD', 'DRM_CONNECTOR_POLL_HPD'),
    ('K_DRM_FLAG_NHSYNC', 'DRM_MODE_FLAG_NHSYNC'),
    ('K_DRM_FLAG_NVSYNC', 'DRM_MODE_FLAG_NVSYNC'),
    ('K_DRM_CONN_ON', 'connector_status_connected'),
    ('K_DRM_CONN_OFF', 'connector_status_disconnected'),
    ('K_CLOCK_MONO', 'CLOCK_MONOTONIC'),
    ('K_HRTIMER_REL', 'HRTIMER_MODE_REL'),
    ('K_HRTIMER_RESTART', 'HRTIMER_RESTART'),
    ('K_HRTIMER_NORESTART', 'HRTIMER_NORESTART'),
    ('K_WORK_CPU_UNBOUND', 'WORK_CPU_UNBOUND'),
    ('K_WORK_DATA_INIT', 'WORK_STRUCT_STATIC'),
    ('K_FOP_UNSIGNED_OFF', 'FOP_UNSIGNED_OFFSET'),
    ('K_CACHEMODE_UCM', '_PAGE_CACHE_MODE_UC_MINUS'),
    ('K_TIMER_DEF_FLAGS', 'TIMER_DEFERRABLE'),
    ('K_RATELIMIT_INTVL', 'DEFAULT_RATELIMIT_INTERVAL'),
    ('K_RATELIMIT_BURST', 'DEFAULT_RATELIMIT_BURST'),
    ('OFF_RL_LOCK', 'offsetof(struct ratelimit_state, lock)'),
    ('OFF_RL_INTVL', 'offsetof(struct ratelimit_state, interval)'),
    ('OFF_RL_BURST', 'offsetof(struct ratelimit_state, burst)'),
    ('OFF_PM_RSUSP', 'offsetof(struct dev_pm_ops, runtime_suspend)'),
    ('OFF_PM_RRES', 'offsetof(struct dev_pm_ops, runtime_resume)'),
]
