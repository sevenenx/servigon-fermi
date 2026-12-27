PYTHON ?= PYTHONDONTWRITEBYTECODE=1 python3 -B
LOC05 ?= $(shell command -v loc0.5 2>/dev/null || true)
LOC4 ?= $(shell command -v loc4 2>/dev/null || true)
HW_HELPER ?= /usr/local/libexec/fermi-hw

.PHONY: all line-check build build-c build-kmod reload-daemon test test-gates test-v2 test-v21 test-v30 test-v40 test-chaos silicon devinit-live bare-fence-live bare-compute-live bare-gemm-live bare-gemm-boost daemon-live bench-v05 bench-v06 hw-probe hw-status hw-dmesg hw-dump-vbios hw-pci-reset hw-uio-bind hw-uio-unbind hw-vfio-bind hw-vfio-unbind hw-bridge-load hw-bridge-unload

-include Makefile.local

all: build

line-check:
	@if [ -n "$(LOC05)" ] && [ -x "$(LOC05)" ]; then \
		$(LOC05) --check --limit 200 --summary -e asm,inc,c,h,py,sh .; \
	elif [ -n "$(LOC4)" ] && [ -x "$(LOC4)" ]; then \
		$(LOC4) --project-check . && $(LOC4) --check -e asm,inc,c,h,py,sh .; \
	else \
		$(PYTHON) -c "import sys; sys.path.insert(0,'tools'); from fermi_build_util import run_loc4; print(run_loc4())"; \
	fi

build:
	$(PYTHON) tools/build_fermi.py
	$(PYTHON) tools/build_c_stack.py

build-c:
	$(PYTHON) tools/build_c_stack.py

build-kmod:
	$(MAKE) -C kmod all

reload-daemon: build
	@if systemctl --user is-active --quiet fermi-daemon.service 2>/dev/null; then \
		echo "[reload-daemon] Restarting active user fermi-daemon.service..."; \
		systemctl --user restart fermi-daemon.service; \
		sleep 0.25; ./dist/fermi-smi; \
	else \
		echo "[reload-daemon] fermi-daemon.service is not active (skipped)."; \
	fi

test-chaos: build
	$(PYTHON) tests/test_v51_chaos_events.py

test:
	$(PYTHON) tests/test_fermi.py
	$(PYTHON) tests/test_devinit.py
	$(PYTHON) tests/test_daemon.py
	$(PYTHON) tests/test_v06.py

test-gates: build
	$(PYTHON) tests/test_g1_3d.py
	$(PYTHON) tests/test_g2_vram_pm.py
	$(PYTHON) tests/test_g3_compute_ai.py
	$(PYTHON) tests/test_g4_c_abi.py
	$(PYTHON) tests/test_g5_vk_gles.py
	$(PYTHON) tests/test_g6_viewer.py

test-v2: build
	$(PYTHON) tests/test_m1_multiclient.py
	$(PYTHON) tests/test_m2_shader_compiler.py
	$(PYTHON) tests/test_m3_vk_wsi.py
	$(PYTHON) tests/test_m4_gles2_dropin.py
	$(PYTHON) tests/test_m5_glxgears.py
	$(PYTHON) tests/test_m6_dropin_ux.py

test-v21: build
	$(PYTHON) tests/test_d1_display_probe.py
	$(PYTHON) tests/test_d2_evo_scanout.py
	$(PYTHON) tests/test_d3_prime_async.py
	$(PYTHON) tests/test_d4_shader_cfg.py
	$(PYTHON) tests/test_d5_hw_features.py
	$(PYTHON) tests/test_d6_gl33_engine.py
	$(PYTHON) tests/test_d7_vk_game_stack.py

test-v30: build build-kmod
	$(PYTHON) tests/test_r1_kmod_build.py
	$(PYTHON) tests/test_r2_pcie_dma_live.py
	$(PYTHON) tests/test_r3_msi_irq.py
	$(PYTHON) tests/test_r4_turbo_prime.py
	$(PYTHON) tests/test_r5_gtt_1gib_compute.py
	$(PYTHON) tests/test_r6_game_turbo_bench.py

test-v40: build build-kmod
	$(PYTHON) tests/test_k1_drm_kms_live.py
	$(PYTHON) tests/test_k2_gbm_egl_dmabuf.py
	$(PYTHON) tests/test_k3_shader_v5_conformance.py
	$(PYTHON) tests/test_k4_gl45_webgl2_hdr.py
	$(PYTHON) tests/test_k5_vk_dxvk_conformance.py
	$(PYTHON) tests/test_k6_vaapi_vdpau_video.py
	$(PYTHON) tests/test_k7_realworld_apps.py

silicon: build
	./dist/fermi-run-sm21

devinit-live: build
	./dist/fermi-devinit /sys/bus/pci/devices/0000:01:00.0/resource0 /var/lib/fermi-drv/gf108m_vbios.rom

bare-fence-live: build
	./dist/fermi-bare-fence /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1 --live

bare-compute-live: build
	./dist/fermi-bare-compute /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1 --live

bare-gemm-live: build
	./dist/fermi-bare-gemm /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1_wc --live

bare-gemm-boost: build
	./dist/fermi-bare-gemm /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1_wc --live --boost

daemon-live: build
	./dist/fermi-daemon /sys/bus/pci/devices/0000:01:00.0/resource0 /sys/bus/pci/devices/0000:01:00.0/resource1_wc /tmp/fermi_drv.sock --live & \
	DPID=$$!; sleep 0.25; \
	./dist/fermi-client /tmp/fermi_drv.sock --boost --shutdown; RC=$$?; \
	wait $$DPID; exit $$RC

bench-v05: build
	$(PYTHON) tools/bench_v05_live.py

bench-v06: build
	$(PYTHON) tools/bench_v06_live.py

hw-probe hw-status hw-dmesg hw-dump-vbios hw-pci-reset hw-uio-bind hw-uio-unbind hw-vfio-bind hw-vfio-unbind hw-bridge-load hw-bridge-unload:
	@cmd="$(patsubst hw-%,%,$@)"; \
	if ! sudo -n $(HW_HELPER) "$$cmd"; then \
	  echo "Install helper once: sudo ./fermi_drv/tools/install_hw_helper.sh" >&2; \
	  exit 1; \
	fi
