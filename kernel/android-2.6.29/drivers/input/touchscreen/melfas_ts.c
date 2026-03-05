/* drivers/input/touchscreen/melfas_ts_i2c_tsi.c
 *
 * Copyright (C) 2007 Google, Inc.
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
#include <linux/hrtimer.h>
#include <linux/platform_device.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/earlysuspend.h>

#include <asm/io.h>
#include <linux/irq.h>
//#include <plat/regs-gpio.h>
//#include <plat/gpio-cfg.h>
#include <mach/hardware.h>

//#include <linux/dprintk.h>

#include <mach/gpio.h>	// ryun 20091218 
#include <linux/i2c/twl4030.h>	// ryun 20091219
#include <mach/mux.h>
#include <mach/control.h>
#include <linux/wakelock.h>

#define MELFAS_I2C_ADDR 0x20 //0x40

#define IRQ_TOUCH_INT OMAP_GPIO_IRQ(OMAP_GPIO_TOUCH_IRQ)
#define GPIO_LEVEL_HIGH	1
#define GPIO_LEVEL_LOW	0
#define DRIVER_NAME "melfas_ts"

#if (CONFIG_HALO_REV >= HALO_REV05)
#define CURRENT_FIRMWARE_VER	0x0E
#elif (CONFIG_HALO_REV == HALO_REV04)
#define CURRENT_FIRMWARE_VER	0x0B
#elif (CONFIG_HALO_REV >= HALO_REV02)
#define CURRENT_FIRMWARE_VER	0x07
#else
#define CURRENT_FIRMWARE_VER	0x03
#endif

// [[ ryun
#define ATEML_TOUCH_DEBUG 1
#if ATEML_TOUCH_DEBUG
#define dprintk( fmt, args...) printk( "[MELFAS] %s: " fmt, __func__ , ## args)	// ryun !!!  ???
static bool en_touch_log = 1;
#else
#define dprintk( fmt, args...) /* */
static bool en_touch_log = 0;
#endif
// ]] ryun

#ifdef CONFIG_CPU_FREQ
//#include <plat/s3c64xx-dvfs.h>
#endif

#ifdef CONFIG_TOUCHKEY_LOCK
unsigned int touchkey_lock_flag = 0;
EXPORT_SYMBOL(touchkey_lock_flag);
#endif

struct melfas_ts_driver {
	struct i2c_client *client;
	struct input_dev *input_dev;
	struct work_struct  work;
	int irq;
	int fw_ver;
	struct early_suspend	early_suspend;
};

struct melfas_ts_driver *melfas_ts = NULL;
static struct i2c_driver melfas_ts_i2c_driver;
struct workqueue_struct *melfas_ts_wq;

#ifdef CONFIG_HAS_EARLYSUSPEND
void melfas_ts_early_suspend(struct early_suspend *h);
void melfas_ts_late_resume(struct early_suspend *h);
#endif	/* CONFIG_HAS_EARLYSUSPEND */

#define TOUCH_HOME	KEY_HOME
#define TOUCH_MENU	KEY_MENU
#define TOUCH_BACK	KEY_BACK

int melfas_ts_tk_keycode[] =
{ TOUCH_MENU, TOUCH_BACK, TOUCH_HOME,};	// ryun 20091219
//{ TOUCH_HOME, TOUCH_MENU, TOUCH_BACK, };	// ryun 20091219

//extern struct class *sec_class;	// ryun 20091218
//struct class *sec_class;	// ryun 20091218
struct device *ts_dev;

struct wake_lock touch_key_firmware_wake_lock;
struct work_struct touch_update_work;
extern int mcsdl_download_binary_data(void);
extern int mcsdl_download_binary_file(void);
static int touchkey_update_status = 0;

#define SET_TOUCH_I2C()				omap_ctrl_writew(OMAP34XX_MUX_MODE0 | OMAP34XX_PIN_INPUT_PULLUP, 0x01C2); \
									omap_ctrl_writew(OMAP34XX_MUX_MODE0 | OMAP34XX_PIN_INPUT_PULLUP, 0x01C4)

#define SET_TOUCH_I2C_TO_GPIO()		omap_ctrl_writew(OMAP34XX_MUX_MODE4 | OMAP34XX_PIN_INPUT_PULLUP, 0x01C2); \
									omap_ctrl_writew(OMAP34XX_MUX_MODE4 | OMAP34XX_PIN_INPUT_PULLUP, 0x01C4)

