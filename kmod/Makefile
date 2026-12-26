KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)

all:
	python3 -B $(PWD)/../tools/build_kmod_fasm2.py "$(KDIR)" "$(PWD)/../dist/fermi_bridge.ko"

clean:
	rm -f $(PWD)/fermi_bridge.ko $(PWD)/../dist/fermi_bridge.ko $(PWD)/*.o $(PWD)/*.mod* $(PWD)/*.symvers $(PWD)/*.order
