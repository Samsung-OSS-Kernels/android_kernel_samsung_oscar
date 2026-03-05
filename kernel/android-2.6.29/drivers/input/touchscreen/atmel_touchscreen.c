/*
 * input/touchscreen/omap/omap_ts.c
 *
 * touchscreen input device driver for various TI OMAP boards
 * Copyright (c) 2002 MontaVista Software Inc.
 * Copyright (c) 2004 Texas Instruments, Inc.
 * Cleanup and modularization 2004 by Dirk Behme <dirk.behme@de.bosch.com>
 *
 * Assembled using driver code copyright the companies above.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
 * History:
 * 12/12/2004    Srinath Modified and intergrated code for H2 and H3
 *
 */
#ifdef CONFIG_ARCHER_TARGET_SK // kmj_da17
 #define FEATURE_MOVE_LIMIT //KMJ_db06
// #define TOUCH_DEVICE // KMJ_db06
#define TOUCH_PROC // KMJ_db08
#define FEATURE_2_MORE_MULTI_TOUCH // KMJ_db16
#endif

 #define RESERVED_T0                               0u
#define RESERVED_T1                               1u
#define DEBUG_DELTAS_T2                           2u
#define DEBUG_REFERENCES_T3                       3u
#define DEBUG_SIGNALS_T4                          4u
#define GEN_MESSAGEPROCESSOR_T5                   5u
#define GEN_COMMANDPROCESSOR_T6                   6u
#define GEN_POWERCONFIG_T7                        7u
#define GEN_ACQUISITIONCONFIG_T8                  8u
#define TOUCH_MULTITOUCHSCREEN_T9                 9u
#define TOUCH_SINGLETOUCHSCREEN_T10               10u
#define TOUCH_XSLIDER_T11                         11u
#define TOUCH_YSLIDER_T12                         12u
#define TOUCH_XWHEEL_T13                          13u
#define TOUCH_YWHEEL_T14                          14u
#define TOUCH_KEYARRAY_T15                        15u
#define PROCG_SIGNALFILTER_T16                    16u
#define PROCI_LINEARIZATIONTABLE_T17              17u
#define SPT_COMCONFIG_T18                         18u
#define SPT_GPIOPWM_T19                           19u
#define PROCI_GRIPFACESUPPRESSION_T20             20u
#define RESERVED_T21                              21u
#define PROCG_NOISESUPPRESSION_T22                22u
#define TOUCH_PROXIMITY_T23	                      23u
#define PROCI_ONETOUCHGESTUREPROCESSOR_T24        24u
#define SPT_SELFTEST_T25                          25u
#define DEBUG_CTERANGE_T26                        26u
#define PROCI_TWOTOUCHGESTUREPROCESSOR_T27        27u
#define SPT_CTECONFIG_T28                         28u
#define SPT_GPI_T29                               29u
#define SPT_GATE_T30                              30u
#define TOUCH_KEYSET_T31                          31u
#define TOUCH_XSLIDERSET_T32                      32u


#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/input.h>
#include <linux/init.h>
#include <linux/wait.h>
#include <linux/interrupt.h>
#include <linux/suspend.h>
#include <linux/platform_device.h>
// #include <asm/semaphore.h>
#include <linux/semaphore.h>	// ryun
#include <asm/mach-types.h>

//#include <asm/arch/gpio.h>
//#include <asm/arch/mux.h>
#include <mach/gpio.h>	//ryun
#include <mach/mux.h>	//ryun 
#include <linux/delay.h>
#include <asm/irq.h>
#include <asm/mach/irq.h>
#include <linux/firmware.h>
//#include "dprintk.h"
//#include "message.h"
#include <linux/time.h>

#include <linux/i2c/twl4030.h>	// ryun 20091125 
#include <linux/earlysuspend.h>	// ryun 20200107 for early suspend
#include <mach/omap-pm.h>	// ryun 20200107 for touch boost

#ifdef TOUCH_PROC
#include <linux/proc_fs.h>
#include <linux/uaccess.h>
#endif

#include <linux/wakelock.h>
#include "atmel_touch.h"

#ifdef CONFIG_TOUCHKEY_LOCK
extern unsigned int touchkey_lock_flag;
#endif

extern unsigned char g_version;
extern Atmel_model_type g_model;
extern uint8_t cal_check_flag;//20100208
//#define TEST_TOUCH_KEY_IN_ATMEL

// #define TOUCH_BOOST   1
#define VDD1_OPP6_FREQ         720000000
#define VDD1_OPP5_FREQ         600000000
#define VDD1_OPP4_FREQ         550000000
#define VDD1_OPP3_FREQ         500000000
#define VDD1_OPP1_FREQ         125000000
//modified for samsung customisation -touchscreen 
unsigned short enable_touch_boost;
unsigned int g_firmware_ret;
static ssize_t ts_show(struct kobject *, struct kobj_attribute *, char *);
static ssize_t ts_store(struct kobject *k, struct kobj_attribute *,
			  const char *buf, size_t n);
static ssize_t firmware_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t firmware_store(
		struct device *dev, struct device_attribute *attr,
		const char *buf, size_t size);
static ssize_t firmware_binary_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t firmware_ret_show(struct device *dev, struct device_attribute *attr, char *buf);
//modified for samsung customisation

const unsigned char fw_bin_version = 0x16;
const unsigned char fw_bin_build = 0xAB;

#define __CONFIG_ATMEL__

struct	semaphore	sem_touch_onoff;
struct	semaphore	sem_touch_handler;

#define TOUCHSCREEN_NAME			"touchscreen"
#define DEFAULT_PRESSURE_UP		0
#define DEFAULT_PRESSURE_DOWN		256

static struct touchscreen_t tsp;
//static struct work_struct tsp_work;	//	 ryun
static struct workqueue_struct *tsp_wq;
static int g_touch_onoff_status = 0;
static int g_enable_touchscreen_handler = 0;	// fixed for i2c timeout error.
static unsigned int g_version_read_addr = 0;
//static unsigned short g_position_read_addr = 0;

#define IS_ATMEL	1	// ryun

#define TOUCH_MENU	  KEY_MENU
#define TOUCH_SEARCH  KEY_SEARCH 
#define TOUCH_HOME  KEY_HOME
#define TOUCH_BACK	  KEY_BACK


#ifdef CONFIG_ARCHER_TARGET_SK  // kmj_da17
#define MAX_TOUCH_X_RESOLUTION	480 // 480
#define MAX_TOUCH_Y_RESOLUTION	800 // 800
int atmel_ts_tk_keycode[] =
{ TOUCH_MENU, TOUCH_BACK};
#elif defined (CONFIG_MACH_HALO)
#define MAX_TOUCH_X_RESOLUTION	480 // 480
#define MAX_TOUCH_Y_RESOLUTION	800 // 800
int atmel_ts_tk_keycode[] = {}; // dummy for build
#elif defined(CONFIG_MACH_OSCAR)
#define MAX_TOUCH_X_RESOLUTION	480 // 480
#define MAX_TOUCH_Y_RESOLUTION	800 // 800
int atmel_ts_tk_keycode[] = {}; // dummy for build
#endif

struct touchscreen_t;

struct touchscreen_t {
	struct input_dev * inputdevice;
	struct timer_list ts_timer;
	int touched;
	int irq;
	int irq_type;
	int irq_enabled;
	struct ts_device *dev;
	spinlock_t lock;
	struct early_suspend	early_suspend;// ryun 20200107 for early suspend
	struct work_struct  tsp_work;	// ryun 20100107 
	struct timer_list opp_set_timer;	// ryun 20100107 for touch boost
	struct work_struct constraint_wq;
	int opp_high;	// ryun 20100107 for touch boost	
};

