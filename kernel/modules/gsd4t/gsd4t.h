/**
 * Project Name : Samsung Android
 *
 * Copyright 2010 by Samsung Electronics, Inc.
 * All rights reserved.
 *
 * Project Description :
 */

/**
 * File Name : gsd4t.h
 *
 * File Description :
 *
 * Author : Joo, Young Jin
 * Dept : System S/W Group (Open OS S/W)
 * Created Date : 18/Jan./2010
 */

#ifndef __GSD4T_H__
#define __GSD4T_H__

#include <linux/ioctl.h>
#include <linux/earlysuspend.h>
#include <linux/input.h>
#include <mach/mux.h>

/* IOCTLs for APPs */
#define GSD4T_IOCTL_READ        0x01
#define GSD4T_IOCTL_WRITE       0x02
#define GSD4T_IOCTL_POWER_ON    0x03
#define GSD4T_IOCTL_POWER_OFF   0x04
#define GSD4T_IOCTL_RESET_ON    0x05
#define GSD4T_IOCTL_RESET_OFF   0x06

#define GSD4T_ENABLE            1
#define GSD4T_DISABLE           0

struct gsd4t_platform_data {
	int reset;
	int clk_on;
	int intr;
};

#endif /* __GSD4T_H__ */
