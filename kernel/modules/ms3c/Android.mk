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
ifeq ($(strip $(SEC_BOARD_USE_COMPASS_MS3C)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_compass_kobject
LOCAL_KERNEL_OBJECT := compass
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    ms3c.c \
    ms3c_i2c.c \
    ms3c_sysfs.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    common.h \
    ms3c.h \
    ms3c_i2c.h

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_COMPASS_MS3C)
endif   ## $(SEC_BOARD_USE_SENSOR)