#ifdef CONFIG_HAS_EARLYSUSPEND
void atmel_ts_early_suspend(struct early_suspend *h);
void atmel_ts_late_resume(struct early_suspend *h);
#endif	/* CONFIG_HAS_EARLYSUSPEND */

#ifdef FEATURE_MOVE_LIMIT
int pre_x, pre_y, pre_size;
#endif

#ifdef TOUCH_PROC
int touch_proc_ioctl(struct inode *, struct file *, unsigned int, unsigned long);
int touch_proc_read(char *page, char **start, off_t off,int count, int *eof, void *data);
int touch_proc_write(struct file *file, const char __user *buffer, unsigned long count, void *data);

#define IOCTL_TOUCH_PROC 'T'
enum 
{
        TOUCH_GET_VERSION = _IOR(IOCTL_TOUCH_PROC, 0, char*),
        TOUCH_GET_T_KEY_STATE = _IOR(IOCTL_TOUCH_PROC, 1, int),
        TOUCH_GET_SW_VERSION = _IOR(IOCTL_TOUCH_PROC, 2, char*),
};

const char fw_version[10]="0X16";

struct proc_dir_entry *touch_proc;
struct file_operations touch_proc_fops = 
{
        .ioctl=touch_proc_ioctl,
};
#endif

#ifdef FEATURE_2_MORE_MULTI_TOUCH
// function definition and declaration of variables
void handle_2_more_touch(uint8_t *atmel_msg);

typedef struct
{
	uint8_t id;			/*!< id */
	int8_t status;		/*!< dn=1, up=0, none=-1 */
	int16_t x;			/*!< X */
	int16_t y;			/*!< Y */
	unsigned int size ;		/*!< size */
} report_finger_info_t;

#define MAX_NUM_FINGER	10

static report_finger_info_t fingerInfo[MAX_NUM_FINGER];
#endif

struct wake_lock tsp_firmware_wake_lock;

// [[ ryun 20100113 
typedef struct
{
	int x;
	int y;
	int press;
} dec_input;

static dec_input id2 = {0};
static dec_input id3 = {0};
static dec_input tmp2 = {0};
static dec_input tmp3 = {0};

#ifdef CONFIG_ARCHER_TARGET_SK // kmj_da17
#define REPORT( touch, width, x, y) \
{	input_report_abs(tsp.inputdevice, ABS_MT_TOUCH_MAJOR, touch ); \
	input_report_abs(tsp.inputdevice, ABS_MT_WIDTH_MAJOR, width ); \
	input_report_abs(tsp.inputdevice, ABS_MT_POSITION_X, x); \
	input_report_abs(tsp.inputdevice, ABS_MT_POSITION_Y, y); \
	input_mt_sync(tsp.inputdevice);\
        pre_x = x; pre_y = y; pre_size = width; \
	}
#else
#define REPORT( touch, width, x, y) \
{	input_report_abs(tsp.inputdevice, ABS_MT_TOUCH_MAJOR, touch ); \
	input_report_abs(tsp.inputdevice, ABS_MT_WIDTH_MAJOR, width ); \
	input_report_abs(tsp.inputdevice, ABS_MT_POSITION_X, x); \
	input_report_abs(tsp.inputdevice, ABS_MT_POSITION_Y, y); \
	input_mt_sync(tsp.inputdevice); }
#endif	

// ]] ryun 20100113 

#ifdef ENABLE_NOISE_TEST_MODE
extern ssize_t set_refer0_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_refer1_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_refer2_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_refer3_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_refer4_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_delta0_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_delta1_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_delta2_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_delta3_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t set_delta4_mode_show(struct device *dev, struct device_attribute *attr, char *buf);
extern ssize_t threshold_show(struct device *dev, struct device_attribute *attr, char *buf);

static DEVICE_ATTR(set_refer0, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_refer0_mode_show, NULL);
static DEVICE_ATTR(set_delta0, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_delta0_mode_show, NULL);
static DEVICE_ATTR(set_refer1, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_refer1_mode_show, NULL);
static DEVICE_ATTR(set_delta1, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_delta1_mode_show, NULL);
static DEVICE_ATTR(set_refer2, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_refer2_mode_show, NULL);
static DEVICE_ATTR(set_delta2, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_delta2_mode_show, NULL);
static DEVICE_ATTR(set_refer3, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_refer3_mode_show, NULL);
static DEVICE_ATTR(set_delta3, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_delta3_mode_show, NULL);
static DEVICE_ATTR(set_refer4, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_refer4_mode_show, NULL);
static DEVICE_ATTR(set_delta4, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_delta4_mode_show, NULL);
static DEVICE_ATTR(threshold, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, threshold_show, NULL);
#endif /* ENABLE_NOISE_TEST_MODE */

void read_func_for_only_single_touch(struct work_struct *work);
void read_func_for_multi_touch(struct work_struct *work);
void handle_keyarray(uint8_t * atmel_msg);
void handle_multi_touch(uint8_t *atmel_msg);
void handle_keyarray_of_archer(uint8_t * atmel_msg);
void initialize_multi_touch(void);



void (*atmel_handler_functions[MODEL_TYPE_MAX])(struct work_struct *work) =
{
    read_func_for_only_single_touch, // default handler
    read_func_for_multi_touch,        // ARCHER_KOR_SK
    read_func_for_multi_touch, // OSCAR
    read_func_for_multi_touch,        // HALO	
};

static irqreturn_t touchscreen_handler(int irq, void *dev_id);
void set_touch_irq_gpio_init();
void set_touch_irq_gpio_disable();	// ryun 20091203

//samsung customisation
static struct kobj_attribute touch_boost_attr =
	__ATTR(touch_boost, 0644, ts_show, ts_store);
static struct kobj_attribute firmware_attr =
	__ATTR(firmware, 0666, firmware_show, firmware_store);
static struct kobj_attribute firmware_binary_attr =
	__ATTR(firmware_binary, 0444, firmware_binary_show, NULL);
static struct kobj_attribute firmware_ret_attr =
	__ATTR(firmware_ret, 0444, firmware_ret_show, NULL);

/*------------------------------ for tunning ATmel - start ----------------------------*/
extern  ssize_t set_power_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_power_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_acquisition_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_acquisition_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_touchscreen_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_touchscreen_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_keyarray_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_keyarray_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_grip_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_grip_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_noise_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_noise_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_total_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_total_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);
extern  ssize_t set_write_show(struct device *dev, struct device_attribute *attr, char *buf);
extern  ssize_t set_write_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size);

static DEVICE_ATTR(set_power, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_power_show, set_power_store);
static DEVICE_ATTR(set_acquisition, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_acquisition_show, set_acquisition_store);
static DEVICE_ATTR(set_touchscreen, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_touchscreen_show, set_touchscreen_store);
static DEVICE_ATTR(set_keyarray, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_keyarray_show, set_keyarray_store);
static DEVICE_ATTR(set_grip , S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_grip_show, set_grip_store);
static DEVICE_ATTR(set_noise, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_noise_show, set_noise_store);
static DEVICE_ATTR(set_total, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_total_show, set_total_store);
static DEVICE_ATTR(set_write, S_IRUGO | S_IWUSR | S_IWOTH | S_IXOTH, set_write_show, set_write_store);
/*------------------------------ for tunning ATmel - end ----------------------------*/

extern void restore_acquisition_config(void);
extern void restore_power_config(void);
extern uint8_t calibrate_chip(void);