void init_hw_setting(void);

int read_fw_version()
{
	int ret;
	ret = i2c_smbus_read_byte_data(melfas_ts->client, 0x07);
	if (ret < 0) {
		printk(KERN_ERR "[MELFAS_TS] read_fw_version : i2c_transfer failed\n");
	}
	else {
		printk("[MELFAS_TS] fw ver : %d\n", ret);
	}
	return ret;
}

static ssize_t touch_version_read(struct device *dev, struct device_attribute *attr, char *buf)
{
	int count;
	
	count = sprintf(buf,"%.2X\n", melfas_ts->fw_ver);
	
	return count;
}

static ssize_t touch_binary_version_read(struct device *dev, struct device_attribute *attr, char *buf)
{
	int count;
	
	count = sprintf(buf,"%.2X\n", CURRENT_FIRMWARE_VER);
	
	return count;
}

void  touchkey_update_func(struct work_struct * p)
{
	int retry=10;
	touchkey_update_status = 1;
	printk("%s start\n",__FUNCTION__);
#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
	wake_lock(&touch_key_firmware_wake_lock);
	SET_TOUCH_I2C_TO_GPIO();
	while(retry--)
	{
		if(mcsdl_download_binary_data() == 1)
		{
			touchkey_update_status = 0;
			printk("touchkey_update successed\n");
			SET_TOUCH_I2C();
			melfas_ts->fw_ver=read_fw_version();
#ifdef CONFIG_HAS_EARLYSUSPEND
			register_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
			wake_unlock(&touch_key_firmware_wake_lock);
			return;
		}
	}
	SET_TOUCH_I2C();
	touchkey_update_status = -1;
	printk("touchkey_update failed\n");
#ifdef CONFIG_HAS_EARLYSUSPEND
	register_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
	wake_unlock(&touch_key_firmware_wake_lock);
	return ;
}

void  touchkey_update_func_from_microsd(struct work_struct * p)
{
	int retry=10;
	touchkey_update_status = 1;
	printk("%s start\n",__FUNCTION__);
#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
	wake_lock(&touch_key_firmware_wake_lock);
	SET_TOUCH_I2C_TO_GPIO();
	while(retry--)
	{
		if(mcsdl_download_binary_file() == 1)
		{
			touchkey_update_status = 0;
			printk("touchkey_update successed\n");
			SET_TOUCH_I2C();
			melfas_ts->fw_ver=read_fw_version();
#ifdef CONFIG_HAS_EARLYSUSPEND
			register_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
			wake_unlock(&touch_key_firmware_wake_lock);
			return;
		}
	}
	SET_TOUCH_I2C();
	touchkey_update_status = -1;
	printk("touchkey_update failed\n");
#ifdef CONFIG_HAS_EARLYSUSPEND
	register_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
	wake_unlock(&touch_key_firmware_wake_lock);
	return ;
}

static ssize_t touch_update_write(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	printk("touchkey firmware update \n");
	if(*buf == '1')
	{
		INIT_WORK(&touch_update_work, touchkey_update_func_from_microsd);
		init_hw_setting();
		queue_work(melfas_ts_wq, &touch_update_work);
	}
	else if(melfas_ts->fw_ver >= CURRENT_FIRMWARE_VER) {
		touchkey_update_status = 0;
		printk("touchkey firmware is latest : %.2X\n", melfas_ts->fw_ver);
	}
	else if(*buf == 'S')
	{
		INIT_WORK(&touch_update_work, touchkey_update_func);
		init_hw_setting();
		queue_work(melfas_ts_wq, &touch_update_work);
	}
	return size;
}

static ssize_t touch_update_read(struct device *dev, struct device_attribute *attr, char *buf)
{
	int count;

	printk("touch_update_read: touchkey_update_status %d\n", touchkey_update_status);
	
	if(touchkey_update_status == 0)
	{
		count = sprintf(buf,"PASS\n");
	}
	else if(touchkey_update_status == 1)
	{
		count = sprintf(buf,"Downloading\n");
	}
	else if(touchkey_update_status == -1)
	{
		count = sprintf(buf,"Fail\n");
	}	

	return count;
}

static ssize_t touch_led_control(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)
{
	unsigned char data;
	if(sscanf(buf, "%d\n", &data) == 1) {
		printk("touch_led_control: %d \n", data);
		i2c_master_send(melfas_ts->client, &data, 1);
	}
	else {
		printk("touch_led_control Error\n");
	}
	return size;
}

