##
# Project Name : Samsung Android Build System
#
# Copyright 2009 by Samsung Electronics, Inc.
# All rights reserved.
#
# Project Description :
##

##
# File Name : Android.mk
#
# File Description :
#
# Author : Baek, Chang Joon (joon.c.baek@samsung.com)
# Dept : Symbian Lab. (Open OS S/W Group)
# Created Date : 04/Dec./2009
# Version : Baby-Raccoon
##

ifeq ($(strip $(SEC_BOARD_USE_SENSOR)),true)
ifeq ($(strip $(SEC_BOARD_USE_PL_SENSOR)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_pl_sensor_kobject
LOCAL_KERNEL_OBJECT := PL_sensor
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    main.c \
    i2c_drv.c \
    L_dev.c \
    P_dev.c \
    sysfs.c \
    PL_power.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    common.h \
    i2c_drv.h \
    ioctls.h \
    L_dev.h \
    main.h \
    P_dev.h \
    P_regs.h \
    sysfs.h

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_PL_SENSOR)
endif   ## $(SEC_BOARD_USE_SENSOR)

