.PHONY: all clean
.EXPORT_ALL_VARIABLES:

ARCH=arm

CC=gcc
LD=ld
AR=ar

CROSS_COMPILE=/opt/customer_toolchains/SEC.TELE/Archer/arm-2008q3/bin/arm-none-linux-gnueabi-
CROSS_CC=$(CROSS_COMPILE)gcc -static
CROSS_LD=$(CROSS_COMPILE)ld
CROSS_AR=$(CROSS_COMPILE)ar
CROSS_STRIP=$(CROSS_COMPILE)strip

TOPDIR=$(shell /bin/pwd)
SOURCE=$(shell if [ -d "$(TOPDIR)/src" ]; then echo "$(TOPDIR)/src"; \
		else echo ""; fi)
LIBDIR=$(TOPDIR)/lib
INCDIR=$(SOURCE)/inc

CFLAGS = -static -I$(TOPDIR) -D_FILE_OFFSET_BITS=64 -fshort-wchar
CFLAGS += -DSUPPORT_ANDROID

all: library mkrfs 

LINUX_TYPE=$(shell getconf LONG_BIT)

ifeq ($(LINUX_TYPE),64)
OPTFLAGS2 += -DUSE_64_BIT_ADDRESS
endif

library:
ifneq ($(SOURCE),)
	@echo "Make library"
	@mkdir -p $(LIBDIR)
	@$(MAKE) -C $(SOURCE) all
	@$(MAKE) -f Makefile.target -C $(SOURCE) all
endif

mkrfs: mkrfs.c $(LIBDIR)/libtfs5_$(LINUX_TYPE).a common.h
	@echo "Build mkrfs"
	$(CC) $(CFLAGS) $(OPTFLAGS) -o $@ $< $(LIBDIR)/libtfs5_$(LINUX_TYPE).a $(LIBDIR)/iconv/lib/libiconv.a

rchkdsk: rchkdsk.c $(LIBDIR)/libtfs5_$(ARCH).a common.h
	@echo "Build rchkdsk"
	$(CROSS_CC) $(CFLAGS) -o $@ $< $(LIBDIR)/libtfs5_$(ARCH).a

fat.format: fat.format.c $(LIBDIR)/libtfs5_$(ARCH).a common.h
	@echo "Build fat.format"
	$(CROSS_CC) $(CFLAGS) -o $@ $< $(LIBDIR)/libtfs5_$(ARCH).a

strip:
	$(CROSS_STRIP) rchkdsk
	$(CROSS_STRIP) fat.format

clean:
	@echo "Clean files"
	rm -f mkrfs.o mkrfs
	rm -f fat.format rchkdsk.o rchkdsk
ifneq ($(SOURCE),)
	#rm -f $(LIBDIR)/libtfs5.a $(LIBDIR)/libtfs5_$(ARCH).a
	@$(MAKE) -C $(SOURCE) clean
	@$(MAKE) -f Makefile.target -C $(SOURCE) clean
endif
