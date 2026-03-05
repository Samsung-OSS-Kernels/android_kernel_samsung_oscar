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
# Author : Park, Gyu Joon (#1421, gyujoon.park@samsung.com)
# Dept : Symbian Lab. (Open OS S/W Group)
# Created Date : 04/Dec./2009
# Version : Baby-Raccoon
##

ifeq ($(strip $(SEC_BOARD_USE_DPRAM)),true)
ifeq ($(strip $(SEC_BOARD_USE_DPRAM_FLASHLESS)),true)
ifeq ($(strip $(SEC_BOARD_USE_MULTIPDP)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_multipdp_kobject
LOCAL_KERNEL_OBJECT := multipdp
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    multipdp.c
LOCAL_ADDITIONAL_DEPENDENCIES := \

include vendor/samsung/build/sec_kobject.mk

endif   ## $(SEC_BOARD_USE_MULTIPDP)
endif   ## $(SEC_BOARD_USE_DPRAM_FLASHLESS)
endif   ## $(SEC_BOARD_USE_DPRAM)

