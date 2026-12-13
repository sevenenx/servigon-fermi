# Hårdvaruåtkomst för NVIDIA GF108M (NVS 5400M, `01:00.0`)

Den här laptopen (**ThinkPad T530**, **Intel Core i7-3610QM**) har **två GPU:er**:
- `00:02.0` Intel HD Graphics 4000 (`[8086:0166]`, `i915`) — **driver laptopens skärm och skrivbord helt ostört**.
- `01:00.0` NVIDIA GF108M / NVS 5400M (`[10de:0def]`, Fermi `sm_21`, `1024 MiB DDR3`) — vårt mål för headless compute & DMA i Ring 3.

> **Hårdvarufynd (i7-3610QM):** Processorn har Intel VT-x (`vmx`), men **saknar Intel VT-d (`DMAR`)**.
> Därför använder vår fristående `nouveau`-fria Ring-3-drivrutin **Linux inbyggda `uio_pci_generic`** + **100 % VRAM-residenta sidtabeller/köer via `PRAMIN` (`BAR0 + 0x700000`)**.
> Eftersom alla GPU-PTE:er enbart pekar på kortets eget VRAM (`TARGET = VRAM = 0`) rör GPU:n **aldrig värdens CPU-RAM** — helt säkert även utan IOMMU/VT-d!

## Steg 0 — Engångsinstallation av säker hårdvaru-helper

```bash
sudo ./fermi_drv/tools/install_hw_helper.sh
```

Installerar skrivskyddade kopior (`root:root 0755`) i `/usr/local/libexec/fermi-hw` + `/usr/local/libexec/fermi-probe`, udev-regeln `/etc/udev/rules.d/99-fermi-gf108.rules` och `visudo`-validerad `/etc/sudoers.d/fermi-hw` utan wildcards.

Därefter fungerar allt utan lösenord:
```bash
make -C fermi_drv silicon     # Kör 0x9039 M2MF + hello_sm21 + FP64 DAXPY LIVE på GF108M!
make -C fermi_drv hw-probe    # Läs BAR0 (STRICT_RO, 0 MMIO-skrivningar)
make -C fermi_drv hw-status   # PCI-status, strömläge, cmdline
make -C fermi_drv hw-dmesg    # Kärnloggar för GPU/UIO/VFIO/nouveau
```

## Steg 3 (valfritt när du vill köra helt utan `nouveau`)

För att permanent slippa `nouveau`:s DisplayPort-krasch (`nv50_disp_super_2_2_dp`) och lämna `01:00.0` fri till vår helt fristående Ring-3 `uio_pci_generic` + `PRAMIN`-drivrutin:

1. Lägg till `modprobe.blacklist=nouveau` i `GRUB_CMDLINE_LINUX_DEFAULT` i `/etc/default/grub`, kör `sudo update-grub` och starta om.
2. Efter omstart binder vi endast `01:00.0` med:
   ```bash
   make -C fermi_drv hw-uio-bind
   ```
   (Intel `00:02.0` `i915` berörs aldrig!)

Avinstallation av helpern när som helst: `sudo ./fermi_drv/tools/install_hw_helper.sh --uninstall`.
