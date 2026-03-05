
obj-$(CONFIG_MICROUSBIC_INTR) += microusbic_freescale.o microusbic_core.o
obj-$(CONFIG_SIDELOAD_EN) += sideload.o data.o

ifeq ($(CONFIG_SIDELOAD_EN),y)
microusbic-y :=	microusbic_core.o \
			microusbic_freescale.o \
			sideload.o \
			data.o
else
microusbic-y :=	microusbic_core.o \
			microusbic_freescale.o
endif

