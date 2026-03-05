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
##


ifeq ($(strip $(SEC_BOARD_USE_FMRADIO)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_Si4709_driver_kobject
LOCAL_KERNEL_OBJECT := Si4709_driver
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS

LOCAL_SRC_FILES := \
	Si4709_dev.c \
	Si4709_i2c_drv.c \
	Si4709_main.c \
	
LOCAL_ADDITIONAL_DEPENDENCIES := \
	common.h \
	Si4709_dev.h \
	Si4709_i2c_drv.h \
	Si4709_ioctl.h \
	Si4709_main.h \
	Si4709_regs.h

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_FMRADIO)

