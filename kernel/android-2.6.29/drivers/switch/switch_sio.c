/*
 *  drivers/switch/switch_sio.c
 *
 * Copyright (C) 2009 Samsung Electronics Co. Ltd.
 *
 * This software is licensed under the terms of the GNU General Public
 * License version 2, as published by the Free Software Foundation, and
 * may be copied, distributed, and modified under those terms.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
*/

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/gpio.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/ctype.h>
#include <linux/kdev_t.h>
#include <mach/mux.h>
#include <mach/hardware.h>
#if defined(CONFIG_USB_ANDROID_ADB_UMS_ACM) || defined(CONFIG_USB_ANDROID_ADB_UMS_ACM_EEM)
#include <linux/usb/android.h>
#endif


#ifdef CONFIG_FSA9480_MICROUSB
extern void mcirousb_usbpath_change(int usb_path);
#endif


extern struct class *sec_class;
extern void (*sec_set_param_value)(int idx, void *value);
extern void (*sec_get_param_value)(int idx, void *value);

static struct device *sio_switch_dev;

typedef enum
{
	USB_SW_AP,
	USB_SW_CP
} USB_SWITCH_MODE;

typedef enum
{
	UART_SW_AP,
	UART_SW_CP
} UART_SWITCH_MODE;

typedef enum
{
	AP_USB_MODE,
	AP_UART_MODE,
	CP_USB_MODE,
	CP_UART_MODE,
} USB_UART_SW_MODE_TYPE;

/* 1 : PDA, 2 : MODEM */
#define SWITCH_PDA			1
#define SWITCH_MODEM		2

#ifndef GPIO_LEVEL_LOW
#define GPIO_LEVEL_LOW   0
#endif
#ifndef GPIO_LEVEL_HIGH
#define GPIO_LEVEL_HIGH  1
#endif

#define USB_SEL_MASK    (1 << 0)
#define UART_SEL_MASK   (1 << 1)

static int usb_path = SWITCH_PDA;
static int uart_current_owner = SWITCH_MODEM;

static void sio_switch_gpio_init(void)
{
	if (gpio_request(OMAP_GPIO_UART_SEL, "UART_SEL"))
	{
		printk(KERN_ERR "Filed to request OMAP_GPIO_UART_SEL!\n");
	}
	gpio_direction_output(OMAP_GPIO_UART_SEL, GPIO_LEVEL_LOW);

	if (gpio_request(OMAP_GPIO_USB_SEL, "UART_SEL"))
	{
		printk(KERN_ERR "Filed to request OMAP_GPIO_USB_SEL!\n");
	}
	gpio_direction_output(OMAP_GPIO_USB_SEL, GPIO_LEVEL_LOW);
}

static void usb_api_set_usb_switch(USB_SWITCH_MODE usb_switch)
{
	if(usb_switch == USB_SW_CP)
	{
#if defined(CONFIG_USB_ANDROID_ADB_UMS_ACM) || defined(CONFIG_USB_ANDROID_ADB_UMS_ACM_EEM)
		android_usb_set_connected(0);
#endif
		//USB_SEL GPIO Set High => CP USB enable
		gpio_set_value(OMAP_GPIO_USB_SEL, GPIO_LEVEL_HIGH);
#ifdef CONFIG_FSA9480_MICROUSB
		mcirousb_usbpath_change(1);
#endif
		usb_path = SWITCH_PDA;
	}
	else
	{
		//USB_SEL GPIO Set Low => AP USB enable
		gpio_set_value(OMAP_GPIO_USB_SEL, GPIO_LEVEL_LOW);
#ifdef CONFIG_FSA9480_MICROUSB
		mcirousb_usbpath_change(0);
#endif
#if defined(CONFIG_USB_ANDROID_ADB_UMS_ACM) || defined(CONFIG_USB_ANDROID_ADB_UMS_ACM_EEM)
		android_usb_set_connected(1);
#endif
		usb_path = SWITCH_MODEM;
	}
}

static void sio_switch_config(USB_UART_SW_MODE_TYPE sio_mode)
{
	switch (sio_mode)
	{
		case AP_USB_MODE:
			usb_api_set_usb_switch(USB_SW_AP);
			break;
		case CP_USB_MODE:
			usb_api_set_usb_switch(USB_SW_CP);
			break;
		case AP_UART_MODE:
			gpio_set_value(OMAP_GPIO_UART_SEL, GPIO_LEVEL_LOW);
			break;
		case CP_UART_MODE:
			gpio_set_value(OMAP_GPIO_UART_SEL, GPIO_LEVEL_HIGH);
			break;
		default:
			printk("sio_switch_config error");
			break;
	}
}

