

/* drivers/input/keyboard/cypress_i2c_rmi.c
 *
 * Copyright (C) 2007 Google, Inc.
 * Copyright (C) 2008 Texas Instrument Inc.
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
#include <linux/input.h>
#include <linux/interrupt.h>
#include <linux/platform_device.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/synaptics_i2c_rmi.h>
#include <linux/io.h>
#include <linux/earlysuspend.h>
#include <mach/gpio.h>
#include <mach/mux.h>
#include <mach/resource.h>

#include <mach/resource.h>

#include <linux/i2c/twl4030.h>
#include <mach/omap-pm.h>


#define PENUP_TIMEOUT  50 /* msec */
#define DRIVER_NAME "synaptics-rmi-ts" 
#define LONG(x) ((x)/BITS_PER_LONG)

#define VDD1_OPP6_FREQ         720000000
#define VDD1_OPP5_FREQ         600000000
#define VDD1_OPP4_FREQ         550000000
#define VDD1_OPP3_FREQ         500000000
#define VDD1_OPP1_FREQ         125000000
#define TOUCH_BOOST   1
//modified for samsung customisation -touchscreen 
unsigned short enable_touch_boost;
static ssize_t ts_show(struct kobject *, struct kobj_attribute *, char *);
static ssize_t ts_store(struct kobject *k, struct kobj_attribute *,
			  const char *buf, size_t n);
//modified for samsung customisation
const int touch_en=161;
static struct workqueue_struct *cypress_wq;

struct cypress_ts_data {
	uint16_t addr;
	struct i2c_client *client;
	struct input_dev *input_dev;
	int use_irq;	
	struct work_struct  work;
	uint32_t flags;
	int (*power)(int on);
	struct early_suspend early_suspend;
    struct timer_list penirq_timer; 
    struct timer_list opp_set_timer;
    int pen_down; 
    int opp_high;

};

#ifdef CONFIG_HAS_EARLYSUSPEND
static void cypress_ts_early_suspend(struct early_suspend *h);
static void cypress_ts_late_resume(struct early_suspend *h);
#endif

//samsung customisation
static struct kobj_attribute touch_boost_attr =
	__ATTR(touch_boost, 0644, ts_show, ts_store);

static ssize_t ts_show(struct kobject *kobj, struct kobj_attribute *attr,
			 char *buf)
{
	if (attr == &touch_boost_attr)
		return sprintf(buf, "%hu\n", enable_touch_boost);
	
	else
		return -EINVAL;

}
static ssize_t ts_store(struct kobject *kobj, struct kobj_attribute *attr,
			  const char *buf, size_t n)
{
	unsigned short value;

	if (sscanf(buf, "%hu", &value) != 1) {
		printk(KERN_ERR "ts_store: Invalid value\n");
		return -EINVAL;
	}

	if (attr == &touch_boost_attr) {
		enable_touch_boost = value;
	} 

	 else {
		return -EINVAL;
	}

	return n;
}
//samsung customisation
static inline void tsc_restart_pen_up_timer (struct cypress_ts_data *d)
{
        mod_timer(&d->penirq_timer, jiffies + (PENUP_TIMEOUT * HZ) / 1000);
}

static void tsc_pen_up (unsigned long v)
{
	struct cypress_ts_data *ts = (struct cypress_ts_data *)v;

	{
		input_report_abs(ts->input_dev, ABS_PRESSURE, 0);
		input_report_key(ts->input_dev, BTN_TOUCH,0);
		input_sync(ts->input_dev);
	} 

	return;
}
static void tsc_timer_out (unsigned long v)
	{
		struct cypress_ts_data *ts = (struct cypress_ts_data *)v;
		omap_pm_set_min_mpu_freq(&(ts->client->dev), VDD1_OPP1_FREQ);
		ts->opp_high = 0;
		return;
	}

