/**
 * Project Name : Samsung Android
 *
 * Copyright 2010 by Samsung Electronics, Inc.
 * All rights reserved.
 *
 * Project Description :
 */

/**
 * File Name : gsd4t.c
 *
 * File Description :
 *
 * Author : Heo, Chang Oh
 *          Joo, Young Jin
 * Dept : System S/W Group (Open OS S/W)
 * Created Date : 18/Jan./2010
 */

#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/gpio.h>
#include <linux/stat.h>
#include <linux/proc_fs.h>
#include <linux/delay.h>

#include <mach/mux.h>
#include <mach/hardware.h>
#include <mach/gpio.h>

#include "gsd4t.h"

static int init_hw = 0;
static unsigned int gpio_ap_agps_tsync = OMAP_GPIO_AP_AGPS_TSYNC;
static unsigned int gpio_gps_en = OMAP_GPIO_GPS_EN;
static unsigned int gpio_agps_onoff = OMAP_GPIO_AGPS_ONOFF;
static unsigned int gpio_agps_resetn = OMAP_GPIO_AGPS_RESETn;

module_param(init_hw, bool, 0);
module_param(gpio_ap_agps_tsync, uint, 0);
module_param(gpio_gps_en, uint, 0);
module_param(gpio_agps_onoff, uint, 0);
module_param(gpio_agps_resetn, uint, 0);

static int gsd4t_open(struct inode *, struct file *);

static int gsd4t_release(struct inode *, struct file *);

static int gsd4t_ioctl(struct inode *, struct file *, unsigned int,
		       unsigned long);

static int gsd4t_control_power(const int enable);

static int gsd4t_control_reset(const int reset);

#ifdef CONFIG_GSD4T_USE_PROC_FILE
static int gsd4t_read_proc(char *, char **, off_t, int, int *, void *);

struct proc_dir_entry *gsd4t_proc = NULL;

static char proc_str[PAGE_SIZE - 80] = { '\0', };
#endif /* CONFIG_GSD4T_USE_PROC_FILE */

static struct file_operations gsd4t_fops = {
	.owner = THIS_MODULE,
	.open = gsd4t_open,
	.ioctl = gsd4t_ioctl,
	.release = gsd4t_release,
};

static struct miscdevice gsd4t_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "gsd4t_gps",
	.fops = &gsd4t_fops,
};

static int gsd4t_open(struct inode *inode, struct file *file)
{
	return 0;
}				/* end function gsd4t_open */

static int gsd4t_release(struct inode *inode, struct file *file)
{
	return 0;
}				/* end function gsd4t_release */

static int gsd4t_ioctl(struct inode *inode, struct file *file,
		       unsigned int cmd, unsigned long arg)
{
	arg = arg;		/* to avoid warnings */

	switch (cmd) {
	case GSD4T_IOCTL_READ:
		break;
	case GSD4T_IOCTL_WRITE:
		break;
	case GSD4T_IOCTL_POWER_ON:
		gsd4t_control_power(GSD4T_ENABLE);
		break;
	case GSD4T_IOCTL_POWER_OFF:
		gsd4t_control_power(GSD4T_DISABLE);
		break;
	case GSD4T_IOCTL_RESET_ON:
		gsd4t_control_reset(GSD4T_ENABLE);
		break;
	case GSD4T_IOCTL_RESET_OFF:
		gsd4t_control_reset(GSD4T_DISABLE);
		break;
	default:
		break;
	}

	return 0;
}				/* end function gsd4t_ioctl */

static void gsd4t_init_hw(void)
{
	gpio_free(gpio_ap_agps_tsync);
	gpio_free(gpio_gps_en);
	gpio_free(gpio_agps_onoff);
	gpio_free(gpio_agps_resetn);

	if (gpio_is_valid(gpio_ap_agps_tsync)) {
		if (gpio_request(gpio_ap_agps_tsync, NULL))
			printk(KERN_ERR
			       "failed to request gpio_ap_agps_tsync\n");
		gpio_direction_output(gpio_ap_agps_tsync, 0);
	}

	if (gpio_is_valid(gpio_gps_en)) {
		if (gpio_request(gpio_gps_en, NULL))
			printk(KERN_ERR "failed to request gpio_gps_en\n");
		gpio_direction_output(gpio_gps_en, 0);
	}

	if (gpio_is_valid(gpio_agps_onoff)) {
		if (gpio_request(gpio_agps_onoff, NULL))
			printk(KERN_ERR "failed to request gpio_agps_onoff\n");
		gpio_direction_output(gpio_agps_onoff, 0);
	}

	if (gpio_is_valid(gpio_agps_resetn)) {
		if (gpio_request(gpio_agps_resetn, NULL))
			printk(KERN_ERR "failed to request gpio_agps_resetn\n");
		gpio_direction_output(gpio_agps_resetn, 0);
	}
}				/* end function gsd4t_init_hw */

