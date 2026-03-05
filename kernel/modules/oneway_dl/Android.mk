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
# Author : Seo, Won Hee (#4579, wonhee48.seo@samsung.com)
# Dept : System S/W Group, OMAP Part
# Created Date : 02/Feb./2010
# Version : Baby-Raccoon
##

ifeq ($(strip $(SEC_BOARD_USE_ONEWAY_DL)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_oneway_dl_kobject
LOCAL_KERNEL_OBJECT := oneway_dl
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    oneway_dl.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    oneway_dl.h

include vendor/samsung/build/sec_kobject.mk

##
## update tool
SEC_TARGET_PRODUCTS := oscar

ifneq ($(filter $(SEC_TARGET_PRODUCT),$(TARGET_PRODUCT)),)
include $(CLEAR_VARS)

LOCAL_MODULE := firmware_update
LOCAL_SRC_FILES := firmware_update.c

LOCAL_FORCE_STATIC_EXECUTABLE := true
LOCAL_MODULE_PATH := $(PRODUCT_OUT)/OMS/misc

LOCAL_STATIC_LIBRARIES := libcutils libc

include $(BUILD_EXECUTABLE)
endif	## $(SEC_TARGET_PRODUCT)

## TODO: DO NOT REMOVE OR MODIFY BELLOW
SEC_TARGET_PRODUCTS :=

endif   ## $(SEC_BOARD_USE_ONEWAY)

