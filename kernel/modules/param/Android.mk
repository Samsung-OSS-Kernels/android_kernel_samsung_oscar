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

ifeq ($(strip $(SEC_BOARD_USE_PARAM_DRIVER)),true)

LOCAL_PATH := $(call my-dir)
include $(CLEAR_VARS)

LOCAL_MODULE        := sec_param_kobject
LOCAL_KERNEL_OBJECT := param
LOCAL_MODULE_CLASS  := SEC_KERNEL_OBJECTS
LOCAL_SRC_FILES := \
    param.c
LOCAL_ADDITIONAL_DEPENDENCIES := \
    fsr/FSR.h \
    fsr/FSR_BML.h \
    fsr/FSR_DBG.h \
    fsr/FSR_LLD.h \
    fsr/FSR_LLD_4K_OneNAND.h \
    fsr/FSR_LLD_FlexOND.h \
    fsr/FSR_LLD_OneNAND.h \
    fsr/FSR_OAM.h \
    fsr/FSR_PAM.h \
    fsr/FSR_PartitionID.h \
    fsr/FSR_STL.h

include vendor/samsung/build/sec_kobject.mk

endif
