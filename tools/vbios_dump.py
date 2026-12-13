#!/usr/bin/env python3
"""Safe GF108M (10de:0def) VBIOS extractor via ThinkPad ACPI DSDT MNVS->ATRB->ATRP.
NEVER scans Reserved/TSEG/SMRAM or PCI ROM. Verifies ACPI NVS bounds in /proc/iomem
and logs every step with os.fsync() to /var/log/fermi-hw.log before executing."""
import datetime, glob, hashlib, os, pwd, shutil, struct, sys

LOG_PATH = "/var/log/fermi-hw.log"
OUT_DIR = "/var/lib/fermi-drv"
ACPI_DIR = "/var/lib/fermi-drv/acpi"
IOMEM_OUT = "/var/lib/fermi-drv/iomem.txt"
VBIOS_OUT = "/var/lib/fermi-drv/gf108m_vbios.rom"
WANT_VID, WANT_DID, BIT_SIG = 0x10DE, 0x0DEF, b"\xff\xb8BIT\x00"


def log_sync(msg):
    ts = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
    line = f"[{ts}] [vbios-dump] {msg}\n"
    fd = os.open(LOG_PATH, os.O_WRONLY | os.O_CREAT | os.O_APPEND, 0o644)
    try:
        os.write(fd, line.encode("utf-8"))
        os.fsync(fd)
    finally:
        os.close(fd)
    print(line, end="", flush=True)


def set_sr_readable(path, mode=0o640):
    os.chown(path, 0, pwd.getpwnam("sr").pw_gid)
    os.chmod(path, mode)


def read_pkglen(data, p):
    b0 = data[p]
    cnt = b0 >> 6
    if cnt == 0:
        return b0 & 0x3F, p + 1
    val = b0 & 0x0F
    for i in range(cnt):
        val |= data[p + 1 + i] << (4 + 8 * i)
    return val, p + 1 + cnt