static void cypress_ts_work_func(struct work_struct *work)
{
	int i;
	int ret;
	struct i2c_msg msg[2];
	uint8_t start_reg;
	uint8_t buf[11];
	int x,y;
	//Added mahesh for multi touch
	int x2,y2;
	uint8_t SYNAPTICS_READ_ADDR =0x14;
	struct cypress_ts_data *ts = container_of(work,
					struct cypress_ts_data, work);
	//added mahesh for multi touch support
	int press = 0;
	int press2 =0;

if(enable_touch_boost) //added for touchscreen boost,samsung customisation,enabled in init.rc
{
if (timer_pending(&ts->opp_set_timer))
			del_timer(&ts->opp_set_timer);
	omap_pm_set_min_mpu_freq(&(ts->client->dev), VDD1_OPP4_FREQ);
	mod_timer(&ts->opp_set_timer, jiffies + (3000 * HZ) / 1000);
}

	msg[0].addr = ts->client->addr;
	msg[0].flags = 0;
	msg[0].len = 1;
	msg[0].buf = &start_reg;
	start_reg = 0x14; //Calculate X and Y Co-ordinates.
	msg[1].addr = ts->client->addr;
	msg[1].flags = I2C_M_RD;
	msg[1].len = sizeof(buf);
	msg[1].buf = buf;
	ret = i2c_transfer(ts->client->adapter, msg, 2);

	if (ret < 0) 
	{
        	   printk(KERN_ERR "Synaptics_ts_work_func: i2c_transfer failed %d\n",ret);
 	   } 
	else 
	{
	press = (buf[0x15-SYNAPTICS_READ_ADDR] & 0x03);
	x = buf[0x16-SYNAPTICS_READ_ADDR];
	x = (x<< 4) | (buf[0x18-SYNAPTICS_READ_ADDR] & 0x0f);
	y = buf[0x17-SYNAPTICS_READ_ADDR];
	y = (y << 4) | (buf[0x18-SYNAPTICS_READ_ADDR]  >> 4);
		
		input_report_abs(ts->input_dev, ABS_X, x);
                input_report_abs(ts->input_dev, ABS_Y, y);
		input_report_abs(ts->input_dev, ABS_PRESSURE,press);
		input_report_abs(ts->input_dev, ABS_TOOL_WIDTH,press);
		input_report_key(ts->input_dev, BTN_TOUCH,press);
		
                
//added mAHesh for finger 2
	press2 = ((buf[0x15-SYNAPTICS_READ_ADDR] & 0x0C)>>2);
	input_report_key(ts->input_dev, BTN_2, press2);

if(press2)

{
	x2 = buf[0x1B-SYNAPTICS_READ_ADDR];
	x2 = (x2<< 4) | (buf[0x1D-SYNAPTICS_READ_ADDR] & 0x0f);
	y2 = buf[0x1C-SYNAPTICS_READ_ADDR];
	y2 = (y2 << 4) | (buf[0x1D-SYNAPTICS_READ_ADDR]  >> 4);

	input_report_abs(ts->input_dev, ABS_HAT0X, x2);//needs to be verified(HAL expects??)
	input_report_abs(ts->input_dev, ABS_HAT0Y, y2);//nneds to be verified(HAL expects??)
		//input_report_abs(ts->input_dev, ABS_PRESSURE,press2);
		//input_report_key(ts->input_dev, BTN_TOUCH,press2);
}

input_sync(ts->input_dev);

	}

    ts->pen_down =1;
    tsc_restart_pen_up_timer(ts);  //AJ

       if (ts->use_irq)
		      enable_irq(ts->client->irq);
     
}


static irqreturn_t cypress_ts_irq_handler(int irq, void *dev_id)
{
	struct cypress_ts_data *ts = dev_id;

	 if (timer_pending(&ts->penirq_timer))
		del_timer(&ts->penirq_timer);
	disable_irq(ts->client->irq);
	queue_work(cypress_wq, &ts->work);
	return IRQ_HANDLED;
}

static int cypress_ts_probe(
	struct i2c_client *client, const struct i2c_device_id *id)
{
	
#if 1

