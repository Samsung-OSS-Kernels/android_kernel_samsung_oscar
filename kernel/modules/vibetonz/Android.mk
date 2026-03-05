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


ifeq ($(strip $(SEC_BOARD_USE_VIBETONZ)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_vibetonz_kobject
LOCAL_KERNEL_OBJECT := vibetonz
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS

LOCAL_SRC_FILES := \
	tspdrv.c

LOCAL_ADDITIONAL_DEPENDENCIES := \
	tspdrv.h

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_VIBETONZ)

