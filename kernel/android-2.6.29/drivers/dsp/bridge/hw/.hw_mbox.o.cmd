cmd_drivers/dsp/bridge/hw/hw_mbox.o := arm-none-linux-gnueabi-gcc -Wp,-MD,drivers/dsp/bridge/hw/.hw_mbox.o.d  -nostdinc -isystem /opt/toolchains/arm-2008q3/bin/../lib/gcc/arm-none-linux-gnueabi/4.3.2/include -Iinclude  -I/home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include -include include/linux/autoconf.h -D__KERNEL__ -mlittle-endian -Iarch/arm/mach-omap2/include -Iarch/arm/plat-omap/include -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -Werror-implicit-function-declaration -Os -marm -fno-omit-frame-pointer -mapcs -mno-sched-prolog -mabi=aapcs-linux -mno-thumb-interwork -D__LINUX_ARM_ARCH__=7 -march=armv7-a -msoft-float -Uarm -fno-stack-protector -fno-omit-frame-pointer -fno-optimize-sibling-calls -g -Wdeclaration-after-statement -Wno-pointer-sign -fwrapv -D_TI_ -D_DB_TIOMAP -DTMS32060 -DTICFG_PROC_VER -DTICFG_EVM_TYPE -DCHNL_SMCLASS -DCHNL_MESSAGES -DUSE_LEVEL_1_MACROS -Idrivers/dsp/bridge/services -Idrivers/dsp/bridge/wmd -Idrivers/dsp/bridge/pmgr -Idrivers/dsp/bridge/rmgr -Idrivers/dsp/bridge/hw -Iarch/arm  -D"KBUILD_STR(s)=\#s" -D"KBUILD_BASENAME=KBUILD_STR(hw_mbox)"  -D"KBUILD_MODNAME=KBUILD_STR(bridgedriver)"  -c -o drivers/dsp/bridge/hw/hw_mbox.o drivers/dsp/bridge/hw/hw_mbox.c

