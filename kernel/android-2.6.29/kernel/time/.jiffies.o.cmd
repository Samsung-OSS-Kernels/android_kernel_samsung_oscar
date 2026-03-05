cmd_kernel/time/jiffies.o := arm-none-linux-gnueabi-gcc -Wp,-MD,kernel/time/.jiffies.o.d  -nostdinc -isystem /opt/toolchains/arm-2008q3/bin/../lib/gcc/arm-none-linux-gnueabi/4.3.2/include -Iinclude  -I/home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include -include include/linux/autoconf.h -D__KERNEL__ -mlittle-endian -Iarch/arm/mach-omap2/include -Iarch/arm/plat-omap/include -Wall -Wundef -Wstrict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -Werror-implicit-function-declaration -Os -marm -fno-omit-frame-pointer -mapcs -mno-sched-prolog -mabi=aapcs-linux -mno-thumb-interwork -D__LINUX_ARM_ARCH__=7 -march=armv7-a -msoft-float -Uarm -fno-stack-protector -fno-omit-frame-pointer -fno-optimize-sibling-calls -g -Wdeclaration-after-statement -Wno-pointer-sign -fwrapv  -D"KBUILD_STR(s)=\#s" -D"KBUILD_BASENAME=KBUILD_STR(jiffies)"  -D"KBUILD_MODNAME=KBUILD_STR(jiffies)"  -c -o kernel/time/jiffies.o kernel/time/jiffies.c

deps_kernel/time/jiffies.o := \
  kernel/time/jiffies.c \
  include/linux/clocksource.h \
    $(wildcard include/config/ia64.h) \
    $(wildcard include/config/clocksource/watchdog.h) \
    $(wildcard include/config/generic/time/vsyscall.h) \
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
  include/linux/timex.h \
    $(wildcard include/config/no/hz.h) \
  include/linux/time.h \
  include/linux/cache.h \
    $(wildcard include/config/smp.h) \
    $(wildcard include/config/arch/has/cache/line/size.h) \
  include/linux/kernel.h \
    $(wildcard include/config/preempt/voluntary.h) \
    $(wildcard include/config/debug/spinlock/sleep.h) \
    $(wildcard include/config/prove/locking.h) \
    $(wildcard include/config/printk.h) \
    $(wildcard include/config/dynamic/printk/debug.h) \
    $(wildcard include/config/numa.h) \
    $(wildcard include/config/ftrace/mcount/record.h) \
  /opt/toolchains/arm-2008q3/bin/../lib/gcc/arm-none-linux-gnueabi/4.3.2/include/stdarg.h \
  include/linux/linkage.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/linkage.h \
  include/linux/bitops.h \
    $(wildcard include/config/generic/find/first/bit.h) \
    $(wildcard include/config/generic/find/last/bit.h) \
    $(wildcard include/config/generic/find/next/bit.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/bitops.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/system.h \
    $(wildcard include/config/cpu/xsc3.h) \
    $(wildcard include/config/cpu/sa1100.h) \
    $(wildcard include/config/cpu/sa110.h) \
  include/linux/irqflags.h \
    $(wildcard include/config/trace/irqflags.h) \
    $(wildcard include/config/irqsoff/tracer.h) \
    $(wildcard include/config/preempt/tracer.h) \
    $(wildcard include/config/trace/irqflags/support.h) \
    $(wildcard include/config/x86.h) \
  include/linux/typecheck.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/irqflags.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/ptrace.h \
    $(wildcard include/config/arm/thumb.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/hwcap.h \
  include/asm-generic/cmpxchg-local.h \
  include/asm-generic/cmpxchg.h \
  include/asm-generic/bitops/non-atomic.h \
  include/asm-generic/bitops/fls64.h \
  include/asm-generic/bitops/sched.h \
  include/asm-generic/bitops/hweight.h \
  include/asm-generic/bitops/lock.h \
  include/linux/log2.h \
    $(wildcard include/config/arch/has/ilog2/u32.h) \
    $(wildcard include/config/arch/has/ilog2/u64.h) \
  include/linux/ratelimit.h \
  include/linux/param.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/param.h \
    $(wildcard include/config/hz.h) \
  include/linux/dynamic_printk.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/byteorder.h \
  include/linux/byteorder/little_endian.h \
  include/linux/swab.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/swab.h \
  include/linux/byteorder/generic.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/bug.h \
    $(wildcard include/config/bug.h) \
    $(wildcard include/config/debug/bugverbose.h) \
  include/asm-generic/bug.h \
    $(wildcard include/config/generic/bug.h) \
    $(wildcard include/config/generic/bug/relative/pointers.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/cache.h \
  include/linux/seqlock.h \
  include/linux/spinlock.h \
    $(wildcard include/config/debug/spinlock.h) \
    $(wildcard include/config/generic/lockbreak.h) \
    $(wildcard include/config/preempt.h) \
    $(wildcard include/config/debug/lock/alloc.h) \
  include/linux/preempt.h \
    $(wildcard include/config/debug/preempt.h) \
    $(wildcard include/config/preempt/notifiers.h) \
  include/linux/thread_info.h \
    $(wildcard include/config/compat.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/thread_info.h \
    $(wildcard include/config/arm/thumbee.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/fpstate.h \
    $(wildcard include/config/vfpv3.h) \
    $(wildcard include/config/iwmmxt.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/domain.h \
    $(wildcard include/config/io/36.h) \
    $(wildcard include/config/mmu.h) \
  include/linux/list.h \
    $(wildcard include/config/debug/list.h) \
  include/linux/poison.h \
  include/linux/prefetch.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/processor.h \
  include/linux/stringify.h \
  include/linux/bottom_half.h \
  include/linux/spinlock_types.h \
  include/linux/spinlock_types_up.h \
  include/linux/lockdep.h \
    $(wildcard include/config/lockdep.h) \
    $(wildcard include/config/lock/stat.h) \
    $(wildcard include/config/generic/hardirqs.h) \
  include/linux/spinlock_up.h \
  include/linux/spinlock_api_up.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/atomic.h \
  include/asm-generic/atomic.h \
  include/linux/math64.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/div64.h \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/timex.h \
  arch/arm/plat-omap/include/mach/timex.h \
    $(wildcard include/config/omap/32k/timer.h) \
    $(wildcard include/config/omap/32k/timer/hz.h) \
  include/linux/timer.h \
    $(wildcard include/config/timer/stats.h) \
    $(wildcard include/config/debug/objects/timers.h) \
  include/linux/ktime.h \
    $(wildcard include/config/ktime/scalar.h) \
  include/linux/jiffies.h \
  include/linux/debugobjects.h \
    $(wildcard include/config/debug/objects.h) \
    $(wildcard include/config/debug/objects/free.h) \
  /home/junehee.yun/Perforce_JF3/ANRD_MAIN/Eclair/project/Oscar/integration/kernel/android-2.6.29/arch/arm/include/asm/io.h \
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
  include/linux/init.h \
    $(wildcard include/config/modules.h) \
    $(wildcard include/config/hotplug.h) \

kernel/time/jiffies.o: $(deps_kernel/time/jiffies.o)

$(deps_kernel/time/jiffies.o):
