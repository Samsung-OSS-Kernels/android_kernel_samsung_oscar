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
ifeq ($(strip $(SEC_BOARD_USE_ACCEL_BMA023)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_accel_kobject
LOCAL_KERNEL_OBJECT := accel
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    bma023.c \
    bma023_dev.c \
    bma023_i2c.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    common.h \
    bma023.h \
    bma023_dev.h \
    bma023_i2c.h \

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_ACCEL_BMA023)
endif   ## $(SEC_BOARD_USE_SENSOR)

