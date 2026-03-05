cmd_arch/arm/mm/proc-v7.o := arm-none-linux-gnueabi-gcc -Wp,-MD,arch/arm/mm/.proc-v7.o.d  -nostdinc -isystem /opt/toolchains/arm-2008q3/bin/../lib/gcc/arm-none-linux-gnueabi/4.3.2/include -Iinclude  -I/home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include -include include/linux/autoconf.h -D__KERNEL__ -mlittle-endian -Iarch/arm/mach-omap2/include -Iarch/arm/plat-omap/include -D__ASSEMBLY__ -mabi=aapcs-linux -mno-thumb-interwork -D__LINUX_ARM_ARCH__=7 -march=armv7-a  -msoft-float -gdwarf-2     -c -o arch/arm/mm/proc-v7.o arch/arm/mm/proc-v7.S

deps_arch/arm/mm/proc-v7.o := \
  arch/arm/mm/proc-v7.S \
    $(wildcard include/config/smp.h) \
    $(wildcard include/config/mmu.h) \
    $(wildcard include/config/arm/errata/430973.h) \
    $(wildcard include/config/cpu/user/l2/ple/access.h) \
  include/linux/linkage.h \
  include/linux/compiler.h \
    $(wildcard include/config/trace/branch/profiling.h) \
    $(wildcard include/config/profile/all/branches.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/enable/warn/deprecated.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/linkage.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/assembler.h \
    $(wildcard include/config/cpu/feroceon.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/ptrace.h \
    $(wildcard include/config/arm/thumb.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/hwcap.h \
  include/asm/asm-offsets.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/pgtable-hwdef.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/pgtable.h \
  include/asm-generic/4level-fixup.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/proc-fns.h \
    $(wildcard include/config/cpu/32.h) \
    $(wildcard include/config/cpu/arm610.h) \
    $(wildcard include/config/cpu/arm7tdmi.h) \
    $(wildcard include/config/cpu/arm710.h) \
    $(wildcard include/config/cpu/arm720t.h) \
    $(wildcard include/config/cpu/arm740t.h) \
    $(wildcard include/config/cpu/arm9tdmi.h) \
    $(wildcard include/config/cpu/arm920t.h) \
    $(wildcard include/config/cpu/arm922t.h) \
    $(wildcard include/config/cpu/arm925t.h) \
    $(wildcard include/config/cpu/arm926t.h) \
    $(wildcard include/config/cpu/arm940t.h) \
    $(wildcard include/config/cpu/arm946e.h) \
    $(wildcard include/config/cpu/sa110.h) \
    $(wildcard include/config/cpu/sa1100.h) \
    $(wildcard include/config/cpu/arm1020.h) \
    $(wildcard include/config/cpu/arm1020e.h) \
    $(wildcard include/config/cpu/arm1022.h) \
    $(wildcard include/config/cpu/arm1026.h) \
    $(wildcard include/config/cpu/xscale.h) \
    $(wildcard include/config/cpu/xsc3.h) \
    $(wildcard include/config/cpu/v6.h) \
    $(wildcard include/config/cpu/v7.h) \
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
  arch/arm/plat-omap/include/mach/vmalloc.h \
    $(wildcard include/config/arch/omap3/virt/io/mem/remap.h) \
  arch/arm/mm/proc-macros.S \
    $(wildcard include/config/cpu/dcache/writethrough.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/thread_info.h \
    $(wildcard include/config/arm/thumbee.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/fpstate.h \
    $(wildcard include/config/vfpv3.h) \
    $(wildcard include/config/iwmmxt.h) \

arch/arm/mm/proc-v7.o: $(deps_arch/arm/mm/proc-v7.o)

$(deps_arch/arm/mm/proc-v7.o):