def find_atrb_phys(dsdt):
    """Locate OperationRegion(MNVS, SystemMemory, base, len) + Field ATRB offset."""
    op = dsdt.find(b"\x5b\x80MNVS\x00\x0c")
    if op < 0:
        return None
    mnvs_base = struct.unpack_from("<I", dsdt, op + 8)[0]
    fop = dsdt.find(b"\x5b\x81", op, op + 64)
    if fop < 0:
        return None
    plen, p = read_pkglen(dsdt, fop + 2)
    end = fop + 2 + plen
    if dsdt[p:p + 4] != b"MNVS":
        return None
    p += 5
    bit_off = 0
    while p < end:
        if dsdt[p] == 0x00:
            bits, p = read_pkglen(dsdt, p + 1)
            bit_off += bits
        elif dsdt[p] == 0x01:
            p += 3
        else:
            name = dsdt[p:p + 4]
            bits, p = read_pkglen(dsdt, p + 4)
            if name == b"ATRB" and bits == 32 and (bit_off % 8) == 0:
                return mnvs_base + (bit_off // 8)
            bit_off += bits
    return None


def iomem_label_for(iomem_text, addr, size):
    """Return /proc/iomem label strictly containing [addr, addr+size), or None."""
    end = addr + size
    found = None
    for line in iomem_text.splitlines():
        if ":" not in line:
            continue
        span, label = line.split(":", 1)
        lo_s, hi_s = span.strip().split("-", 1)
        lo, hi = int(lo_s, 16), int(hi_s, 16) + 1
        if lo <= addr and end <= hi:
            found = (lo, hi, label.strip())
    return found


def is_safe_acpi_ram(info, allow_efi_reserved=False):
    if not info:
        return False
    lo, hi, label = info
    lbl = label.lower()
    if ("acpi non-volatile" in lbl) or ("acpi tables" in lbl):
        return True
    if allow_efi_reserved and lbl == "reserved" and lo >= 0x100000 and hi <= 0xBBA00000:
        return True
    return False


def validate_vbios(data):
    if len(data) < 0x1000 or data[0:2] != b"\x55\xaa":
        return None
    pcir = struct.unpack_from("<H", data, 0x18)[0]
    if pcir + 24 > len(data) or data[pcir:pcir + 4] != b"PCIR":
        return None
    vid, did = struct.unpack_from("<HH", data, pcir + 4)
    if vid != WANT_VID or did != WANT_DID:
        return None
    bit_off = data.find(BIT_SIG, 0, min(len(data), 0x4000))
    if bit_off < 0:
        return None
    ilen = struct.unpack_from("<H", data, pcir + 16)[0] * 512
    total = ilen if 0x4000 <= ilen <= len(data) else len(data)
    csum = sum(data[:total]) & 0xFF
    return data[:total], bit_off, csum


def main():
    if os.geteuid() != 0:
        sys.exit("vbios-dump: must run via root-owned fermi-hw")
    log_sync("START safe ACPI MNVS->ATRB->ATRP VBIOS dump")
    os.makedirs(ACPI_DIR, mode=0o755, exist_ok=True)
    os.chown(OUT_DIR, 0, 0)
    os.chown(ACPI_DIR, 0, 0)
    set_sr_readable(LOG_PATH, 0o644)

    shutil.copyfile("/proc/iomem", IOMEM_OUT)
    set_sr_readable(IOMEM_OUT, 0o640)
    iomem_txt = open(IOMEM_OUT, "r", encoding="utf-8").read()
    shutil.copyfile("/sys/firmware/acpi/tables/DSDT", os.path.join(ACPI_DIR, "DSDT"))
    set_sr_readable(os.path.join(ACPI_DIR, "DSDT"), 0o640)
    dsdt = open(os.path.join(ACPI_DIR, "DSDT"), "rb").read()

    atrb_field = find_atrb_phys(dsdt)
    if atrb_field is None:
        log_sync("ABORT: MNVS.ATRB not found in DSDT")
        sys.exit(2)
    finfo = iomem_label_for(iomem_txt, atrb_field, 4)
    log_sync(f"STEP 1: MNVS.ATRB field @ 0x{atrb_field:08x} iomem={finfo}")
    if not is_safe_acpi_ram(finfo):
        log_sync("REFUSE: MNVS.ATRB is NOT inside ACPI NVS/Tables; aborting safely")
        sys.exit(3)

    fd = os.open("/dev/mem", os.O_RDONLY)
    try:
        log_sync(f"STEP 2: reading 4B ATRB pointer at 0x{atrb_field:08x}")
        atrb_ptr = struct.unpack("<I", os.pread(fd, 4, atrb_field))[0]
        pinfo = iomem_label_for(iomem_txt, atrb_ptr, 0x10000)
        log_sync(f"STEP 3: ATRB pointer = 0x{atrb_ptr:08x} (64 KiB) iomem={pinfo}")
        if atrb_ptr == 0 or not is_safe_acpi_ram(pinfo, allow_efi_reserved=True):
            log_sync("REFUSE: ATRB target outside safe ACPI/EFI DRAM (<0xBBA00000); aborting")
            sys.exit(4)
        log_sync(f"STEP 4: reading 65536B VBIOS from verified ACPI NVS 0x{atrb_ptr:08x}")
        raw = os.pread(fd, 0x10000, atrb_ptr)
    finally:
        os.close(fd)

    res = validate_vbios(raw)
    if not res:
        log_sync(f"ABORT: ATRP@0x{atrb_ptr:08x} magic={raw[:16].hex()} failed GF108M check")
        sys.exit(5)
    rom, bit_off, csum = res
    tmp = VBIOS_OUT + ".tmp"
    with open(tmp, "wb") as f:
        f.write(rom)
        f.flush()
        os.fsync(f.fileno())
    set_sr_readable(tmp, 0o640)
    os.replace(tmp, VBIOS_OUT)
    os.sync()
    sha = hashlib.sha256(rom).hexdigest()[:16]
    log_sync(f"DONE OK: out={VBIOS_OUT} bytes={len(rom)} bit_off=0x{bit_off:x} "
             f"csum=0x{csum:02x} sha256={sha}...")


if __name__ == "__main__":
    main()
