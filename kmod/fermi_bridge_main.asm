; =============================================================================
; fermi_bridge_main.asm - Pure FASM2 Ring-0 PCI Driver, Init/Exit & .modinfo
; 100% Pure FASM2 Linux 7.x Kernel Module (0 .c files, ZERO BAR3, 0 blobs)
; =============================================================================
format ELF64
include 'kmod_offsets.inc'
include 'kmod_abi.inc'
include 'fermi_bridge_defs.inc'

extrn __this_module
extrn fermi_fops
extrn fermi_bridge_irq_set
extrn fermi_bridge_isr
extrn fermi_kms_init
extrn fermi_kms_resume
extrn fermi_kms_fini
extrn fermi_r0_res_init
extrn fermi_r0_res_fini
extrn fermi_pm_runtime_suspend
extrn fermi_pm_runtime_resume
extrn fermi_rpm_probe_init
extrn fermi_rpm_remove_fini
extrn pfifo_heal_pte_ch0_cold
extrn mutex_lock
extrn mutex_unlock
extrn __kmalloc_noprof
extrn kfree
extrn mutex_init_generic
extrn __init_waitqueue_head
extrn pci_enable_device
extrn pci_disable_device
extrn pci_set_master
extrn dma_set_mask
extrn dma_set_coherent_mask
extrn pci_iomap_range
extrn pci_iounmap
extrn pci_alloc_irq_vectors
extrn pci_irq_vector
extrn pci_free_irq_vectors
extrn request_threaded_irq
extrn free_irq
extrn alloc_chrdev_region
extrn unregister_chrdev_region
extrn cdev_init
extrn cdev_add
extrn cdev_del
extrn class_create
extrn class_destroy
extrn device_create
extrn device_destroy
extrn _dev_info
extrn _dev_warn
extrn __pci_register_driver
extrn pci_unregister_driver

section '.bss' writeable align 8
kobj g_fdev
    rq 1
kendobj g_fdev
klobj irq_wq_key
    rb 8
kendobj irq_wq_key

section '.rodata' align 8
klobj str_drv_name
    db 'fermi_bridge', 0
kendobj str_drv_name
klobj str_dev_node
    db 'fermi0', 0
kendobj str_dev_node
klobj str_wq_name
    db '&fdev->irq_wq', 0
kendobj str_wq_name
klobj str_kms_skip
    db 'fermi_bridge: DRM/KMS init skipped (pure /dev/fermi0 mode)', 10, 0
kendobj str_kms_skip
klobj str_ready
    db 'fermi_bridge v6.2 ready (/dev/fermi0 + /dev/dri/renderD*, 100%% FASM2, KMS=%d, EVO=%d, MSI=%d irq=%d, HW-VBL, DB-EVO, RPM, SELF-HEAL, 40b DMA)', 10, 0
kendobj str_ready

align 8
klobj fermi_pm_ops
    sfield fermi_pm_ops, OFF_PM_RESUME,  dq fermi_pm_resume
    sfield fermi_pm_ops, OFF_PM_THAW,    dq fermi_pm_resume
    sfield fermi_pm_ops, OFF_PM_RESTORE, dq fermi_pm_resume
    sfield fermi_pm_ops, OFF_PM_RSUSP,   dq fermi_pm_runtime_suspend
    sfield fermi_pm_ops, OFF_PM_RRES,    dq fermi_pm_runtime_resume
    send   fermi_pm_ops, SZ_DEV_PM_OPS
kendobj fermi_pm_ops

align 8
kobj __mod_device_table__pci__fermi_ids
    sfield __mod_device_table__pci__fermi_ids, OFF_PID_VEN,  dd FERMI_PCI_VID
    sfield __mod_device_table__pci__fermi_ids, OFF_PID_DEV,  dd FERMI_PCI_DID
    sfield __mod_device_table__pci__fermi_ids, OFF_PID_SVEN, dd K_PCI_ANY_ID
    sfield __mod_device_table__pci__fermi_ids, OFF_PID_SDEV, dd K_PCI_ANY_ID
    send   __mod_device_table__pci__fermi_ids, SZ_PCI_DEVICE_ID
    db SZ_PCI_DEVICE_ID dup 0   ; null terminator
kendobj __mod_device_table__pci__fermi_ids

section '.data' writeable align 8
klobj fermi_pci_drv
    sfield fermi_pci_drv, OFF_PDRV_NAME,  dq str_drv_name
    sfield fermi_pci_drv, OFF_PDRV_IDTBL, dq __mod_device_table__pci__fermi_ids
    sfield fermi_pci_drv, OFF_PDRV_PROBE, dq fermi_probe
    sfield fermi_pci_drv, OFF_PDRV_REM,   dq fermi_remove
    sfield fermi_pci_drv, OFF_PDRV_DRVPM, dq fermi_pm_ops
    send   fermi_pci_drv, SZ_PCI_DRIVER
kendobj fermi_pci_drv

section '.modinfo' align 1
    db 'license=Dual MIT/GPL', 0
    db 'author=Fermi-Servigon', 0
    db 'description=Minimal Ring-0 PCI/DMA-BUF/MSI Micro-Bridge for GF108M (100% Pure FASM2)', 0
    db 'import_ns=DMA_BUF', 0
    db 'alias=pci:v000010DEd00000DEFsv*sd*bc*sc*i*', 0

section '.text' executable align 16


include 'fermi_bridge_main_p2.inc'
include 'fermi_bridge_main_p3.inc'
