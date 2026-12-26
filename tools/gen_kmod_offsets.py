#!/usr/bin/env python3
"""Generate kmod/kmod_offsets.inc from live Linux Kbuild headers (0 .c in repo!).

Uses Linux Kbuild's own asm-offsets (probe.s) mechanism in an ephemeral /tmp
directory so Ring-0 FASM2 modules track exact struct sizes, offsets & flags
automatically across Linux 7.x kernel upgrades.
"""
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

DEFS = [
    # Core kernel struct sizes & offsets
    ('SZ_MUTEX', 'sizeof(struct mutex)'),
    ('SZ_CDEV', 'sizeof(struct cdev)'),
    ('SZ_WAIT_QUEUE_HEAD', 'sizeof(wait_queue_head_t)'),
    ('SZ_WAIT_QUEUE_ENTRY', 'sizeof(struct wait_queue_entry)'),
    ('SZ_KREF', 'sizeof(struct kref)'),
    ('SZ_DELAYED_WORK', 'sizeof(struct delayed_work)'),
    ('SZ_HRTIMER', 'sizeof(struct hrtimer)'),
    ('SZ_RATELIMIT_STATE', 'sizeof(struct ratelimit_state)'),
    ('SZ_SG_TABLE', 'sizeof(struct sg_table)'),
    ('SZ_RESOURCE', 'sizeof(struct resource)'),
    ('SZ_PCI_DEVICE_ID', 'sizeof(struct pci_device_id)'),
    ('SZ_PCI_DRIVER', 'sizeof(struct pci_driver)'),
    ('SZ_DEV_PM_OPS', 'sizeof(struct dev_pm_ops)'),
    ('SZ_FILE_OPERATIONS', 'sizeof(struct file_operations)'),
    ('SZ_DMABUF_OPS', 'sizeof(struct dma_buf_ops)'),
    ('SZ_DMABUF_EXP_INFO', 'sizeof(struct dma_buf_export_info)'),
    ('SZ_KERNEL_PARAM', 'sizeof(struct kernel_param)'),
    ('OFF_PCI_DEV_DEV', 'offsetof(struct pci_dev, dev)'),
    ('OFF_PCI_VENDOR', 'offsetof(struct pci_dev, vendor)'),
    ('OFF_PCI_DEVICE', 'offsetof(struct pci_dev, device)'),
    ('OFF_PCI_BUS', 'offsetof(struct pci_dev, bus)'),
    ('OFF_PCI_DEVFN', 'offsetof(struct pci_dev, devfn)'),
    ('OFF_PCI_RES0', 'offsetof(struct pci_dev, resource)'),
    ('OFF_BUS_NUMBER', 'offsetof(struct pci_bus, number)'),
    ('OFF_BUS_SYSDATA', 'offsetof(struct pci_bus, sysdata)'),
    ('OFF_SYSDATA_DOMAIN', 'offsetof(struct pci_sysdata, domain)'),
    ('OFF_DEV_DRVDATA', 'offsetof(struct device, driver_data)'),
    ('OFF_RES_START', 'offsetof(struct resource, start)'),
    ('OFF_RES_END', 'offsetof(struct resource, end)'),
    ('OFF_CDEV_OWNER', 'offsetof(struct cdev, owner)'),
    ('OFF_FILE_PRIV', 'offsetof(struct file, private_data)'),
    ('OFF_FILE_FLAGS', 'offsetof(struct file, f_flags)'),
    ('OFF_VMA_START', 'offsetof(struct vm_area_struct, vm_start)'),
    ('OFF_VMA_END', 'offsetof(struct vm_area_struct, vm_end)'),
    ('OFF_VMA_FLAGS', 'offsetof(struct vm_area_struct, vm_flags)'),
    ('OFF_VMA_PROT', 'offsetof(struct vm_area_struct, vm_page_prot)'),
    ('OFF_VMA_PGOFF', 'offsetof(struct vm_area_struct, vm_pgoff)'),
    ('OFF_POLL_QPROC', 'offsetof(struct poll_table_struct, _qproc)'),
    ('OFF_DMABUF_PRIV', 'offsetof(struct dma_buf, priv)'),
    ('OFF_ATT_DMABUF', 'offsetof(struct dma_buf_attachment, dmabuf)'),
    ('OFF_ATT_DEV', 'offsetof(struct dma_buf_attachment, dev)'),
    ('OFF_EXP_NAME', 'offsetof(struct dma_buf_export_info, exp_name)'),
    ('OFF_EXP_OWNER', 'offsetof(struct dma_buf_export_info, owner)'),
    ('OFF_EXP_OPS', 'offsetof(struct dma_buf_export_info, ops)'),
    ('OFF_EXP_SIZE', 'offsetof(struct dma_buf_export_info, size)'),
    ('OFF_EXP_FLAGS', 'offsetof(struct dma_buf_export_info, flags)'),
    ('OFF_EXP_PRIV', 'offsetof(struct dma_buf_export_info, priv)'),
    ('OFF_DBOPS_MAP', 'offsetof(struct dma_buf_ops, map_dma_buf)'),
    ('OFF_DBOPS_UNMAP', 'offsetof(struct dma_buf_ops, unmap_dma_buf)'),
    ('OFF_DBOPS_MMAP', 'offsetof(struct dma_buf_ops, mmap)'),
    ('OFF_DBOPS_BEGIN', 'offsetof(struct dma_buf_ops, begin_cpu_access)'),
    ('OFF_DBOPS_END', 'offsetof(struct dma_buf_ops, end_cpu_access)'),
    ('OFF_DBOPS_REL', 'offsetof(struct dma_buf_ops, release)'),
    ('OFF_FOPS_OWNER', 'offsetof(struct file_operations, owner)'),
    ('OFF_FOPS_LLSEEK', 'offsetof(struct file_operations, llseek)'),
    ('OFF_FOPS_READ', 'offsetof(struct file_operations, read)'),
    ('OFF_FOPS_POLL', 'offsetof(struct file_operations, poll)'),
    ('OFF_FOPS_IOCTL', 'offsetof(struct file_operations, unlocked_ioctl)'),
    ('OFF_FOPS_COMPAT', 'offsetof(struct file_operations, compat_ioctl)'),
    ('OFF_FOPS_MMAP', 'offsetof(struct file_operations, mmap)'),
    ('OFF_FOPS_OPEN', 'offsetof(struct file_operations, open)'),
    ('OFF_FOPS_REL', 'offsetof(struct file_operations, release)'),
    ('OFF_FOPS_UNMAP', 'offsetof(struct file_operations, get_unmapped_area)'),
    ('OFF_FOPS_FLAGS', 'offsetof(struct file_operations, fop_flags)'),
    ('OFF_PDRV_NAME', 'offsetof(struct pci_driver, name)'),
    ('OFF_PDRV_IDTBL', 'offsetof(struct pci_driver, id_table)'),
    ('OFF_PDRV_PROBE', 'offsetof(struct pci_driver, probe)'),
    ('OFF_PDRV_REM', 'offsetof(struct pci_driver, remove)'),
    ('OFF_PDRV_DRVPM', 'offsetof(struct pci_driver, driver) + offsetof(struct device_driver, pm)'),
    ('OFF_PM_RESUME', 'offsetof(struct dev_pm_ops, resume)'),
    ('OFF_PM_THAW', 'offsetof(struct dev_pm_ops, thaw)'),
    ('OFF_PM_RESTORE', 'offsetof(struct dev_pm_ops, restore)'),
    ('OFF_DW_WORK', 'offsetof(struct delayed_work, work)'),
    ('OFF_DW_WORK_DATA', 'offsetof(struct delayed_work, work) + offsetof(struct work_struct, data)'),
    ('OFF_DW_WORK_ENT', 'offsetof(struct delayed_work, work) + offsetof(struct work_struct, entry)'),
    ('OFF_DW_WORK_FN', 'offsetof(struct delayed_work, work) + offsetof(struct work_struct, func)'),
    ('OFF_DW_TIMER', 'offsetof(struct delayed_work, timer)'),
    # DRM / KMS struct sizes & offsets
    ('SZ_DRM_DEVICE', 'sizeof(struct drm_device)'),
    ('SZ_DRM_CRTC', 'sizeof(struct drm_crtc)'),
    ('SZ_DRM_PLANE', 'sizeof(struct drm_plane)'),
    ('SZ_DRM_CONN', 'sizeof(struct drm_connector)'),
    ('SZ_DRM_ENC', 'sizeof(struct drm_encoder)'),
    ('SZ_DRM_DRIVER', 'sizeof(struct drm_driver)'),
    ('SZ_DRM_PLANE_HF', 'sizeof(struct drm_plane_helper_funcs)'),
    ('SZ_DRM_PLANE_F', 'sizeof(struct drm_plane_funcs)'),
    ('SZ_DRM_CRTC_HF', 'sizeof(struct drm_crtc_helper_funcs)'),
    ('SZ_DRM_CRTC_F', 'sizeof(struct drm_crtc_funcs)'),
    ('SZ_DRM_CONN_HF', 'sizeof(struct drm_connector_helper_funcs)'),
    ('SZ_DRM_CONN_F', 'sizeof(struct drm_connector_funcs)'),
    ('SZ_DRM_MC_F', 'sizeof(struct drm_mode_config_funcs)'),
    ('SZ_DRM_DMG_ITER', 'sizeof(struct drm_atomic_helper_damage_iter)'),
    ('SZ_DRM_RECT', 'sizeof(struct drm_rect)'),
    ('OFF_DRM_MC', 'offsetof(struct drm_device, mode_config)'),
    ('OFF_DRM_EVLOCK', 'offsetof(struct drm_device, event_lock)'),
    ('OFF_MC_MINW', 'offsetof(struct drm_mode_config, min_width)'),
    ('OFF_MC_MINH', 'offsetof(struct drm_mode_config, min_height)'),
    ('OFF_MC_MAXW', 'offsetof(struct drm_mode_config, max_width)'),
    ('OFF_MC_MAXH', 'offsetof(struct drm_mode_config, max_height)'),
    ('OFF_MC_PREFD', 'offsetof(struct drm_mode_config, preferred_depth)'),
    ('OFF_MC_CURW', 'offsetof(struct drm_mode_config, cursor_width)'),
    ('OFF_MC_CURH', 'offsetof(struct drm_mode_config, cursor_height)'),
    ('OFF_MC_FUNCS', 'offsetof(struct drm_mode_config, funcs)'),
    ('OFF_CONN_POLLED', 'offsetof(struct drm_connector, polled)'),
    ('OFF_ENC_PCRTCS', 'offsetof(struct drm_encoder, possible_crtcs)'),
    ('OFF_CRTC_DEV', 'offsetof(struct drm_crtc, dev)'),
    ('OFF_CRTC_IDX', 'offsetof(struct drm_crtc, index)'),
    ('OFF_CRTC_STATE', 'offsetof(struct drm_crtc, state)'),
    ('OFF_PLANE_IDX', 'offsetof(struct drm_plane, index)'),
    ('OFF_PLANE_STATE', 'offsetof(struct drm_plane, state)'),
    ('OFF_CS_ADJMODE', 'offsetof(struct drm_crtc_state, adjusted_mode)'),
    ('OFF_CS_EVENT', 'offsetof(struct drm_crtc_state, event)'),
    ('OFF_PS_CRTC', 'offsetof(struct drm_plane_state, crtc)'),
    ('OFF_PS_FB', 'offsetof(struct drm_plane_state, fb)'),
    ('OFF_SPS_VADDR', 'offsetof(struct drm_shadow_plane_state, data[0].vaddr)'),
    ('OFF_SPS_IOMEM', 'offsetof(struct drm_shadow_plane_state, data[0].is_iomem)'),
    ('OFF_FB_W', 'offsetof(struct drm_framebuffer, width)'),
    ('OFF_FB_H', 'offsetof(struct drm_framebuffer, height)'),
    ('OFF_FB_PITCH0', 'offsetof(struct drm_framebuffer, pitches[0])'),
    ('OFF_FB_OFF0', 'offsetof(struct drm_framebuffer, offsets[0])'),
    ('OFF_ST_CRTCS', 'offsetof(struct drm_atomic_state, crtcs)'),
    ('OFF_ST_PLANES', 'offsetof(struct drm_atomic_state, planes)'),
    ('OFF_ST_CONNS', 'offsetof(struct drm_atomic_state, connectors)'),
    ('OFF_ST_NCONNS', 'offsetof(struct drm_atomic_state, num_connector)'),
    ('SZ_ST_CRTC_E', 'sizeof(struct __drm_crtcs_state)'),
    ('OFF_ST_CRTC_NEW', 'offsetof(struct __drm_crtcs_state, new_state)'),
    ('SZ_ST_PLANE_E', 'sizeof(struct __drm_planes_state)'),
    ('OFF_ST_PLANE_NEW', 'offsetof(struct __drm_planes_state, new_state)'),
    ('SZ_ST_CONN_E', 'sizeof(struct __drm_connnectors_state)'),
    ('OFF_ST_CONN_PTR', 'offsetof(struct __drm_connnectors_state, ptr)'),
    ('OFF_ST_CONN_NEW', 'offsetof(struct __drm_connnectors_state, new_state)'),
    ('OFF_CONNST_CRTC', 'offsetof(struct drm_connector_state, crtc)'),
    ('OFF_DM_CLK', 'offsetof(struct drm_display_mode, crtc_clock)'),
    ('OFF_DM_HDISP', 'offsetof(struct drm_display_mode, crtc_hdisplay)'),
    ('OFF_DM_HSS', 'offsetof(struct drm_display_mode, crtc_hsync_start)'),
    ('OFF_DM_HSE', 'offsetof(struct drm_display_mode, crtc_hsync_end)'),
    ('OFF_DM_HBE', 'offsetof(struct drm_display_mode, crtc_hblank_end)'),
    ('OFF_DM_HTOT', 'offsetof(struct drm_display_mode, crtc_htotal)'),
    ('OFF_DM_VDISP', 'offsetof(struct drm_display_mode, crtc_vdisplay)'),
    ('OFF_DM_VSS', 'offsetof(struct drm_display_mode, crtc_vsync_start)'),
    ('OFF_DM_VSE', 'offsetof(struct drm_display_mode, crtc_vsync_end)'),
    ('OFF_DM_VBE', 'offsetof(struct drm_display_mode, crtc_vblank_end)'),
    ('OFF_DM_VTOT', 'offsetof(struct drm_display_mode, crtc_vtotal)'),
    ('OFF_DM_FLAGS', 'offsetof(struct drm_display_mode, flags)'),
]

