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
# Author : Park, Ryun Kyun (ryun.park@samsung.com)
# Dept : Symbian Lab. (Open OS S/W Group)
# Created Date : 04/Dec./2009
# Version : Baby-Raccoon
##

ifeq ($(strip $(SEC_BOARD_USE_SENSOR)),true)
ifeq ($(strip $(SEC_BOARD_USE_COMPASS_AK8973B)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_compass_kobject
LOCAL_KERNEL_OBJECT := compass
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    ak8973b.c \
    ak8973b_dev.c \
    ak8973b_i2c.c \
    ak8973b_sysfs.c \
    dummy_sysfs.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    common.h \
    ak8973b.h \
    ak8973b_dev.h \
    ak8973b_i2c.h \
    ak8973b_sysfs.h \
    dummy_sysfs.h

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_COMPASS)
endif   ## $(SEC_BOARD_USE_SENSOR)

