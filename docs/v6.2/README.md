# `fermi_driver v6.2` Documentation Index

- [01_v62_ring0_self_heal_and_bar0_lockdown.md](01_v62_ring0_self_heal_and_bar0_lockdown.md) — Fail-closed Ring-0/Ring-3 BAR0 collision guard (`exit 78`), self-healing fence-PTE (`0x7FBFF000`) & Ch0 (`0x003000`) recovery with `dmesg` diagnostics, OS-level `0600 root:root` PCI BAR lockdown, and Gate `V62` verification.
- [02_v621_waitqueue_uaf_postmortem_and_kdump.md](02_v621_waitqueue_uaf_postmortem_and_kdump.md) — `v6.2.1` postmortem & fix for the `fermi_fence_wait_seq` waitqueue stack-UAF hard-IRQ panic, D2H `unpin_user_pages_dirty_lock` hardening, and host `kdump-tools` + `drm.panic_screen=kmsg` crash capture.
- Prior release notes & live benchmark ledger:
  - [../v6.1/01_v61_architecture_and_highlights.md](../v6.1/01_v61_architecture_and_highlights.md)
  - [../v6.0/04_release_history_and_benchmarks.md](../v6.0/04_release_history_and_benchmarks.md)
