#!/bin/bash
KERNEL=kernel_current
FSR=build_current
ARCH=arm

HEADER=$KERNEL/include/linux/fs.h

function modify_26_config () {
	local conf1=$1
	local conf2=$2

	# modify 1st configuration[fsr]
	grep -q "source \"drivers\/fsr\/Kconfig\"" $conf1
	if [ $? -eq 1 ]; then
		sed -i.bak -e '
/drivers\/parport/ i\
# for FSR\
source \"drivers/fsr/Kconfig\"\
' $conf1
	fi

	# modify 2nd configuration[tfsr]
	grep -q "source \"drivers\/tfsr\/Kconfig\"" $conf1
	if [ $? -eq 1 ]; then
		sed -i.bak -e '
/drivers\/parport/ i\
# for TINY_FSR\
source \"drivers/tfsr/Kconfig\"\
' $conf1
	fi
}

function modify_26_makefile () {
	local make1=$1

	# modify 1st makefile
	grep -q "CONFIG_RFS_FSR" $make1
	if [ $? -eq 1 ]; then
		sed -i.bak -e '
/CONFIG_MTD/ a\
obj-$(CONFIG_RFS_FSR)		+= fsr/
' $make1
	fi

	# modify 2nd makefile
	grep -q "CONFIG_TINY_FSR" $make1
	if [ $? -eq 1 ]; then
		sed -i.bak -e '
/CONFIG_MTD/ a\
obj-$(CONFIG_TINY_FSR)		+= tfsr/
' $make1
	fi
}

function do_link () {
## 2009.09.28 / youngjin79.joo / HQ
## [[START>>> fix to use the absolute path name
#      local INC_BASE=../../../$FSR/include/linux
#
#      ln -sf ../../$FSR/drivers/fsr $KERNEL/drivers/
#      ln -sf ../../$FSR/drivers/tfsr $KERNEL/drivers/
#      ln -sf $INC_BASE/fsr_if.h $KERNEL/include/linux/
    local CUR_DIR=`pwd`
    local INC_BASE=$FSR/include/linux

    ln -sf ${CUR_DIR}/${FSR}/drivers/fsr ${KERNEL}/drivers/
    ln -sf ${CUR_DIR}/${FSR}/drivers/tfsr ${KERNEL}/drivers/
    ln -sf ${CUR_DIR}/${INC_BASE}/fsr_if.h ${KERNEL}/include/linux/
## fix to use the absolute path name <<<END]]
}

case $ARCH in
mips)
        modify_26_config $KERNEL/drivers/Kconfig
        ;;
arm)
        modify_26_config $KERNEL/arch/$ARCH/Kconfig
        ;;
esac
	modify_26_makefile $KERNEL/drivers/Makefile

	do_link

echo "Setup complete"