# Additional function-table offsets & constants generated in gen_kmod_offsets_ext.py
from gen_kmod_offsets_ext import DEFS_EXT, PROBE_HDR


def generate(kdir: Path, out_inc: Path) -> None:
    kcc = shutil.which('x86_64-linux-gnu-gcc-13') or shutil.which('gcc') or 'gcc'
    all_defs = DEFS + DEFS_EXT
    body = '\n'.join(f'    D({k}, {v});' for k, v in all_defs)
    src = PROBE_HDR + '\nvoid probe_offsets(void) {\n' + body + '\n}\n'
    with tempfile.TemporaryDirectory(prefix='fermi_koff_') as td:
        tdp = Path(td)
        (tdp / 'probe.c').write_text(src, encoding='utf-8')
        (tdp / 'Makefile').write_text('obj-m := probe.o\n', encoding='utf-8')
        r = subprocess.run(['make', '-C', str(kdir), f'M={td}', f'CC={kcc}', 'probe.s'],
                           capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError(f'Kbuild offset probe failed:\n{r.stdout}\n{r.stderr}')
        asm_txt = (tdp / 'probe.s').read_text(encoding='utf-8')
    found = dict(re.findall(r'->([A-Z0-9_]+)\s+\$?(-?\d+)', asm_txt))
    missing = [k for k, _ in all_defs if k not in found]
    if missing:
        raise RuntimeError(f'Missing extracted kernel offsets: {missing}')
    hdr = ['; Auto-generated by tools/gen_kmod_offsets.py — DO NOT EDIT',
           f'; Kernel headers: {kdir}']
    mid = len(all_defs) // 2
    p1 = hdr + [f'{k} = {found[k]}' for k, _ in all_defs[:mid]] + ["include 'kmod_offsets_ext.inc'"]
    p2 = hdr + [f'{k} = {found[k]}' for k, _ in all_defs[mid:]]
    out_inc.write_text('\n'.join(p1) + '\n', encoding='utf-8')
    (out_inc.parent / 'kmod_offsets_ext.inc').write_text('\n'.join(p2) + '\n', encoding='utf-8')
    print(f'[gen_kmod_offsets] Generated {len(all_defs)} Linux ABI constants -> {out_inc} (+ kmod_offsets_ext.inc)')


if __name__ == '__main__':
    kdir = Path(sys.argv[1]) if len(sys.argv) > 1 else Path(f'/lib/modules/{platform.release()}/build')
    out = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(__file__).resolve().parent.parent / 'kmod' / 'kmod_offsets.inc'
    generate(kdir, out)
