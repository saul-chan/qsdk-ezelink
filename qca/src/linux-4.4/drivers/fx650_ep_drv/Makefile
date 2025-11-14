#
# Makefile for the Linux kernel device drivers.
#
#
KERNELDIR ?=$(KERNEL_BUILD)

EXTRA_CFLAGS += -Wno-error -Wno-packed-bitfield-compat

ccflags-y += -DCONFIG_SPRD_SIPA
ccflags-y += -DCONFIG_SPRD_SIPC
ccflags-y += -DCONFIG_SPRD_SIPC_SPIPE
ccflags-y += -DCONFIG_SPRD_SIPC_SPOOL
ccflags-y += -DCONFIG_SPRD_MCD
ccflags-y += -DCONFIG_SPRD_PCIE_EP_DEVICE
ccflags-y += -DCONFIG_SPRD_IPA_PCIE_WORKROUND

obj-y += fx650_pcie.o

fx650_pcie-objs := \
					modem/mcd/modem_ctrl.o \
					modem/pcie/sprd_pcie_ep_device.o \
					modem/pcie/sprd_pcie_ep_quirks.o \
					modem/pcie/pcie_host_resource.o \
					modem/power_manager/power_manager.o \
					modem/sipc/sipc.o \
					modem/sipc/smsg.o \
					modem/sipc/smem.o \
					modem/sipc/sbuf.o \
					modem/sipc/sblock.o \
					modem/sipc/sipc_debugfs.o \
					modem/sipc/spipe.o \
					modem/sipc/spool.o \
					sipa/sipa_core.o \
					sipa/sipa_skb_send.o \
					sipa/sipa_skb_recv.o \
					sipa/sipa_nic.o \
					sipa/sipa_debugfs.o \
					sipa/sipa_dele_cmn.o \
					sipa/sipa_eth.o \
					sipa/sipa_dummy.o \
					sipa/sipa_fibocom.o \
					sipa/sipa_phy_v0/sipa_fifo_irq_hal.o \
					sipa/sipa_phy_v0/sipa_common_fifo_hal.o

PWD := $(shell pwd)
ifeq ($(ARCH),)
ARCH := arm
#ARCH := $(shell uname -m)
endif
ifeq ($(CROSS_COMPILE),)
CROSS_COMPILE := /opt/toolchains/crosstools-arm-gcc-9.2-linux-4.19-glibc-2.30-binutils-2.32/bin/arm-linux-
#CROSS_COMPILE := /opt/toolchains/crosstools-aarch64-gcc-9.2-linux-4.19-glibc-2.30-binutils-2.32/bin/aarch64-linux-
endif
ifeq ($(KERNELDIR),)
KERNELDIR := ../kernel/linux-4.19
#KERNELDIR := /lib/modules/$(shell uname -r)/build
endif

fx650_pcie: clean
	$(MAKE) ARCH=${ARCH} CROSS_COMPILE=${CROSS_COMPILE} -C $(KERNELDIR) M=$(PWD) modules

clean:
	$(MAKE) ARCH=${ARCH} CROSS_COMPILE=${CROSS_COMPILE} -C $(KERNELDIR) M=$(PWD) clean
	find . -name *.o | xargs rm -f

