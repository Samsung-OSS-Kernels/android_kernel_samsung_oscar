/*
 * sysfs.h 
 *
 * Description: This file is an interface to sysfs.c
 *
 * Author: Varun Mahajan <m.varun@samsung.com>
 */

#ifndef _KR3DM_SYSFS_H
#define _KR3DM_SYSFS_H

#include <linux/device.h>
#include <linux/kernel.h>

#if defined(CONFIG_SENSORS_CORE)
#include <linux/sensors_core.h>
/*extern functions*/
extern int KR3DM_sysfs_init(struct sensors_dev *);
extern void KR3DM_sysfs_exit(struct sensors_dev *);
#endif

#endif

