/*
 * sysfs.h 
 *
 * Description: This file is an interface to sysfs.c
 *
 */

#ifndef _DUMMY_SYSFS_H
#define _DUMMY_SYSFS_H

#include <linux/device.h>
#include <linux/kernel.h>

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
#include <linux/sensors_core.h>
extern int ak8973b_dummy_sysfs_init(struct sensors_dev *);
extern void ak8973b_dummy_sysfs_exit(struct sensors_dev *);

typedef struct {
	int threshold;
	int power_state;
	int polling_interval;
} Orientation_state_t;

#endif

#endif