static unsigned char menu_button = 0;
static unsigned char back_button = 0;

extern uint8_t report_id_to_type(uint8_t report_id, uint8_t *instance);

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

//[[ ryun 20100107 for touch boost
static void tsc_timer_out (unsigned long v)
	{
		schedule_work(&(tsp.constraint_wq));
		return;
	}

void tsc_remove_constraint_handler(struct work_struct *work)
{
		omap_pm_set_min_mpu_freq(&(tsp.dev), VDD1_OPP1_FREQ);
                tsp.opp_high = 0;
}

//]] ryun 20200107 for touch boost

/* ryun 20091125 
struct omap3430_pin_config touch_i2c_gpio_init[] = {
	
	OMAP3430_PAD_CFG("TOUCH I2C SCL", OMAP3430_PAD_I2C_TOUCH_SCL, PAD_MODE0, PAD_INPUT_PU, PAD_OFF_PU, PAD_WAKEUP_NA),
	OMAP3430_PAD_CFG("TOUCH I2C SDA", OMAP3430_PAD_I2C_TOUCH_SDA, PAD_MODE0, PAD_INPUT_PU, PAD_OFF_PU, PAD_WAKEUP_NA),
};

struct omap3430_pin_config touch_irq_gpio_init[] = {
	OMAP3430_PAD_CFG("TOUCH INT",		OMAP3430_PAD_TOUCH_INT, PAD_MODE4, PAD_INPUT_PU, PAD_OFF_PU, PAD_WAKEUP_NA),
};
*/
void set_touch_i2c_gpio_init(void)
{
	printk("[TSP] %s() \n", __FUNCTION__);
/*
	omap3430_pad_set_configs(touch_i2c_gpio_init, ARRAY_SIZE(touch_i2c_gpio_init));

	omap_set_gpio_direction(OMAP_GPIO_TSP_SCL, GPIO_DIR_INPUT);
	omap_set_gpio_direction(OMAP_GPIO_TSP_SDA, GPIO_DIR_INPUT);

//	omap_set_gpio_direction(OMAP_GPIO_TSP_INT, GPIO_DIR_OUTPUT);
//	omap_set_gpio_dataout(OMAP_GPIO_TSP_INT, GPIO_LEVEL_HIGH);
*/
    return;
}

void set_touch_irq_gpio_init(void)
{
	printk("[TSP] %s() \n", __FUNCTION__);

	if (gpio_request(OMAP_GPIO_TSP_INT, "atmel_touch") < 0) {
		printk(KERN_ERR "can't get atmel pen down GPIO\n");
		return;
	}
	gpio_direction_input(OMAP_GPIO_TSP_INT);
//	omap_set_gpio_debounce(OMAP_SYNAPTICS_GPIO, 0);  //  added this to remove the debouncing feature
   // ]] ryun 20091125
	
//	omap3430_pad_set_configs(touch_irq_gpio_init, ARRAY_SIZE(touch_irq_gpio_init));	// ryun
//	omap_set_gpio_direction(OMAP_GPIO_TSP_INT, GPIO_DIR_INPUT);
    return;
}

// [[ ryun 20091203
void set_touch_irq_gpio_disable(void)
{
	printk("[TSP] %s() \n", __FUNCTION__);
	if(g_enable_touchscreen_handler == 1)
	{
		free_irq(tsp.irq, &tsp);
	gpio_free(OMAP_GPIO_TSP_INT);
		g_enable_touchscreen_handler = 0;
	}	
    return;
}
// ]] ryun 20091203

unsigned char get_touch_irq_gpio_value(void)			
{
	//return gpio_get_value(GPIO_TOUCH_IRQ);
	return omap_get_gpio_datain(OMAP_GPIO_TSP_INT);
// ***********************************************************************
// NOTE: HAL function: User adds/ writes to the body of this function
// ***********************************************************************
}

#define U8	__u8
#define  U16 	unsigned short int
#define READ_MEM_OK                 1u


extern unsigned int g_i2c_debugging_enable;
extern U8 read_mem(U16 start, U8 size, U8 *mem);
extern uint16_t message_processor_address;
extern uint8_t max_message_length;
extern uint8_t *atmel_msg;
extern uint8_t QT_Boot(uint8_t qt_force_update);
extern unsigned long simple_strtoul(const char *,char **,unsigned int);
extern unsigned char g_version, g_build, qt60224_notfound_flag;


/* firmware 2009.09.24 CHJ - end 1/2 */


void disable_tsp_irq(void)
{
	printk("[ryun] %s :: tsp.irq=%d",__func__,  tsp.irq);
	disable_irq(tsp.irq);
}

void enable_tsp_irq(void)
{
	printk("[ryun] %s :: tsp.irq=%d",__func__,  tsp.irq);
	enable_irq(tsp.irq);	
}

static ssize_t firmware_show(struct device *dev, struct device_attribute *attr, char *buf)
{	// v1.2 = 18 , v1.4 = 20 , v1.5 = 21
	printk("[TSP] QT602240 Firmware Ver.\n");
	printk("[TSP] version = %x\n", g_version);
	printk("[TSP] Build = %x\n", g_build);
	//	printk("[TSP] version = %d\n", info_block->info_id.version);
	//	sprintf(buf, "QT602240 Firmware Ver. %x\n", info_block->info_id.version);
	sprintf(buf, "QT602240 Firmware Ver. %x \nQT602240 Firmware Build. %x\n", g_version, g_build );

	return sprintf(buf, "%s", buf );
}

static ssize_t firmware_store(
		struct device *dev, struct device_attribute *attr,
		const char *buf, size_t size)
{
	char *after;
	g_firmware_ret = 2;

	unsigned long value = simple_strtoul(buf, &after, 10);	
	printk(KERN_INFO "[TSP] %s\n", __FUNCTION__);

	if ( value == 1 )	// auto update.
	{
		printk("[TSP] Firmware update start!!\n" );
		printk("[TSP] version = 0x%x\n", g_version );

//		if( g_version <= 22 ) 
		if(((g_version != 0x14)&&(g_version <0x16))||((g_version==0x16)&&(g_build==0xaa)))
		{			
			wake_lock(&tsp_firmware_wake_lock);
#ifdef CONFIG_HAS_EARLYSUSPEND
			unregister_early_suspend(&tsp.early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
			g_firmware_ret = QT_Boot(qt60224_notfound_flag);
#ifdef CONFIG_HAS_EARLYSUSPEND
			register_early_suspend(&tsp.early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */
			qt60224_notfound_flag = 0;
			wake_unlock(&tsp_firmware_wake_lock);			
		}	
		else
		{
			g_firmware_ret = 1; 
		}
		printk("[TSP] Firmware result = %d\n", g_firmware_ret );

		return size;
	}
	else
	{
		g_firmware_ret = 0;
		return 0;
	}
}

static ssize_t firmware_binary_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	printk("[TSP] QT602240 Firmware Image Ver.\n");
	sprintf(buf, "QT602240 Firmware Ver. %x \nQT602240 Firmware Build. %x\n", fw_bin_version, fw_bin_build );

	return sprintf(buf, "%s", buf );
}

static ssize_t firmware_ret_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	sprintf(buf, "%d", g_firmware_ret );

	return sprintf(buf, "%s", buf );
}

void initialize_multi_touch(void)
{
        id2.x = 0;
        id2.y = 0;
        id2.press = 0;

        id3.x = 0;
        id3.y = 0;
        id3.press = 0;

        tmp2.x = 0;
        tmp2.y = 0;
        tmp2.press = 0;

        tmp3.x = 0;
        tmp3.y = 0;
        tmp3.press = 0;
        
}