static DEVICE_ATTR(touch_version, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, touch_version_read, NULL);
static DEVICE_ATTR(touch_binary_version, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, touch_binary_version_read, NULL);
static DEVICE_ATTR(touch_update, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, touch_update_read, touch_update_write);
static DEVICE_ATTR(brightness, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, NULL, touch_led_control);

void melfas_ts_work_func(struct work_struct *work)
#if defined(CONFIG_ARCHER_TARGET_SK) || defined (CONFIG_MACH_HALO)
{
    static unsigned char is_key_pressed = 0; // kmj_cl23.imsi
    static unsigned int pressed_keycode = 0; // kmj_cl23.imsi
	int ret;
	int button;
	unsigned int keycode = 0;
	unsigned int keypress = 0;

	ret = i2c_smbus_read_byte_data(melfas_ts->client, 0x05);
	if (ret < 0)
	{
		printk(KERN_ERR "melfas_ts_work_func: i2c_transfer failed\n");
	} 
	else
	{
#ifdef CONFIG_CPU_FREQ
//		set_dvfs_perf_level();
#endif

		button = ret;

		switch(button) {
            case 0x0:
                break; // kmj_cl24
			case 0x03 :
			printk(KERN_ERR "melfas_ts_work_func: ESD lockup detected\n");
				do {
					printk("melfas_ts_work_func: Trying to H/W reset\n");
					gpio_set_value(OMAP_GPIO_TOUCH_EN, 0);  // TOUCH EN
					msleep(300);
					init_hw_setting();
					ret = i2c_smbus_read_byte_data(melfas_ts->client, 0x08);
				} while(ret != 0x0D);
				enable_irq(melfas_ts->irq);
				printk("melfas_ts_work_func: Recovered successfully from ESD lockup\n");
				return;
//			case 0x01 : 
			case 0x81 :
				keycode = TOUCH_BACK ; break;
//			case 0x02 : 
			case 0x82 :
				keycode = TOUCH_MENU; break;
			default :
				dprintk("[TOUCH_KEY] undefined button: 0x%02x.\n", button);
				enable_irq(melfas_ts->irq);
				return;
		}

		if(is_key_pressed == 0 && button == 0) {
			dprintk("[TOUCH_KEY] unbalanced release occurred\n");
			enable_irq(melfas_ts->irq);
			return;
		}
		else if(is_key_pressed == 1 && button & 0x80) {
			dprintk("[TOUCH_KEY] unbalanced press occurred\n");
			enable_irq(melfas_ts->irq);
			return;
		}

		if(button & 0x80) 
		{
			if( is_key_pressed == 0 )
			{
				is_key_pressed = 1;
				pressed_keycode = keycode;
			}
			keypress = 1;
		}
		else 
		{
			if( is_key_pressed == 1 )
			{
				is_key_pressed = 0;
				keycode = pressed_keycode;
			}
			keypress = 0;
		}
#ifdef CONFIG_TOUCHKEY_LOCK
		if(touchkey_lock_flag && is_key_pressed)
		{
			dprintk("[TOUCH_KEY] LOCKED! keycode: %4d, keypress: %4d\n", keycode, keypress); 
			enable_irq(melfas_ts->irq);
			return;			
		}
#endif
		dprintk("[TOUCH_KEY] keycode: %4d, keypress: %4d\n", keycode, keypress); 
//		dprintk(TSP_KEY," keycode: %4d, keypress: %4d\n", keycode, keypress); 
		input_report_key(melfas_ts->input_dev, keycode, keypress);
		input_sync(melfas_ts->input_dev);
	}
	enable_irq(melfas_ts->irq);
}
#else
{
	int ret;
	struct i2c_msg msg[2];

	struct i2c_msg msg1[2];
	uint8_t buf2[1];
	int button;
	unsigned int keycode, keypress;
    
	uint8_t start_reg;
	uint8_t buf1[8];
	int	x_old, y_old;
	x_old = y_old = 0;

	msg[0].addr = melfas_ts->client->addr;
	msg[0].flags = 0;
	msg[0].len = 1;
	msg[0].buf = &start_reg;
	start_reg = 0x10;
	msg[1].addr = melfas_ts->client->addr;
	msg[1].flags = I2C_M_RD;
	msg[1].len = sizeof(buf1);
	msg[1].buf = buf1;

	ret = i2c_transfer(melfas_ts->client->adapter, msg, 2);

	if (ret < 0) {
		printk(KERN_ERR "melfas_ts_work_func: i2c_transfer failed\n");
	} else {

		int x = buf1[2] | (uint16_t)(buf1[1] & 0x03) << 8; 
		int y = buf1[4] | (uint16_t)(buf1[3] & 0x0f) << 8; 
		int z = buf1[5];
		int finger = buf1[0] & 0x01;
		int width = buf1[6];

#ifdef CONFIG_CPU_FREQ
//			set_dvfs_perf_level();
#endif

		if(buf1[0] & 0xC0) {
			msg1[0].addr = melfas_ts->client->addr;
			msg1[0].flags = 0;
			msg1[0].len = 1;
			msg1[0].buf = &start_reg;
			start_reg = 0x18; //0x25;
			msg1[1].addr = melfas_ts->client->addr;
			msg1[1].flags = I2C_M_RD;
			msg1[1].len = sizeof(buf2);
			msg1[1].buf = buf2;
    
			ret = i2c_transfer(melfas_ts->client->adapter, msg1, 2);

			button = buf2[0]; //key:1 home key:2 menu key:3 back
			switch(button) {
			case 0x01 : 
			case 0x05 :
				keycode = TOUCH_MENU; break;
			case 0x02 : 
			case 0x06 :
				keycode = TOUCH_BACK; break;
			case 0x03 : 
			case 0x0B :
//			case 0x04 : 
//			case 0x0C :
				keycode = TOUCH_BACK; break;
			default :
				dprintk("[TOUCH_KEY] undefined button: 0x%02x.\n", button);
				enable_irq(melfas_ts->irq);
				return;
			}

//			if(!(keycode ==TOUCH_MENU && get_sending_oj_event()))	// ryun 20091218
//			if(!(keycode ==TOUCH_MENU && 0))	// ryun 20091219
			{
				if(button & 0x04) 
					keypress = 0;
				else 
					keypress = 1;
				dprintk("[TOUCH_KEY] keycode: %4d, keypress: %4d\n", keycode, keypress); 
//				dprintk(TSP_KEY," keycode: %4d, keypress: %4d\n", keycode, keypress); 
				input_report_key(melfas_ts->input_dev, keycode, keypress);
			}
		}
		else {

			dprintk("[TOUCH_ABS] x: %4d, y: %4d, z: %4d, finger: %4d, width: %4d\n", x, y, z, finger, width); 
//			dprintk(TSP_ABS," x: %4d, y: %4d, z: %4d, finger: %4d, width: %4d\n", x, y, z, finger, width); 
			if (x) 	input_report_abs(melfas_ts->input_dev, ABS_X, x);
			if (y)	input_report_abs(melfas_ts->input_dev, ABS_Y, y);

			input_report_abs(melfas_ts->input_dev, ABS_PRESSURE, z);
			input_report_abs(melfas_ts->input_dev, ABS_TOOL_WIDTH, width);
			input_report_key(melfas_ts->input_dev, BTN_TOUCH, finger);

		}

		input_sync(melfas_ts->input_dev);
	}
	enable_irq(melfas_ts->irq);
}
#endif
irqreturn_t melfas_ts_irq_handler(int irq, void *dev_id)
{
	disable_irq(melfas_ts->irq);
	queue_work(melfas_ts_wq, &melfas_ts->work);
	return IRQ_HANDLED;
}