/* for sysfs control (/sys/class/sec/switch/usb_sel) */
static ssize_t usb_sel_show
(
	struct device *dev,
	struct device_attribute *attr,
	char *buf
)
{
	return snprintf(buf, PAGE_SIZE, "USB Switch : %s\n", (usb_path == SWITCH_PDA) ? "PDA" : "MODEM");
}

static ssize_t usb_sel_store
(
	struct device *dev,
	struct device_attribute *attr,
	const char *buf,
	size_t size
)
{
	int switch_sel = 0;

	if (sec_get_param_value)
	{
		sec_get_param_value(__SWITCH_SEL, &switch_sel);
	}

	if(strncmp(buf, "PDA", 3) == 0 || strncmp(buf, "pda", 3) == 0)
	{
		if(!(switch_sel & USB_SEL_MASK))
		{
			sio_switch_config(AP_USB_MODE);
		}
		usb_path = SWITCH_PDA;
		switch_sel |= USB_SEL_MASK;
		printk("[USB Switch] Path : PDA\n");
	}
	else if(strncmp(buf, "MODEM", 5) == 0 || strncmp(buf, "modem", 5) == 0)
	{
		if(switch_sel & USB_SEL_MASK)
		{
			sio_switch_config(CP_USB_MODE);
		}
		usb_path = SWITCH_MODEM;
		switch_sel &= ~USB_SEL_MASK;
		printk("[USB Switch] Path : MODEM\n");
	}

	if (sec_set_param_value)
	{
		sec_set_param_value(__SWITCH_SEL, &switch_sel);
	}

	return size;
}

/* for sysfs control (/sys/class/sec/switch/uart_sel) */
static ssize_t uart_switch_show
(
	struct device *dev,
	struct device_attribute *attr,
	char *buf
)
{
	if ( uart_current_owner == SWITCH_PDA )
	{
		return snprintf(buf, PAGE_SIZE, "[UART Switch] Current UART owner = PDA\n");	
	}
	else if ( uart_current_owner == SWITCH_MODEM )
	{
		return snprintf(buf, PAGE_SIZE, "[UART Switch] Current UART owner = MODEM\n");
	}

	return 0;
}

static ssize_t uart_switch_store
(
	struct device *dev,
	struct device_attribute *attr,
	const char *buf,
	size_t size
)
{
	int switch_sel = 0;

	if (sec_get_param_value)
	{
		sec_get_param_value(__SWITCH_SEL, &switch_sel);
	}

	if (strncmp(buf, "PDA", 3) == 0 || strncmp(buf, "pda", 3) == 0)
	{
		if(!(switch_sel & UART_SEL_MASK))
		{
			sio_switch_config(AP_UART_MODE);
		}
		uart_current_owner = SWITCH_PDA;
		switch_sel |= UART_SEL_MASK;
		printk("[UART Switch] Path : PDA\n");
	}
	else if (strncmp(buf, "MODEM", 5) == 0 || strncmp(buf, "modem", 5) == 0)
	{
		if(switch_sel & UART_SEL_MASK)
		{
			sio_switch_config(CP_UART_MODE);
		}
		uart_current_owner = SWITCH_MODEM;
		switch_sel &= ~UART_SEL_MASK;
		printk("[UART Switch] Path : MODEM\n");
	}

	if (sec_set_param_value)
	{
		sec_set_param_value(__SWITCH_SEL, &switch_sel);
	}

	return size;
}

/* for sysfs control (/sys/class/sec/switch/usb_link) */
static ssize_t usb_link_store
(
	struct device *dev,
	struct device_attribute *attr,
	const char *buf,
	size_t size
)
{
	ssize_t ret = -EINVAL;
	char    *after;
	unsigned long state = simple_strtoul(buf, &after, 10);
	size_t count = after - buf;

	if (*after && isspace(*after))
		count++;

	if (count == size)
	{
		if (state == 1)
		{
#if defined(CONFIG_USB_ANDROID_ADB_UMS_ACM) || defined(CONFIG_USB_ANDROID_ADB_UMS_ACM_EEM)
			android_usb_set_connected(1);
#endif
			printk("USB link state : active\n");
			ret = count;
		}
		else if (state == 0)
		{
#if defined(CONFIG_USB_ANDROID_ADB_UMS_ACM) || defined(CONFIG_USB_ANDROID_ADB_UMS_ACM_EEM)
			android_usb_set_connected(0);
#endif
			printk("USB link state : inactive\n");
			ret = count;
		}
	}

	return ret;
}