void handle_keyarray_of_archer(uint8_t * atmel_msg)
{
	printk("atmel_msg[2] = 0x%x   ", atmel_msg[2]);
	if( (atmel_msg[2] & 0x1) && (menu_button==0) ) // menu press
	{
		menu_button = 1;
		printk("menu_button is pressed\n");
		input_report_key(tsp.inputdevice, 139, DEFAULT_PRESSURE_DOWN);
        	input_sync(tsp.inputdevice);    		
	}
	else if( (atmel_msg[2] & 0x2) && (back_button==0) ) // back press
	{
		back_button = 1;                
		printk("back_button is pressed\n");                
		input_report_key(tsp.inputdevice, 158, DEFAULT_PRESSURE_DOWN);                
        	input_sync(tsp.inputdevice);    				
	}
	else if( (~atmel_msg[2] & (0x1)) && menu_button==1 ) // menu_release
	{
		menu_button = 0;                
		printk("menu_button is released\n");                                
		input_report_key(tsp.inputdevice, 139, DEFAULT_PRESSURE_UP);     
        	input_sync(tsp.inputdevice);    				
	}
	else if( (~atmel_msg[2] & (0x2)) && back_button==1 ) // menu_release
	{
		back_button = 0;                
		printk("back_button is released\n");                                
		input_report_key(tsp.inputdevice, 158, DEFAULT_PRESSURE_UP); 
        	input_sync(tsp.inputdevice);    				
	}
	else
	{
		menu_button=0; 
		back_button=0;
		printk("Unknow state of touch key\n");
	}

}

void handle_keyarray(uint8_t * atmel_msg)
{

    switch(g_model)
    {
        case ARCHER_KOR_SK:
        {
            handle_keyarray_of_archer(atmel_msg);
        }
        break;
        default:
        {
            printk("[TSP][ERROR] atmel message of key_array was not handled normally\n");
        }
    }
}
#ifdef FEATURE_MOVE_LIMIT
#define MOVE_LIMIT_SQUARE (150*150) // 100*100
#define DISTANCE_SQUARE(X1, Y1, X2, Y2)    (((X2-X1)*(X2-X1))+((Y2-Y1)*(Y2-Y1)))

int pre_x, pre_y, pre_size;

#endif

////ryun 20100208 add
extern void check_chip_calibration(unsigned char one_touch_input_flag);
void handle_multi_touch(uint8_t *atmel_msg)
{
	u16 x=0, y=0;
	unsigned int size ;	// ryun 20100113 
	static int check_flag=0; // ryun 20100113 	
	uint8_t touch_message_flag = 0;// ryun 20100208
	unsigned char one_touch_input_flag=0;
	unsigned char cal_release_number_of_check=0;
    
    
    x = atmel_msg[2];
    x = x << 2;
    x = x | (atmel_msg[4] >> 6);

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV00_EMUL)
    x = MAX_TOUCH_X_RESOLUTION - x;
#endif

    y = atmel_msg[3];
    y = y << 2;
    y = y | ((atmel_msg[4] & 0x6)  >> 2);

    size = atmel_msg[5];


	/* for ID=2 & 3, these are valid inputs. */
	if ((atmel_msg[0]==2)||(atmel_msg[0]==3))
	{
		/* for Single Touch input */
		if((id2.press+id3.press)!= 2)
		{
			/* case.1 - 11000000 -> DETECT & PRESS */
			if( ( atmel_msg[1] & 0xC0 ) == 0xC0  ) 
			{
#ifdef CONFIG_TOUCHKEY_LOCK
				touchkey_lock_flag = 1;
#endif
				touch_message_flag = 1;// ryun 20100208
				
				if (atmel_msg[0] % 2)
					id3.press = 1;   // for ID=3
				else
					id2.press = 1;	 // for ID=2

				if ( (id2.press + id3.press) == 2 )
				{
					if ( atmel_msg[0] % 2)
					{
						REPORT( 1, size, tmp2.x, tmp2.y );
					}  // for ID=3
					else 
					{
						REPORT( 1, size, tmp3.x, tmp3.y );
					}  // for ID=2
					REPORT( 1, size, x, y );

					printk("[TSP] detect one with new detect id=%d, x=%d, y=%d\n", atmel_msg[0] , x, y );

					if (atmel_msg[0] % 2)
					{
						id2.x = tmp2.x;	// for ID=3
						id2.y = tmp2.y;
						id3.x = x;
						id3.y = y;
					}
					else
					{
						id2.x = x; 		// for ID=2
						id2.y = y;
						id3.x = tmp3.x;
						id3.y = tmp3.y;
					}
				}
				else
				{
					one_touch_input_flag = 1;
					REPORT( 1, size, x, y );
					printk("[TSP] one detect - id=%d, x=%d, y=%d\n", atmel_msg[0] , x, y );
				}
			}
			/* case.2 - case 10010000 -> DETECT & MOVE */
#ifdef	FEATURE_MOVE_LIMIT
                        // approve touch event as a move
			else if( ( atmel_msg[1] & 0x90 ) == 0x90)
			{
			        if(  DISTANCE_SQUARE(pre_x, pre_y, x, y) < MOVE_LIMIT_SQUARE )
			        {
        				REPORT( 1, size , x, y);			        
			        }
			        else
			        {
        			        printk("filter incorrect move event px:%d, py:%d, x:%d, y:%d\n", pre_x, pre_y, x, y);
        			        REPORT( 0, pre_size, pre_x, pre_y);
        			        input_sync(tsp.inputdevice);
        			        REPORT( 1, size , x, y);
			        }

			}
#else
			if( ( atmel_msg[1] & 0x90 ) == 0x90 )
			{
				touch_message_flag = 1;
				REPORT( 1, size , x, y);
			}
#endif
			/* case.3 - case 00100000 -> RELEASE */
			else if( ((atmel_msg[1] & 0x20 ) == 0x20))   
			{
#ifdef CONFIG_TOUCHKEY_LOCK
				touchkey_lock_flag = 0;
#endif
				REPORT( 0, 1, x, y );
				printk("[TSP] id=%d, x=%d, y=%d - release\n", atmel_msg[0] , x, y );

				if (atmel_msg[0] % 2)
					id3.press = 0; 	// for ID=3
				else
					id2.press = 0;	// for ID=2
			}

			input_sync(tsp.inputdevice);

			if (atmel_msg[0] % 2)
			{
				tmp3.x = x; 	// for ID=3
				tmp3.y = y;
			}
			else
			{
				tmp2.x = x;		// for ID=2
				tmp2.y = y;
			}
		}
		/* for Two Touch input */
		else if( id2.press && id3.press )
		{
			touch_message_flag = 1;
			if ( atmel_msg[0] % 2 )
			{
				id3.x = x; // for x, ID=3
				id3.y = y; // for y
			}
			else
			{
				id2.x = x; // for x, ID=2
				id2.y = y; // for y
			}

			if( ((atmel_msg[1] & 0x20 ) == 0x20))   // release
			{
				if (atmel_msg[0] % 2)
					id3.press = 0;	// for ID=3
				else
					id2.press = 0;	// for ID=2

				printk("[TSP] two input & one release\n\tid=2, x=%d, y=%d, id=3, x=%d, y=%d release id=%d\n", id2.x, id2.y ,id3.x, id3.y,  atmel_msg[0] );
			}	

			if ( id2.y && id3.y ) // report
			{
				REPORT( id2.press, size, id2.x, id2.y );
				REPORT( id3.press, size, id3.x, id3.y );

				input_sync(tsp.inputdevice);
				//				printk("[TSP] report two real value report ID=%d\n\tid=2, x=%d, y=%d , p=%d, id=3, x=%d, y=%d, p=%d\n", atmel_msg[0] , id2.x, id2.y, id2.press ,id3.x, id3.y, id3.press );

				id2.y = 0;  // clear
				id3.y = 0;
			}
			else if ((atmel_msg[0]==3)  // report one real value and one dummy value
					|| (atmel_msg[0]==2 && check_flag) // id2 is reported twice
					|| ((atmel_msg[1] & 0x20) == 0x20 )) // any one is released
			{
				if( id3.y == 0 )
				{
					REPORT( id2.press , size , id2.x, id2.y);
					REPORT( id3.press , size , tmp3.x, tmp3.y);
					//					printk("[TSP] report one and dummy %d report ID=%d\n\tid=2, x=%d, y=%d, p=%d, id=3, x=%d, y=%d, p=%d\n",__LINE__,atmel_msg[0], id2.x, id2.y, id2.press, tmp3.x, tmp3.y, id3.press );
					//					printk("\tid=2, tmp.x=%d, tmp.y=%d, id=3, tmp.x=%d, tmp.y=%d\n", tmp2.x, tmp2.y, tmp3.x, tmp3.y );
					input_sync(tsp.inputdevice);
					id2.y = 0;  // clear
				}
				else if( id2.y == 0 )
				{
					REPORT( id2.press , size , tmp2.x, tmp2.y);
					REPORT( id3.press , size , id3.x, id3.y);
					//					printk("[TSP] report one and dummy %d report ID=%d\n\tid=2, x=%d, y=%d, p=%d, id=3, x=%d, y=%d, p=%d\n",__LINE__,atmel_msg[0], id2.x, id2.y, id2.press, tmp3.x, tmp3.y, id3.press );
				input_sync(tsp.inputdevice);
					id3.y = 0; // clear
			}
			}
			else if ( atmel_msg[0] == 2 ) // for ID=2
			{
				check_flag=1;
			}

			if ( atmel_msg[0] % 2 ) 
			{
				tmp3.x = x;	 	// for ID=3
				tmp3.y = y;	
				check_flag=0; 
			}
			else
			{
				tmp2.x = x;	   	// for ID=2
				tmp2.y = y;
			}
		}
//		touch_flag = 1;	// ryun 20100113 
	}
	/* case.4 - Palm Touch & Unknow sate */
	else if ( atmel_msg[0] == 14 )
	{
		if((atmel_msg[1]&0x01) == 0x00)   
		{
#ifdef CONFIG_TOUCHKEY_LOCK
			touchkey_lock_flag = 0;
#endif
			printk("[TSP] Palm Touch! - %d <released from palm touch>\n", atmel_msg[1]);	
//			printk("[TSP] Firmware Ver. %x\n", info_block->info_id.version );	
			id2.press=0;  // touch history clear
			id3.press=0;
			REPORT( id2.press, size, id2.x, id2.y );
			REPORT( id3.press, size, id3.x, id3.y );
			input_sync(tsp.inputdevice);
		}
		else
		{
#ifdef CONFIG_TOUCHKEY_LOCK
			touchkey_lock_flag = 1;
#endif
			printk("[TSP] test Palm Touch! - %d <face suppresstion status bit>\n", atmel_msg[1] );	
			touch_message_flag = 1;// ryun 20100208
		}
	}	
	else if ( atmel_msg[0] == 0 )
	{
	printk("[TSP] Error : %d - What happen to TSP chip?\n", __LINE__ );

//		touch_hw_rst( );  // TOUCH HW RESET
//		TSP_set_for_ta_charging( config_set_mode );   // 0 for battery, 1 for TA, 2 for USB
	}

	if(touch_message_flag && (cal_check_flag))
	{
		check_chip_calibration(one_touch_input_flag);
	}
}    