deps_drivers/dsp/bridge/hw/hw_mbox.o := \
  drivers/dsp/bridge/hw/hw_mbox.c \
  drivers/dsp/bridge/hw/GlobalTypes.h \
  drivers/dsp/bridge/hw/MLBRegAcM.h \
    $(wildcard include/config/offset.h) \
    $(wildcard include/config/sidlemode/mask.h) \
    $(wildcard include/config/sidlemode/offset.h) \
    $(wildcard include/config/softreset/mask.h) \
    $(wildcard include/config/softreset/offset.h) \
    $(wildcard include/config/autoidle/mask.h) \
    $(wildcard include/config/autoidle/offset.h) \
  include/linux/io.h \
    $(wildcard include/config/mmu.h) \
    $(wildcard include/config/has/ioport.h) \
  include/linux/types.h \
    $(wildcard include/config/uid16.h) \
    $(wildcard include/config/lbd.h) \
    $(wildcard include/config/phys/addr/t/64bit.h) \
    $(wildcard include/config/64bit.h) \
  include/linux/posix_types.h \
  include/linux/stddef.h \
  include/linux/compiler.h \
    $(wildcard include/config/trace/branch/profiling.h) \
    $(wildcard include/config/profile/all/branches.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/enable/warn/deprecated.h) \
  include/linux/compiler-gcc.h \
    $(wildcard include/config/arch/supports/optimized/inlining.h) \
    $(wildcard include/config/optimize/inlining.h) \
  include/linux/compiler-gcc4.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/posix_types.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/types.h \
  include/asm-generic/int-ll64.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/io.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/byteorder.h \
  include/linux/byteorder/little_endian.h \
  include/linux/swab.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/swab.h \
  include/linux/byteorder/generic.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/memory.h \
    $(wildcard include/config/page/offset.h) \
    $(wildcard include/config/dram/size.h) \
    $(wildcard include/config/dram/base.h) \
    $(wildcard include/config/zone/dma.h) \
    $(wildcard include/config/discontigmem.h) \
    $(wildcard include/config/sparsemem.h) \
  include/linux/const.h \
  arch/arm/plat-omap/include/mach/memory.h \
    $(wildcard include/config/arch/omap1.h) \
    $(wildcard include/config/arch/omap2.h) \
    $(wildcard include/config/arch/omap3.h) \
    $(wildcard include/config/arch/omap15xx.h) \
    $(wildcard include/config/fb/omap/consistent/dma/size.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/sizes.h \
  include/asm-generic/memory_model.h \
    $(wildcard include/config/flatmem.h) \
    $(wildcard include/config/sparsemem/vmemmap.h) \
  arch/arm/plat-omap/include/mach/io.h \
    $(wildcard include/config/arch/omap3/virt/io/mem/remap.h) \
  arch/arm/plat-omap/include/mach/hardware.h \
    $(wildcard include/config/reg/base.h) \
    $(wildcard include/config/mach/omap/innovator.h) \
    $(wildcard include/config/mach/omap/h2.h) \
    $(wildcard include/config/mach/omap/perseus2.h) \
    $(wildcard include/config/mach/omap/fsample.h) \
    $(wildcard include/config/mach/omap/h3.h) \
    $(wildcard include/config/mach/omap/h4.h) \
    $(wildcard include/config/mach/nokia/n800.h) \
    $(wildcard include/config/mach/nokia770.h) \
    $(wildcard include/config/mach/nokia/rx51.h) \
    $(wildcard include/config/mach/omap/2430sdp.h) \
    $(wildcard include/config/mach/omap2evm.h) \
    $(wildcard include/config/mach/omap/3430sdp.h) \
    $(wildcard include/config/mach/omap3evm.h) \
    $(wildcard include/config/mach/omap3/beagle.h) \
    $(wildcard include/config/mach/omap/ldp.h) \
    $(wildcard include/config/mach/omap/apollon.h) \
    $(wildcard include/config/mach/omap/osk.h) \
    $(wildcard include/config/mach/voiceblue.h) \
    $(wildcard include/config/mach/omap/palmte.h) \
    $(wildcard include/config/mach/omap/palmz71.h) \
    $(wildcard include/config/mach/omap/palmtt.h) \
    $(wildcard include/config/mach/sx1.h) \
    $(wildcard include/config/mach/zeus.h) \
    $(wildcard include/config/mach/oscar.h) \
    $(wildcard include/config/mach/archer.h) \
    $(wildcard include/config/mach/halo.h) \
    $(wildcard include/config/mach/tickertape.h) \
  arch/arm/plat-omap/include/mach/cpu.h \
    $(wildcard include/config/arch/omap730.h) \
    $(wildcard include/config/arch/omap16xx.h) \
    $(wildcard include/config/arch/omap24xx.h) \
    $(wildcard include/config/arch/omap34xx.h) \
    $(wildcard include/config/arch/omap2420.h) \
    $(wildcard include/config/arch/omap2430.h) \
    $(wildcard include/config/arch/omap3430.h) \
  arch/arm/plat-omap/include/mach/serial.h \
    $(wildcard include/config/mach/omap/zoom2.h) \
  arch/arm/plat-omap/include/mach/omap730.h \
    $(wildcard include/config/base.h) \
  arch/arm/plat-omap/include/mach/omap1510.h \
  arch/arm/plat-omap/include/mach/omap16xx.h \
  arch/arm/plat-omap/include/mach/omap24xx.h \
  arch/arm/plat-omap/include/mach/omap34xx.h \
  arch/arm/plat-omap/include/mach/board-oscar.h \
    $(wildcard include/config/twl4030/gpio.h) \
    $(wildcard include/config/sec/log/buf.h) \
    $(wildcard include/config/log/buf/shift.h) \
  arch/arm/plat-omap/include/mach/oscar.h \
    $(wildcard include/config/oscar/emu00.h) \
    $(wildcard include/config/oscar/emu01.h) \
    $(wildcard include/config/oscar/emu02.h) \
    $(wildcard include/config/oscar/rev00.h) \
    $(wildcard include/config/oscar/rev00/emul.h) \
    $(wildcard include/config/oscar/rev01.h) \
    $(wildcard include/config/oscar/rev02.h) \
    $(wildcard include/config/oscar/rev03.h) \
    $(wildcard include/config/oscar/rev04.h) \
    $(wildcard include/config/oscar/rev05.h) \
    $(wildcard include/config/oscar/rev.h) \
    $(wildcard include/config/oscar/hw/rev.h) \
    $(wildcard include/config/board/name.h) \
    $(wildcard include/config/oscar/board/rev.h) \
    $(wildcard include/config/rev/str.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/page.h \
    $(wildcard include/config/cpu/copy/v3.h) \
    $(wildcard include/config/cpu/copy/v4wt.h) \
    $(wildcard include/config/cpu/copy/v4wb.h) \
    $(wildcard include/config/cpu/copy/feroceon.h) \
    $(wildcard include/config/cpu/sa1100.h) \
    $(wildcard include/config/cpu/xscale.h) \
    $(wildcard include/config/cpu/xsc3.h) \
    $(wildcard include/config/cpu/copy/v6.h) \
    $(wildcard include/config/aeabi.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/glue.h \
    $(wildcard include/config/cpu/arm610.h) \
    $(wildcard include/config/cpu/arm710.h) \
    $(wildcard include/config/cpu/abrt/lv4t.h) \
    $(wildcard include/config/cpu/abrt/ev4.h) \
    $(wildcard include/config/cpu/abrt/ev4t.h) \
    $(wildcard include/config/cpu/abrt/ev5tj.h) \
    $(wildcard include/config/cpu/abrt/ev5t.h) \
    $(wildcard include/config/cpu/abrt/ev6.h) \
    $(wildcard include/config/cpu/abrt/ev7.h) \
    $(wildcard include/config/cpu/pabrt/ifar.h) \
    $(wildcard include/config/cpu/pabrt/noifar.h) \
  include/asm-generic/page.h \
  drivers/dsp/bridge/hw/EasiGlobal.h \
  drivers/dsp/bridge/hw/MLBAccInt.h \
  drivers/dsp/bridge/hw/hw_defs.h \
  drivers/dsp/bridge/hw/hw_mbox.h \

drivers/dsp/bridge/hw/hw_mbox.o: $(deps_drivers/dsp/bridge/hw/hw_mbox.o)

$(deps_drivers/dsp/bridge/hw/hw_mbox.o):
