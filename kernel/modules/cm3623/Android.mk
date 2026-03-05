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


ifeq ($(strip $(SEC_BOARD_USE_SENSOR)),true)
ifeq ($(strip $(SEC_BOARD_USE_CM3623)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_cm3623_kobject
LOCAL_KERNEL_OBJECT := PL_sensor
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS

LOCAL_SRC_FILES := \
	CM3623.c \
	sysfs.c \
	power.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
	CM3623.h \
	sysfs.h

include vendor/samsung/build/sec_kobject.mk

endif	## $(SEC_BOARD_USE_CM3623)
endif   ## $(SEC_BOARD_USE_SENSOR)