static int __init gsd4t_driver_init(void)
{
	int ret = 0;

#ifdef CONFIG_GSD4T_USE_PROC_FILE
	gsd4t_proc = create_proc_entry("gsd4t_gps", S_IFREG | S_IRWXU, NULL);

	if (gsd4t_proc) {
		gsd4t_proc->data = proc_str;
		gsd4t_proc->read_proc = gsd4t_read_proc;
		gsd4t_proc->write_proc = NULL;
	}
#endif /* CONFIG_GSD4T_USE_PROC_FILE */

	if ((ret = misc_register(&gsd4t_device)) < 0) {
		printk(KERN_ERR "register failed - %d\n", ret);
		misc_register(&gsd4t_device);
	}

	if (init_hw == 1)
		gsd4t_init_hw();

	gpio_set_value(gpio_gps_en, 1);

	return ret;
}				/* end function gsd4t_driver_init */

static void __exit gsd4t_driver_exit(void)
{
#ifdef CONFIG_GSD4T_USE_PROC_FILE
	remove_proc_entry("gsd4t_gps", gsd4t_proc);
#endif /* CONFIG_GSD4T_USE_PROC_FILE */

	gpio_set_value(gpio_gps_en, 0);

	misc_deregister(&gsd4t_device);
}				/* end function gsd4t_driver_exit */

static int gsd4t_control_power(const int enable)
{
	if (enable) {
		/*gpio_direction_output(gpio_agps_onoff, 1); */
		gpio_set_value(gpio_agps_onoff, 1);
		printk(KERN_INFO "power on\n");
	} else {
		/*gpio_direction_output(gpio_agps_onoff, 0); */
		gpio_set_value(gpio_agps_onoff, 0);
		printk(KERN_INFO "power off\n");
	}

	return 0;
}				/* end function gsd4t_constrol_power */

EXPORT_SYMBOL(gsd4t_control_power);

static int gsd4t_control_reset(const int reset)
{
	if (reset == GSD4T_ENABLE) {
		/*gpio_direction_output(gpio_agps_resetn, 1); */
		gpio_set_value(gpio_agps_resetn, 1);
		printk(KERN_INFO "power reset on\n");
	} else {
		/*gpio_direction_output(gpio_agps_resetn, 0); */
		gpio_set_value(gpio_agps_resetn, 0);
		printk(KERN_INFO "power reset off\n");
	}

	return 0;
}				/* end function gsd4t_control_reset */

EXPORT_SYMBOL(gsd4t_control_reset);

#ifdef CONFIG_GSD4T_USE_PROC_FILE
static int gsd4t_read_proc(char *page, char **start, off_t off,
			   int count, int *eof, void *data_unused)
{
	char *buf = NULL;
	struct info {
		char *des;
		unsigned int gpio;
	};
	struct info info_data[] = {
		{"AP_AGPS_TSYNC", gpio_ap_agps_tsync},
		{"GPS_EN", gpio_gps_en},
		{"AGPS_ONOFF", gpio_agps_onoff},
		{"AGPS_RESETn", gpio_agps_resetn}
	};
	size_t i = 0;

	start = start;		/* to avoid compiler warnings */
	off = off;		/* to avoid compiler warnings */
	count = count;		/* to avoid compiler warnings */

	buf = page;

	for (i = 0; i < sizeof(info_data) / sizeof(struct info); i++) {
		buf += sprintf(buf, "%-15s (%x) - %d\n",
			       info_data[i].des,
			       info_data[i].gpio,
			       gpio_get_value(info_data[i].gpio));
	}

	*eof = 1;

	return (int)(buf - page);
}				/* end function gsd4t_read_proc */
#endif /* CONFIG_GSD4T_USE_PROC_FILE */

module_init(gsd4t_driver_init);
module_exit(gsd4t_driver_exit);

MODULE_AUTHOR("SAMSUNG");
MODULE_DESCRIPTION("gsd4t gps driver");
MODULE_LICENSE("GPL");