#ifdef FEATURE_2_MORE_MULTI_TOUCH
// function definition
void handle_2_more_touch(uint8_t *atmel_msg)
{
	unsigned long x, y;
	unsigned int press = 3;
	int i;	
	int btn_report=0;	
	static int nPrevID= -1;
	uint8_t id;
	int bChangeUpDn= 0;

	uint8_t touch_message_flag = 0;// ryun 20100208
	unsigned int size=0;	// ryun 20100113 
	
	size = atmel_msg[5];

	id= atmel_msg[0] - 2;

	x = atmel_msg[2];
	x = x << 2;
	x = x | atmel_msg[4] >> 6;

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV00_EMUL)
    x = MAX_TOUCH_X_RESOLUTION - x;
#endif

	y = atmel_msg[3];
	y = y << 2;
	y = y | ((atmel_msg[4] & 0x6)  >> 2);
/* for ID=2 ~ 11, these are valid inputs. */
	if (atmel_msg[0] >=2 && atmel_msg[0]<=11)
	{
	if ( (atmel_msg[1] & 0x80) && (atmel_msg[1] & 0x40) )	// Detect & Press
	{		
		fingerInfo[id].id= id;
		fingerInfo[id].status= 1;
		fingerInfo[id].x= (int16_t)x;
		fingerInfo[id].y= (int16_t)y;
			fingerInfo[id].size= (unsigned int)size;
		bChangeUpDn= 1;
			touch_message_flag = 1;
			printk("[TSP] Finger[%d] Down (%d,%d)!\n", id, fingerInfo[id].x, fingerInfo[id].y );
	}
	else if ( (atmel_msg[1] & 0x80) && (atmel_msg[1] & 0x10) )	// Detect & Move
	{
		fingerInfo[id].x= (int16_t)x;
		fingerInfo[id].y= (int16_t)y;
			fingerInfo[id].size= (unsigned int)size;
		//printk("##### Finger[%d] Move (%d,%d)!\n", id, fingerInfo[id].x, fingerInfo[id].y );
	}
	else if ( (atmel_msg[1] & 0x20 ) )	// Release
	{
		fingerInfo[id].status= 0;
		bChangeUpDn= 1;
		printk("[TSP] Finger[%d] Up (%d,%d)!\n", id, fingerInfo[id].x, fingerInfo[id].y );
	}
	else
	{
		press = 3;
		printk("Unknown state! " );
//		print_msg();
		printk("\n");
	}			
	}
	/* case. - Palm Touch & Unknow sate */
	else if ( atmel_msg[0] == 14 )
	{
		if((atmel_msg[1]&0x01) == 0x00)   
		{ 
			printk("[TSP] Palm Touch! - %d <released from palm touch>\n", atmel_msg[1]);	
//			printk("[TSP] Firmware Ver. %x\n", info_block->info_id.version );	

			// touch history clear
			for ( i= 0; i<MAX_NUM_FINGER; ++i )
			{
				fingerInfo[i].status = -1;
			}

		}
		else
		{
			printk("[TSP] test Palm Touch! - %d <face suppresstion status bit>\n", atmel_msg[1] );	
			touch_message_flag = 1;// ryun 20100208
		}
	}	
	else if ( atmel_msg[0] == 1 )
	{
		printk("[TSP] msg[0] = %d, msg[1] = %d\n", atmel_msg[0], atmel_msg[1] );	

	}
	else if ( atmel_msg[0] == 0 )
	{
	printk("[TSP] Error : %d - What happen to TSP chip?\n", __LINE__ );

//		touch_hw_rst( );  // TOUCH HW RESET
//		TSP_set_for_ta_charging( config_set_mode );   // 0 for battery, 1 for TA, 2 for USB
	}

	if(touch_message_flag && cal_check_flag)
	{
		check_chip_calibration(one_touch_input_flag);
	}

	if ( nPrevID >= id || bChangeUpDn )
	{
//		amplitude= 0;
		for ( i= 0; i<MAX_NUM_FINGER; ++i )
		{
			if ( fingerInfo[i].status == -1 ) continue;

			// fingerInfo[i].status  : 0 Release,  Press (Down or Move)
			REPORT(fingerInfo[i].status, fingerInfo[id].size, fingerInfo[i].x, fingerInfo[i].y);
/*
			input_report_abs(tsp.inputdevice, ABS_MT_POSITION_X, fingerInfo[i].x);
			input_report_abs(tsp.inputdevice, ABS_MT_POSITION_Y, fingerInfo[i].y);
			input_report_abs(tsp.inputdevice, ABS_MT_TOUCH_MAJOR, fingerInfo[i].status);//pressure[i]); // 0 Release,  Press (Down or Move)
			input_report_abs(tsp.inputdevice, ABS_MT_WIDTH_MAJOR, fingerInfo[i].id);		// Size  ID 
			input_mt_sync(tsp.inputdevice);
*/
//			amplitude++;
			//printk("[TSP]%s x=%3d, y=%3d\n",__FUNCTION__, fingerInfo[i].x, fingerInfo[i].y);
			//printk("ID[%d]= %s", fingerInfo[i].id, (fingerInfo[i].status == 0)?"Up ":"" );

			if ( fingerInfo[i].status == 0 ) fingerInfo[i].status= -1;
		}
		input_sync(tsp.inputdevice);
//		printk("\n");
//		printk("##### Multi-Touch Event[%d] Done!\n", amplitude );
	}
	nPrevID= id;
	
}
#endif
void read_func_for_only_single_touch(struct work_struct *work)
{
//	uint8_t ret_val = MESSAGE_READ_FAILED;
	u16 x=0, y=0;
	u16 x480, y800, press;
	int status;
	u8 family_id;
//	PRINT_FUNCTION_ENTER;
	struct touchscreen_t *ts = container_of(work,
					struct touchscreen_t, tsp_work);
	if(enable_touch_boost) //added for touchscreen boost,samsung customisation,enabled in init.rc
	{	
		if (timer_pending(&ts->opp_set_timer))
			del_timer(&ts->opp_set_timer);
		omap_pm_set_min_mpu_freq(&(ts->dev), VDD1_OPP5_FREQ);
		mod_timer(&ts->opp_set_timer, jiffies + (3000 * HZ) / 1000);
	}

	g_i2c_debugging_enable = 0;
	if(read_mem(message_processor_address, max_message_length, atmel_msg) == READ_MEM_OK)
	{
		g_i2c_debugging_enable = 0;
		
		if(atmel_msg[0]<2 || atmel_msg[0]>11)
		{
			g_i2c_debugging_enable = 0;
			printk("[TSP][ERROR] %s() - read fail \n", __FUNCTION__);
			enable_irq(tsp.irq);
			return ; 
		}

		//printk(DCM_INP, "[TSP][REAL]x: 0x%02x, 0x%02x \n", atmel_msg[2], atmel_msg[3]);
		x = atmel_msg[2];
		x = x << 2;
		x = x | (atmel_msg[4] >> 6);

		y = atmel_msg[3];
		y = y << 2;
		y = y | ((atmel_msg[4] & 0x6)  >> 2);

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV00_EMUL)
		x480 = MAX_TOUCH_X_RESOLUTION - x;
#else
		x480 = x;
#endif
		y800 = y;
		if( ((atmel_msg[1] & 0x40) == 0x40  || (atmel_msg[1] & 0x10) == 0x10) && (atmel_msg[1] & 0x20) == 0)
			press = 1;
		else if( (atmel_msg[1] & 0x40) == 0 && (atmel_msg[1] & 0x20) == 0x20)
			press = 0;
		else
		{
			//press = 3;
			//printk("[TSP][WAR] unknow state : 0x%x\n", msg[1]);
			enable_irq(tsp.irq);
			return;
		}

		if(press == 1)
		{
			input_report_abs(tsp.inputdevice, ABS_X, x480);
			input_report_abs(tsp.inputdevice, ABS_Y, y800);
			input_report_key(tsp.inputdevice, BTN_TOUCH, DEFAULT_PRESSURE_DOWN);
			input_report_abs(tsp.inputdevice, ABS_PRESSURE, DEFAULT_PRESSURE_DOWN);
			input_sync(tsp.inputdevice);
			if(en_touch_log)
			{
				printk("[TSP][DOWN] id=%d, x=%d, y=%d, press=%d \n",(int)atmel_msg[0], x480, y800, press);
				en_touch_log = 0;
			}
		}else if(press == 0)
		{
			input_report_key(tsp.inputdevice, BTN_TOUCH, DEFAULT_PRESSURE_UP	);
			input_report_abs(tsp.inputdevice, ABS_PRESSURE, DEFAULT_PRESSURE_UP);
			input_sync(tsp.inputdevice);
			printk("[TSP][UP] id=%d, x=%d, y=%d, press=%d \n",(int)atmel_msg[0], x480, y800, press);
			en_touch_log = 1;
		}
//		ret_val = MESSAGE_READ_OK;
	}else
	{
		g_i2c_debugging_enable = 0;
		printk("[TSP][ERROR] %s() - read fail \n", __FUNCTION__);
	}