static int __devinit melfas_ts_probe(struct platform_device *pdev)
{
	int ret = 0;
	printk("[TSP] melfas_ts_probe() + \n");
	INIT_WORK(&melfas_ts->work, melfas_ts_work_func);

	ret = read_fw_version();
	if (ret < 0) {
		goto err_detect_failed;
	}
	printk(KERN_INFO "melfas_ts_probe: Firmware Version %.2X\n", ret);

	melfas_ts->fw_ver = ret;
	melfas_ts->irq = IRQ_TOUCH_INT;

	ret = i2c_smbus_read_byte_data(melfas_ts->client, 0x08);
	if (ret != 0x0D) {
		printk(KERN_ERR "Manufacture ID is NOT matched!\n");
		if(ret >= 0) {
			ret = -1;
		}
		goto err_detect_failed;
	}
	printk(KERN_INFO "melfas_ts_probe: Manufacture ID %.2X\n", ret);

	melfas_ts->input_dev = input_allocate_device();
	if (melfas_ts->input_dev == NULL) {
		ret = -ENOMEM;
		printk(KERN_ERR "melfas_ts_probe: Failed to allocate input device\n");
		goto err_input_dev_alloc_failed;
	}

	melfas_ts->input_dev->name = DRIVER_NAME; //"melfas_ts";
	
	set_bit(EV_SYN, melfas_ts->input_dev->evbit);
	set_bit(EV_KEY, melfas_ts->input_dev->evbit);
	set_bit(TOUCH_HOME, melfas_ts->input_dev->keybit);
	set_bit(TOUCH_MENU, melfas_ts->input_dev->keybit);
	set_bit(TOUCH_BACK, melfas_ts->input_dev->keybit);

	melfas_ts->input_dev->keycode = melfas_ts_tk_keycode;	

	ret = input_register_device(melfas_ts->input_dev);
	if (ret) {
		printk(KERN_ERR "melfas_ts_probe: Unable to register %s input device\n", melfas_ts->input_dev->name);
		goto err_input_register_device_failed;
	}
	ret = request_irq(melfas_ts->irq, melfas_ts_irq_handler, IRQF_DISABLED, "melfas_ts irq", 0);
	if(ret == 0) {
		printk(KERN_INFO "melfas_ts_probe: Start touchscreen %s \n", melfas_ts->input_dev->name);
	}
	else {
		printk("request_irq failed\n");
	}

#ifdef CONFIG_HAS_EARLYSUSPEND
	melfas_ts->early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	melfas_ts->early_suspend.suspend = melfas_ts_early_suspend;
	melfas_ts->early_suspend.resume = melfas_ts_late_resume;
	register_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */

	return 0;

err_input_register_device_failed:
	input_free_device(melfas_ts->input_dev);

err_input_dev_alloc_failed:
err_detect_failed:
err_check_functionality_failed:
	return ret;
}

