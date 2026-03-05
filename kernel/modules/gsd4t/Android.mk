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
# Author : Joo, Young Jin
# Dept : Symbian Lab. (Open OS S/W Group)
# Created Date : 29/Dec./2009
# Version : 1.0
##

ifeq ($(strip $(SEC_BOARD_USE_GSD4T_GPS)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_gsd4t_kobject
LOCAL_KERNEL_OBJECT := gsd4t
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    gsd4t.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    gsd4t.h

LOCAL_CFLAGS += -DCONFIG_GSD4T_USE_PROC_FILE

include vendor/samsung/build/sec_kobject.mk

endif	# $(SEC_BOARD_USE_GSD4T_GPS)
