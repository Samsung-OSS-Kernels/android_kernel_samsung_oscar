/*
 * sysfs.h 
 * Description: This file is an interface to sysfs.c
 * Author: Steve Kang <ss75.kang@samsung.com>
 */

#ifndef __SYSFS_H__
#define __SYSFS_H__

#include <linux/device.h>
#include <linux/kernel.h>

#include <linux/sensors_core.h>

/*extern functions*/
extern int proximity_sysfs_init(struct sensors_dev *);
extern void proximity_sysfs_exit(struct sensors_dev *);

extern int light_sensor_sysfs_init(struct sensors_dev *);
extern void light_sensor_sysfs_exit(struct sensors_dev *);
#endif	// __SYSFS_H__