static int melfas_ts_remove(struct platform_device *pdev)
{
#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
	free_irq(melfas_ts->irq, 0);
	gpio_set_value(OMAP_GPIO_TOUCH_EN, 0);  // TOUCH EN
	input_unregister_device(melfas_ts->input_dev);
	return 0;
}

static int melfas_ts_shutdown(struct platform_device *pdev)
{
#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&melfas_ts->early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
	free_irq(melfas_ts->irq, 0);
	gpio_set_value(OMAP_GPIO_TOUCH_EN, 0);  // TOUCH EN
	input_unregister_device(melfas_ts->input_dev);
	wake_lock_destroy(&touch_key_firmware_wake_lock);
	i2c_del_driver(&melfas_ts_i2c_driver);
	if (melfas_ts_wq)
		destroy_workqueue(melfas_ts_wq);
	return 0;
}

static int melfas_ts_suspend(struct platform_device *pdev,
                            pm_message_t state)
{
	disable_irq(melfas_ts->irq);
    gpio_set_value(OMAP_GPIO_TOUCH_EN, 0);  // TOUCH EN
    
	return 0;
}

//int melfas_ts_resume(struct i2c_client *client)
static melfas_ts_resume(struct platform_device *pdev)
{
    gpio_set_value(OMAP_GPIO_TOUCH_EN, 1);  // TOUCH EN
	msleep(300);
	enable_irq(melfas_ts->irq);

	return 0;
}

#ifdef CONFIG_HAS_EARLYSUSPEND
void melfas_ts_early_suspend(struct early_suspend *h)
{
	struct melfas_ts_driver *ts;
	ts = container_of(h, struct melfas_ts_driver, early_suspend);
	melfas_ts_suspend(ts->client, PMSG_SUSPEND);
}

void melfas_ts_late_resume(struct early_suspend *h)
{
	struct melfas_ts_driver *ts;
	ts = container_of(h, struct melfas_ts_driver, early_suspend);
	melfas_ts_resume(ts->client);
}
#endif	/* CONFIG_HAS_EARLYSUSPEND */

static int __devinit melfas_ts_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id)
{
        melfas_ts->client = client;
        return 0;
}

static __devexit int melfas_ts_i2c_remove(struct i2c_client *client)
{
        melfas_ts->client = NULL;
        return 0;
}

static const struct i2c_device_id melfas_ts_i2c_id[] = {
        { "melfas_ts", 0 },
        { }
};
MODULE_DEVICE_TABLE(melfas_ts->client, melfas_ts_i2c_id);