//	PRINT_FUNCTION_EXIT;
	enable_irq(tsp.irq);
	return;
}

void read_func_for_multi_touch(struct work_struct *work)
{
//	uint8_t ret_val = MESSAGE_READ_FAILED;
	u16 x=0, y=0;
	u16 x480, y800, press;
	unsigned int size ;	// ryun 20100113 
	static int check_flag=0; // ryun 20100113 
	int status;
	u8 family_id;

	uint8_t object_type, instance;

	

//	PRINT_FUNCTION_ENTER;
	struct touchscreen_t *ts = container_of(work,
					struct touchscreen_t, tsp_work);

	if(enable_touch_boost) //added for touchscreen boost,samsung customisation,enabled in init.rc
	{
		if (timer_pending(&ts->opp_set_timer))
			del_timer(&ts->opp_set_timer);
		omap_pm_set_min_mpu_freq(&(ts->dev), VDD1_OPP6_FREQ);
		mod_timer(&ts->opp_set_timer, jiffies + (500 * HZ) / 1000);
	}


	g_i2c_debugging_enable = 0;
	if(read_mem(message_processor_address, max_message_length, atmel_msg) != READ_MEM_OK)
	{
		g_i2c_debugging_enable = 0;
		printk("[TSP][ERROR] %s() - read fail \n", __FUNCTION__);
		enable_irq(tsp.irq);
		return ;
	}

	object_type = report_id_to_type(atmel_msg[0], &instance);


	switch(object_type)
	{
		case GEN_COMMANDPROCESSOR_T6:
		case PROCI_GRIPFACESUPPRESSION_T20:
		case TOUCH_MULTITOUCHSCREEN_T9:
#ifdef FEATURE_2_MORE_MULTI_TOUCH
                        handle_2_more_touch(atmel_msg);        
#else
			handle_multi_touch(atmel_msg);
#endif			
			break;
		case TOUCH_KEYARRAY_T15:
        handle_keyarray(atmel_msg);
			break;
		case SPT_GPIOPWM_T19:
		case PROCI_ONETOUCHGESTUREPROCESSOR_T24:
		case PROCI_TWOTOUCHGESTUREPROCESSOR_T27:
		case SPT_SELFTEST_T25:
		case SPT_CTECONFIG_T28:
		case PROCG_NOISESUPPRESSION_T22:
		default:
			printk("[TSP] 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x, 0x%x\n", atmel_msg[0], atmel_msg[1],atmel_msg[2], 
				    atmel_msg[3], atmel_msg[4],atmel_msg[5], atmel_msg[6], atmel_msg[7], atmel_msg[8]);
			break;
	};

	//if( atmel_msg[0] == 12 || atmel_msg[0] == 13)
	//{
       // handle_keyarray(atmel_msg);
	//}

	g_i2c_debugging_enable = 0;

      //if( atmel_msg[0] >=2 && atmel_msg[0] <=11 )
      //{
      //    handle_multi_touch(atmel_msg);
      //}    

	enable_irq(tsp.irq);

	return;
}