static DEVICE_ATTR(usb_sel, S_IRUGO | S_IWUGO | S_IRUSR | S_IWUSR, usb_sel_show, usb_sel_store);
static DEVICE_ATTR(usb_link, S_IWUGO | S_IWUSR, NULL, usb_link_store);
static DEVICE_ATTR(uart_sel, S_IRUGO | S_IWUGO | S_IRUSR | S_IWUSR, uart_switch_show, uart_switch_store);

static int sio_switch_probe(struct platform_device *pdev)
{
	int ret = 0;
	int switch_sel;

	sio_switch_gpio_init();

	if (sec_get_param_value)
	{
		sec_get_param_value(__SWITCH_SEL, &switch_sel);

		if (switch_sel & USB_SEL_MASK)
			usb_path = SWITCH_PDA;
		else
			usb_path = SWITCH_MODEM;

		if (switch_sel & UART_SEL_MASK)
			uart_current_owner = SWITCH_PDA;
		else
			uart_current_owner = SWITCH_MODEM;
	}

	if (uart_current_owner == SWITCH_PDA)
	{
		sio_switch_config(AP_UART_MODE);
	}
	else if (uart_current_owner == SWITCH_MODEM)
	{
		printk("----------------- Cutting off PDA UART ---------------------\n");
		sio_switch_config(CP_UART_MODE);
	}

	if (usb_path == SWITCH_MODEM)
	{
		sio_switch_config(CP_USB_MODE);
	}

	sio_switch_dev = device_create(sec_class, NULL, MKDEV(0, 0), NULL, "switch");

	if (IS_ERR(sio_switch_dev))
	{
		pr_err("Failed to create device(sio_switch)!\n");
		ret = PTR_ERR(sio_switch_dev);
		return ret;
	}

	if ((ret = device_create_file(sio_switch_dev, &dev_attr_uart_sel)) < 0)
	{
		pr_err("Failed to create device file(%s)!\n", dev_attr_uart_sel.attr.name);
		goto err_uart;
	}

	if ((ret = device_create_file(sio_switch_dev, &dev_attr_usb_sel)) < 0)
	{
		pr_err("Failed to create device file(%s)!\n", dev_attr_usb_sel.attr.name);
		goto err_usb;
	}

	if ((ret = device_create_file(sio_switch_dev, &dev_attr_usb_link)) < 0)
	{
		pr_err("Failed to create device file(%s)!\n", dev_attr_usb_link.attr.name);
		goto err_usb_link;
	}

	printk("[%s]: initialized\n", pdev->name);

	return 0;

err_usb_link:
	device_remove_file(sio_switch_dev, &dev_attr_usb_sel);

err_usb:
	device_remove_file(sio_switch_dev, &dev_attr_uart_sel);

err_uart:
	device_destroy(sio_switch_dev, MKDEV(0, 0));

	return ret;
}

static int __devexit sio_switch_remove(struct platform_device *pdev)
{
	device_remove_file(sio_switch_dev, &dev_attr_uart_sel);
	device_remove_file(sio_switch_dev, &dev_attr_usb_sel);
	device_remove_file(sio_switch_dev, &dev_attr_usb_link);
	device_destroy(sio_switch_dev, MKDEV(0, 0));

	return 0;
}

static struct platform_driver sio_switch_driver = {
	.probe		= sio_switch_probe,
	.remove		= __devexit_p(sio_switch_remove),
	.driver		= {
		.name	= "switch-sio",
	},
};

static int __init sio_switch_init(void)
{
	return platform_driver_register(&sio_switch_driver);
}

static void __exit sio_switch_exit(void)
{
	platform_driver_unregister(&sio_switch_driver);
}

module_init(sio_switch_init);
module_exit(sio_switch_exit);

MODULE_AUTHOR("SAMSUNG ELECTRONICS CO., LTD");
MODULE_DESCRIPTION("SIO Switch driver");
MODULE_LICENSE("GPL");