static struct i2c_driver melfas_ts_i2c_driver = {
	.driver = {
		.name = "melfas_ts",
		.owner = THIS_MODULE,
	},
	.probe = melfas_ts_i2c_probe,
	.remove = __devexit_p(melfas_ts_i2c_remove),
	.id_table = melfas_ts_i2c_id,
};

void init_hw_setting(void)
{
	set_irq_type(IRQ_TOUCH_INT, IRQ_TYPE_LEVEL_LOW);
	gpio_set_value(OMAP_GPIO_TOUCH_EN, 1);  // TOUCH EN
	msleep(100);
}

static void touchscreen_device_release(struct device *dev)
{
	/* Nothing */
}

static struct platform_device melfas_ts_platform_device = {
	.name 		= DRIVER_NAME,
	.id 		= -1,
	.dev = {
		.release 	= touchscreen_device_release,
	},
};

struct platform_driver melfas_ts_platform_driver =  {
	.probe	= melfas_ts_probe,
	.remove = __devexit_p(melfas_ts_remove),
	.shutdown = melfas_ts_shutdown,
#ifndef CONFIG_HAS_EARLYSUSPEND
    	.suspend    = &melfas_ts_suspend,
    	.resume     = &melfas_ts_resume,
#endif
	.driver = {
		.name = DRIVER_NAME,
//		.owner	= THIS_MODULE,
	},
};


static int __init melfas_ts_init(void)
{
	int ret;

	struct kobject *melfas_ts_kobj;
	melfas_ts_kobj = kobject_create_and_add("melfas_ts", NULL);
	if (!melfas_ts_kobj)
		return -ENOMEM;

	ret = sysfs_create_file(melfas_ts_kobj,
				  &dev_attr_touch_version.attr);
	if (ret) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", ret);
		return ret;
		}

	ret = sysfs_create_file(melfas_ts_kobj,
				  &dev_attr_touch_binary_version.attr);
	if (ret) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", ret);
		return ret;
		}

	ret = sysfs_create_file(melfas_ts_kobj,
				  &dev_attr_touch_update.attr);
	if (ret) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", ret);
		return ret;
		}

	ret = sysfs_create_file(melfas_ts_kobj,
				  &dev_attr_brightness.attr);
	if (ret) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", ret);
		return ret;
		}

	melfas_ts = kzalloc(sizeof(struct melfas_ts_driver), GFP_KERNEL);
	if(melfas_ts == NULL) {
		printk("[TSP] [%s], (melfas_ts == NULL)\n", __func__);
		return -ENOMEM;
	}

	wake_lock_init(&touch_key_firmware_wake_lock, WAKE_LOCK_SUSPEND, "TOUCH_KEY");

	init_hw_setting();

	ret = i2c_add_driver(&melfas_ts_i2c_driver);
	if(ret) printk("[%s], i2c_add_driver failed...(%d)\n", __func__, ret);
	printk("[TSP] [%s], melfas_ts->client =%s \n", __func__, melfas_ts->client ? "NOT NULL" : "NULL");
	if(!melfas_ts->client) {
		printk("###################################################\n");
		printk("##                                               ##\n");
		printk("##    WARNING! TOUCHSCREEN DRIVER CAN'T WORK.    ##\n");
		printk("##    PLEASE CHECK YOUR TOUCHSCREEN CONNECTOR!   ##\n");
		printk("##                                               ##\n");
		printk("###################################################\n");
		i2c_del_driver(&melfas_ts_i2c_driver);
		return 0;
	}
	melfas_ts_wq = create_singlethread_workqueue("melfas_ts_wq");
	if (!melfas_ts_wq)
		return -ENOMEM;
	ret = platform_device_register(&melfas_ts_platform_device);
	if (ret != 0)
		return -ENODEV;

	ret = platform_driver_register(&melfas_ts_platform_driver);
	if (ret != 0) {
		platform_device_unregister(&melfas_ts_platform_device);
		return -ENODEV;
	}
	return ret;

}

void __exit melfas_ts_exit(void)
{
	wake_lock_destroy(&touch_key_firmware_wake_lock);
	i2c_del_driver(&melfas_ts_i2c_driver);
	if (melfas_ts_wq)
		destroy_workqueue(melfas_ts_wq);
}
module_init(melfas_ts_init);
module_exit(melfas_ts_exit);

MODULE_DESCRIPTION("Melfas Touchscreen Driver");
MODULE_LICENSE("GPL");