void atmel_touchscreen_read(struct work_struct *work)
{
    atmel_handler_functions[g_model](work);
}

static irqreturn_t touchscreen_handler(int irq, void *dev_id)
{
//	down_interruptible(&sem_touch_handler);
//	if(g_enable_touchscreen_handler == 0)
//		return IRQ_HANDLED;
//	up(&sem_touch_handler);

//	cancel_delayed_work(&tsp_up_work);	 
	//schedule_work(&tsp_work);
	disable_irq(tsp.irq);
	queue_work(tsp_wq, &tsp.tsp_work);
//	schedule_delayed_work(&tsp_up_work, msecs_to_jiffies(30));


//	printk("[TSP] %s() - end\n", __FUNCTION__);
	return IRQ_HANDLED;
}

extern void atmel_touch_probe(void);
//extern void atmel_touchscreen_read(struct work_struct *work); 

int  enable_irq_handler()
{
	if (tsp.irq != -1)
	{
		tsp.irq = OMAP_GPIO_IRQ(OMAP_GPIO_TSP_INT);	// ryun .. move to board-xxx.c
		tsp.irq_type = IRQF_TRIGGER_LOW; // kmj_da21

		if (request_irq(tsp.irq, touchscreen_handler, tsp.irq_type, TOUCHSCREEN_NAME, &tsp))	
		{
			printk("[TS][ERR] Could not allocate touchscreen IRQ!\n");
			tsp.irq = -1;
			input_free_device(tsp.inputdevice);
			return -EINVAL;
		}else
			{
				printk("[TS] registor touchscreen IRQ!\n");
			}

//		down_interruptible(&sem_touch_handler);
		if(g_enable_touchscreen_handler == 0)
			g_enable_touchscreen_handler = 1;
//		up(&sem_touch_handler);

		tsp.irq_enabled = 1;
	}
	return 0;
}

static int __init touchscreen_probe(struct platform_device *pdev)
{
	int ret;
	int error = -1;
	u8 data[2] = {0,};

	printk("[TS] touchscreen_probe !! \n");
	set_touch_irq_gpio_disable();	// ryun 20091203


	if(IS_ATMEL)
		printk("[TS] atmel touch driver!! \n");
	else
		printk("[TS][ERROR] unknown touch driver!! \n");
	
	memset(&tsp, 0, sizeof(tsp));
	
	tsp.inputdevice = input_allocate_device();

	if (!tsp.inputdevice)
	{
		printk("[TS][ERR] input_allocate_device fail \n");
		return -ENOMEM;
	}

	spin_lock_init(&tsp.lock);

	/* request irq */
	if (tsp.irq != -1)
	{
		tsp.irq = OMAP_GPIO_IRQ(OMAP_GPIO_TSP_INT);
		tsp.irq_type = IRQF_TRIGGER_LOW; // kmj_da21
		tsp.irq_enabled = 1;
	}

    // default and common settings
	tsp.inputdevice->name = TOUCHSCREEN_NAME;
	tsp.inputdevice->evbit[0] = BIT_MASK(EV_KEY) | BIT_MASK(EV_ABS) | BIT_MASK(EV_SYN);	// ryun
	tsp.inputdevice->keybit[BIT_WORD(BTN_TOUCH)] = BIT_MASK(BTN_TOUCH);		// ryun 20091127 
  	tsp.inputdevice->id.bustype = BUS_I2C;
  	tsp.inputdevice->id.vendor  = 0;
  	tsp.inputdevice->id.product =0;
 	tsp.inputdevice->id.version =0;
	
    // model specific settings
    switch(g_model) 
    {
        case ARCHER_KOR_SK:
        {
            tsp.inputdevice->keybit[BIT_WORD(TOUCH_MENU)] |= BIT_MASK(TOUCH_MENU);
            tsp.inputdevice->keybit[BIT_WORD(TOUCH_BACK)] |= BIT_MASK(TOUCH_BACK);
            tsp.inputdevice->keycode = atmel_ts_tk_keycode;       
        	input_set_abs_params(tsp.inputdevice, ABS_MT_POSITION_X, 0, MAX_TOUCH_X_RESOLUTION, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_POSITION_Y, 0, MAX_TOUCH_Y_RESOLUTION, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_WIDTH_MAJOR, 0, 15, 0, 0);            
        }
        break;
        case OSCAR:
        {
        	input_set_abs_params(tsp.inputdevice, ABS_MT_POSITION_X, 0, MAX_TOUCH_X_RESOLUTION, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_POSITION_Y, 0, MAX_TOUCH_Y_RESOLUTION, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_WIDTH_MAJOR, 0, 15, 0, 0);
        }
        break;
        case HALO:
        {
        	input_set_abs_params(tsp.inputdevice, ABS_MT_POSITION_X, 0, MAX_TOUCH_X_RESOLUTION, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_POSITION_Y, 0, MAX_TOUCH_Y_RESOLUTION, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_TOUCH_MAJOR, 0, 255, 0, 0);
        	input_set_abs_params(tsp.inputdevice, ABS_MT_WIDTH_MAJOR, 0, 15, 0, 0);
        }
        break;
    }        

	ret = input_register_device(tsp.inputdevice);
	if (ret) {
	printk(KERN_ERR "atmel_ts_probe: Unable to register %s \
			input device\n", tsp.inputdevice->name);
	}

	tsp_wq = create_singlethread_workqueue("tsp_wq");
#ifdef __CONFIG_ATMEL__
	INIT_WORK(&tsp.tsp_work, atmel_touchscreen_read);
#endif

#ifdef __CONFIG_ATMEL__	
	atmel_touch_probe();		// ryun !!!???
#endif

#ifdef CONFIG_HAS_EARLYSUSPEND
	tsp.early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	tsp.early_suspend.suspend = atmel_ts_early_suspend;
	tsp.early_suspend.resume = atmel_ts_late_resume;
	register_early_suspend(&tsp.early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */

// [[ This will create the touchscreen sysfs entry under the /sys directory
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

	error = sysfs_create_file(ts_kobj,
				  &firmware_attr.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
		}

	error = sysfs_create_file(ts_kobj,
				  &firmware_binary_attr.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
		}

	error = sysfs_create_file(ts_kobj,
				  &firmware_ret_attr.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
		}

	/*------------------------------ for tunning ATmel - start ----------------------------*/
	error = sysfs_create_file(ts_kobj, &dev_attr_set_power.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_acquisition.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_touchscreen.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_keyarray.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_grip.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_noise.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_total.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	error = sysfs_create_file(ts_kobj, &dev_attr_set_write.attr);
	if (error) {
		printk(KERN_ERR "sysfs_create_file failed: %d\n", error);
		return error;
	}
	/*------------------------------ for tunning ATmel - end ----------------------------*/

#ifdef ENABLE_NOISE_TEST_MODE
	struct kobject *qt602240_noise_test;
	qt602240_noise_test = kobject_create_and_add("qt602240_noise_test", NULL);
	if (!qt602240_noise_test) {
		printk("Failed to create sysfs(qt602240_noise_test)!\n");
		return -ENOMEM;
	}

	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_refer0.attr)< 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_refer0.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_delta0.attr) < 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_delta0.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_refer1.attr)< 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_refer1.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_delta1.attr) < 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_delta1.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_refer2.attr)< 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_refer2.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_delta2.attr) < 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_delta2.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_refer3.attr)< 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_refer3.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_delta3.attr) < 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_delta3.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_refer4.attr)< 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_refer4.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_set_delta4.attr) < 0)
		printk("Failed to create device file(%s)!\n", dev_attr_set_delta4.attr.name);
	if (sysfs_create_file(qt602240_noise_test, &dev_attr_threshold.attr) < 0)
		printk("Failed to create device file(%s)!\n", dev_attr_threshold.attr.name);
