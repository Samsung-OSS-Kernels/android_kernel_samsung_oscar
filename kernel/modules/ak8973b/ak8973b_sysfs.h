/*
 * sysfs.h 
 *
 * Description: This file is an interface to sysfs.c
 *
 */

#ifndef _AK8973B_SYSFS_H
#define _AK8973B_SYSFS_H

#include <linux/device.h>
#include <linux/kernel.h>

#include "common.h"

/*extern functions*/
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
#include <linux/sensors_core.h>
extern int ak8973b_sysfs_init(struct sensors_dev *);
extern void ak8973b_sysfs_exit(struct sensors_dev *);
#endif

#endif

