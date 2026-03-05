/*
 * Gadget Driver for Android ACM
 *
 * Copyright (C) 2009 Motorola, Inc.
 * Author:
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

#ifndef __F_ACM_H
#define __F_ACM_H

int acm_function_add(struct usb_composite_dev *cdev,
	struct usb_configuration *c);
#if defined (CONFIG_USB_ANDROID_ADB_UMS_ACM) || defined (CONFIG_USB_ANDROID_ADB_ACM_MODULE) || defined (CONFIG_USB_ANDROID_ADB_UMS_ACM_EEM)
void acm_function_enable(int enable);
#endif

#endif /* __F_ACM_H */