	struct cypress_ts_data *ts;
	uint8_t buf0[4];
	uint8_t buf1[8];
	struct i2c_msg msg[2];
	int ret = 0;		
	struct synaptics_i2c_rmi_platform_data *pdata;
	uint32_t panel_version;	
	int 	err =0;
	int error = -1;
	if (!i2c_check_functionality(client->adapter, I2C_FUNC_I2C)) {
		printk(KERN_ERR "Synaptics_ts_probe: need I2C_FUNC_I2C\n");
		ret = -ENODEV;
		goto err_check_functionality_failed;
	}

	ts = kzalloc(sizeof(*ts), GFP_KERNEL);
	if (ts == NULL) {
		ret = -ENOMEM;
		goto err_alloc_data_failed;
	}
//This will create the touchscreen sysfs entry under the /sys directory

struct kobject *ts_kobj;
ts_kobj = kobject_create_and_add("touchscreen", NULL);
	if (!ts_kobj)
		return -ENOMEM;


error = sysfs_create_file(ts_kobj,
				  &touch_boost_attr.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	INIT_WORK(&ts->work, cypress_ts_work_func);
	ts->client = client;
	init_timer(&ts->penirq_timer);
  	ts->penirq_timer.data = (unsigned long)ts; 
  	ts->penirq_timer.function = tsc_pen_up;

  	//mahesh
  	init_timer(&ts->opp_set_timer);
  	ts->opp_set_timer.data = (unsigned long)ts; 
  	ts->opp_set_timer.function = tsc_timer_out;


	i2c_set_clientdata(client, ts);
	pdata = client->dev.platform_data;
	if (pdata)
		ts->power = pdata->power;
	if (ts->power) {
		ret = ts->power(1);
		if (ret < 0) {
			printk(KERN_ERR "Synaptics_ts_probe power on failed\n");
			goto err_power_failed;
		}
	}



//Added-Hardcoded the X and Y */
ts->input_dev = input_allocate_device();
if (ts->input_dev == NULL) {
	ret = -ENOMEM;
	printk(KERN_ERR "synaptics_ts_probe: Failed to \
			allocate input device\n");
	goto err_input_dev_alloc_failed;
}


  ts->input_dev->name = DRIVER_NAME;
  ts->input_dev->id.bustype = BUS_I2C;
  ts->input_dev->id.vendor  = 0;
  ts->input_dev->id.product =0;
  ts->input_dev->id.version =0;
  ts->input_dev->evbit[0] = BIT_MASK(EV_KEY) | BIT_MASK(EV_ABS);
  ts->input_dev->absbit[LONG(ABS_X)] = BIT(ABS_X);
  ts->input_dev->absbit[LONG(ABS_Y)] = BIT(ABS_Y);
  ts->input_dev->absbit[LONG(ABS_PRESSURE)] = BIT(ABS_PRESSURE);
  ts->input_dev->keybit[BIT_WORD(BTN_TOUCH)] = BIT_MASK(BTN_TOUCH);

  input_set_abs_params(ts->input_dev, ABS_X, 0, 480, 0, 0);
  input_set_abs_params(ts->input_dev, ABS_Y, 0, 800, 0, 0);
  input_set_abs_params(ts->input_dev, ABS_PRESSURE, 0, 1, 0, 0);

  input_set_drvdata(ts->input_dev, ts);


ret = input_register_device(ts->input_dev);
if (ret) {
	printk(KERN_ERR "Synaptics_ts_probe: Unable to register %s \
			input device\n", ts->input_dev->name);
	goto err_input_register_device_failed;
}


if (client->irq) {
#endif /* comment */ 
	ret = request_irq(client->irq, cypress_ts_irq_handler,
				IRQF_TRIGGER_LOW, client->name, ts);
	if (ret == 0)
		ts->use_irq = 1;
	else
		dev_err(&client->dev, "request_irq failed\n");
}
printk(KERN_INFO "synaptics_ts_probe: Start touchscreen %s \
	in %s mode\n", ts->input_dev->name, ts->use_irq ? \
	"interrupt" : "polling");

#ifdef CONFIG_HAS_EARLYSUSPEND
	ts->early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	ts->early_suspend.suspend = cypress_ts_early_suspend;
	ts->early_suspend.resume = cypress_ts_late_resume;
	register_early_suspend(&ts->early_suspend);
#endif

return 0;

err_input_register_device_failed:
input_free_device(ts->input_dev);

err_input_dev_alloc_failed:
err_detect_failed:
err_power_failed:
kfree(ts);
err_alloc_data_failed:
err_check_functionality_failed:
return ret;
}


static int cypress_ts_remove(struct i2c_client *client)
{
struct cypress_ts_data *ts = i2c_get_clientdata(client);
	unregister_early_suspend(&ts->early_suspend);
	if (ts->use_irq)
		free_irq(client->irq, ts);

	input_unregister_device(ts->input_dev);
	kfree(ts);
	return 0;
}

static int cypress_ts_suspend(struct i2c_client *client, pm_message_t mesg)
{
	int ret;
	struct cypress_ts_data *ts = i2c_get_clientdata(client);

	if (ts->use_irq)
		disable_irq(client->irq);

	ret = cancel_work_sync(&ts->work);
	/* if work was pending disable-count is now 2 */
	if (ret && ts->use_irq)
		enable_irq(client->irq);
	/* disable interrupt */
		if (ts->power) {
		ret = ts->power(0);
		if (ret < 0) {
			printk(KERN_ERR "synaptics_ts_resume \
					power off failed\n");
		}
	}
	return 0;
}

static int cypress_ts_resume(struct i2c_client *client)
{
	int ret;
	struct cypress_ts_data *ts = i2c_get_clientdata(client);

	if (ts->power) {
		ret = ts->power(1);
		if (ret < 0) {
			printk(KERN_ERR "synaptics_ts_resume \
					power on failed\n");
		}
	}

	if (ts->use_irq)
		enable_irq(client->irq);


	return 0;
}
#ifdef CONFIG_HAS_EARLYSUSPEND
static void cypress_ts_early_suspend(struct early_suspend *h)
{
	struct cypress_ts_data *ts;
//	printk("\cypress_ts_early_suspend\n ");
	ts = container_of(h, struct cypress_ts_data, early_suspend);
	cypress_ts_suspend(ts->client, PMSG_SUSPEND);
}

static void cypress_ts_late_resume(struct early_suspend *h)
{
	struct cypress_ts_data *ts;
//	printk("\cypress_ts_early_suspend\n ");
	ts = container_of(h, struct cypress_ts_data, early_suspend);
	cypress_ts_resume(ts->client);
}
#endif

static const struct i2c_device_id cypress_ts_id[] = {
	{ DRIVER_NAME, 0 },
	{ }
};

static struct i2c_driver cypress_ts_driver = {
	.probe		= cypress_ts_probe,
	.remove		= cypress_ts_remove,
#ifndef CONFIG_HAS_EARLYSUSPEND
	.suspend	= cypress_ts_suspend,
	.resume		= cypress_ts_resume,
#endif
	.id_table	= cypress_ts_id,
	.driver = {
		.name	= DRIVER_NAME,
	},
};

static int __devinit cypress_ts_init(void)
{

	cypress_wq = create_singlethread_workqueue("cypress_wq");
	if (!cypress_wq)
		return -ENOMEM;
	return i2c_add_driver(&cypress_ts_driver);
}

static void __exit cypress_ts_exit(void)
{
	i2c_del_driver(&cypress_ts_driver);
	if (cypress_wq)
		destroy_workqueue(cypress_wq);
}

module_init(cypress_ts_init);
module_exit(cypress_ts_exit);

MODULE_DESCRIPTION(DRIVER_NAME);
MODULE_LICENSE("GPL");
