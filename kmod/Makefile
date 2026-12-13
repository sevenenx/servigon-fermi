obj-m := fermi_bridge.o
fermi_bridge-y := fermi_bridge_main.o fermi_bridge_irq.o fermi_bridge_dma.o fermi_bridge_dmabuf.o fermi_bridge_aux.o fermi_bridge_dp.o fermi_bridge_vram.o fermi_bridge_evo.o fermi_bridge_conn.o fermi_bridge_kms.o
ccflags-y := -Wall -Wextra -Werror

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)
KCC  := $(shell command -v x86_64-linux-gnu-gcc-13 || command -v gcc)

all:
	$(MAKE) -C $(KDIR) M=$(PWD) CC=$(KCC) modules
	mkdir -p $(PWD)/../dist
	cp -f $(PWD)/fermi_bridge.ko $(PWD)/../dist/fermi_bridge.ko
	rm -f $(PWD)/fermi_bridge.mod.c $(PWD)/.fermi_bridge.mod.o.cmd $(PWD)/fermi_bridge.mod.o

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) clean
	rm -f $(PWD)/../dist/fermi_bridge.ko
