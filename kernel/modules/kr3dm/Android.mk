##
# Project Name : Samsung Android Build System
#
# Copyright 2009 by Samsung Electronics, Inc.
# All rights reserved.
#
# Project Description :
##

ifeq ($(strip $(SEC_BOARD_USE_SENSOR)),true)
ifeq ($(strip $(SEC_BOARD_USE_ACCEL_KR3DM)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_accel_kobject
LOCAL_KERNEL_OBJECT := accel
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    KR3DM_main.c \
    KR3DM_dev.c \
    KR3DM_i2c_drv.c \
    KR3DM_sysfs.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    common.h \
    KR3DM_main.h \
    KR3DM_dev.h \
    KR3DM_i2c_drv.h \
    KR3DM_sysfs.h \
    KR3DM_regs.h

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_ACCEL_KR3DM)
endif   ## $(SEC_BOARD_USE_SENSOR)

