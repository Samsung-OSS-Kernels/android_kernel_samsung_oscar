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
# Author : jung, Won suk (grant.jung@samsung.com)
# Dept : System sw.
# Created Date : 19/Jan./2010
# Version : Baby-Raccoon
##

ifeq ($(strip $(SEC_OPHONE_USE_MODEM_DELAY)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_m_relay_kobject
LOCAL_KERNEL_OBJECT := modem_relay
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    modemrelay.c \
    modem_relay_buffer.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    modem_relay_buffer.h

include vendor/samsung/build/sec_kobject.mk


endif   ## $(SEC_OPHONE_USE_MODEM_DELAY)