#endif

#ifdef TOUCH_PROC
	touch_proc = create_proc_entry("touch_proc", S_IFREG | S_IRUGO | S_IWUGO, 0);
	if (touch_proc)
	{
		touch_proc->proc_fops = &touch_proc_fops;
		printk(" succeeded in initializing touch proc file\n");
	}
	else
	{
	        printk(" error occured in initializing touch proc file\n");
	}
#endif



// ]] This will create the touchscreen sysfs entry under the /sys directory
  	init_timer(&tsp.opp_set_timer);
  	tsp.opp_set_timer.data = (unsigned long)&tsp; 
  	tsp.opp_set_timer.function = tsc_timer_out;

	INIT_WORK(&(tsp.constraint_wq), tsc_remove_constraint_handler);

	printk("[TS] success probe() !\n");

	return 0;
}

#ifdef TOUCH_PROC
int touch_proc_ioctl(struct inode *p_node, struct file *p_file, unsigned int cmd, unsigned long arg)
{
        switch(cmd)
        {
                case TOUCH_GET_VERSION :
                {
                        char fv[10];

                        sprintf(fv,"0X%x", g_version);
                        copy_to_user((void*)arg, (const void*)fv, sizeof(fv));
                }
                break;

                case TOUCH_GET_T_KEY_STATE :
                {
                        int key_short = 0;

                        key_short = menu_button || back_button;
                        copy_to_user((void*)arg, (const void*)&key_short, sizeof(int));
                
                }
                break;
                case TOUCH_GET_SW_VERSION :
                {
                        copy_to_user((void*)arg, (const void*)fw_version, sizeof(fw_version));
                }
                break;                
        }
        return 0;
}
#endif
static int touchscreen_remove(struct platform_device *pdev)
{

#ifdef CONFIG_HAS_EARLYSUSPEND
	unregister_early_suspend(&tsp.early_suspend);
#endif	/* CONFIG_HAS_EARLYSUSPEND */

	input_unregister_device(tsp.inputdevice);

	if (tsp.irq != -1)
	{
//		down_interruptible(&sem_touch_handler);
		if(g_enable_touchscreen_handler == 1)
		{
			free_irq(tsp.irq, &tsp);
			g_enable_touchscreen_handler = 0;
		}
//		up(&sem_touch_handler);
	}

	gpio_set_value(OMAP_GPIO_TSP_EN, 0);
	return 0;
}

extern int atmel_suspend(void);
extern int atmel_resume(void);

static int touchscreen_suspend(struct platform_device *pdev, pm_message_t state)
{
	printk("[ATMEL] touchscreen_suspend : touch power off\n");
	disable_irq(tsp.irq);
//	flush_workqueue(tsp_wq);
	atmel_suspend();
	return 0;
}

static int touchscreen_resume(struct platform_device *pdev)
{
	printk("[ATMEL] touchscreen_resume : touch power on\n");
	atmel_resume();
	initialize_multi_touch(); // kmj_DB02
	enable_irq(tsp.irq);
	return 0;
}

static void touchscreen_device_release(struct device *dev)
{
	/* Nothing */
}

static struct platform_driver touchscreen_driver = {
	.probe 		= touchscreen_probe,
	.remove 	= touchscreen_remove,
#ifndef CONFIG_HAS_EARLYSUSPEND		// 20100113 ryun 
	.suspend 	= &touchscreen_suspend,
	.resume 	= &touchscreen_resume,
#endif	
	.driver = {
		.name	= TOUCHSCREEN_NAME,
	},
};

static struct platform_device touchscreen_device = {
	.name 		= TOUCHSCREEN_NAME,
	.id 		= -1,
	.dev = {
		.release 	= touchscreen_device_release,
	},
};

#ifdef CONFIG_HAS_EARLYSUSPEND
void atmel_ts_early_suspend(struct early_suspend *h)
{
//	melfas_ts_suspend(PMSG_SUSPEND);
	touchscreen_suspend(&touchscreen_device, PMSG_SUSPEND);
}

void atmel_ts_late_resume(struct early_suspend *h)
{
//	melfas_ts_resume();
	touchscreen_resume(&touchscreen_device);
}
#endif	/* CONFIG_HAS_EARLYSUSPEND */

static int __init touchscreen_init(void)
{
	int ret;

#ifdef CONFIG_ARCHER_TARGET_SK
    g_model = ARCHER_KOR_SK;
#elif defined (CONFIG_MACH_HALO)
	g_model = HALO;
#elif defined(CONFIG_MACH_OSCAR)
    g_model = OSCAR;
#else
    g_model = DEFAULT_MODEL;
#endif

#if defined(CONFIG_ARCHER_TARGET_SK) || defined(CONFIG_MACH_OSCAR) || defined(CONFIG_MACH_HALO)
        // kmj_cl23.enable_tsp
        if (gpio_is_valid(OMAP_GPIO_TSP_EN)) {
    //      if (gpio_request(OMAP_GPIO_TSP_EN, S3C_GPIO_LAVEL(OMAP_GPIO_TSP_EN))) // ryun 20091218 
            if (gpio_request(OMAP_GPIO_TSP_EN, "touch")<0) // ryun 20091218 
                printk(KERN_ERR "Filed to request OMAP_GPIO_TSP_EN!\n");
            gpio_direction_output(OMAP_GPIO_TSP_EN, 0);
        }
        
        gpio_set_value(OMAP_GPIO_TSP_EN, 1);  // TOUCH EN
        msleep(65);
#endif        
	wake_lock_init(&tsp_firmware_wake_lock, WAKE_LOCK_SUSPEND, "TSP");

	ret = platform_device_register(&touchscreen_device);
	if (ret != 0)
		return -ENODEV;

	ret = platform_driver_register(&touchscreen_driver);
	if (ret != 0) {
		platform_device_unregister(&touchscreen_device);
		return -ENODEV;
	}

	return 0;
}

static void __exit touchscreen_exit(void)
{
	wake_lock_destroy(&tsp_firmware_wake_lock);
	platform_driver_unregister(&touchscreen_driver);
	platform_device_unregister(&touchscreen_device);
}

int touchscreen_get_tsp_int_num(void)
{
        return tsp.irq;
}
module_init(touchscreen_init);
module_exit(touchscreen_exit);

MODULE_LICENSE("GPL");
