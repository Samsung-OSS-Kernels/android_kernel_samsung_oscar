
#ifndef __CM3623_H__
#define __CM3623_H__

#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/i2c.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/device.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/sensors_core.h>
#include <linux/input.h>
#include <linux/earlysuspend.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>

#if 0
        #define DBG(fmt, x... ) printk("%s(%d): " fmt, __FUNCTION__ ,__LINE__, ## x)
        #define ENTER_FUNC()    printk("[%s]:[%s] ENTER\n", DRIVER_NAME, __FUNCTION__);
        #define LEAVE_FUNC()    printk("[%s]:[%s] LEAVE\n", DRIVER_NAME, __FUNCTION__);
#else
        #define DBG(x...)
        #define ENTER_FUNC()
        #define LEAVE_FUNC()
#endif

#define DRIVER_NAME	"CM3623"

/* Definition for command and parameter */
#define I2C_WRITE_CMD	0 	/* for i2c */
#define I2C_READ_CMD	1 	/* for i2c */
#define I2C_DF_NOTIFY	0x01	/* for i2c */

/* Definition for interrupt */
#define IRQ_PS_INT OMAP_GPIO_IRQ(OMAP_GPIO_PS_VOUT)

/* Slave address */
#define TOTAL_COUNT_OF_SLAVE	8
#define ADDR_WRITE_CMD_FOR_ALS	0x20	// Write Command to CM3623
#define ADDR_READ_MSB_FOR_ALS	0x21	// Read MSB 8 bits of CM3623 ambient light data
#define ADDR_READ_LSB_FOR_ALS	0x22	// Read LSB 8 bits of CM3623 ambient light data
#define ADDR_WRITE_CMD_FOR_PS	0xB0	// Write Command to CM3623
#define ADDR_WRITE_THD_FOR_PS	0xB2	// Write Command to CM3623 for Threshold
#define ADDR_READ_FOR_PS	0xB1	// Read 8 bits of CM3623 proximity data
#define ADDR_FOR_INITIALIZATION	0x22	// CM3623 initialization usage
#define ADDR_ALERT_RESPONSE	0x18	// Alert response address

/* power control */
#define POWER_OFF 0
#define POWER_ON  1

/* index for sensor */
#define INDEX_FOR_ALS	0
#define INDEX_FOR_PS	1

/* PS status */
#define PS_DETECTED	0
#define PS_NOT_DETECTED	1

#define ALS_GAIN1		7	// ALS Gain setting for Sensitivity Range Selection.
#define ALS_GAIN0		6
#define ALS_THRESHOLD1		5	// ALS Threshold Window Setting.
#define ALS_THRESHOLD0		4
#define ALS_INTEGRATION_TIME1	3	// ALS Integration Time Setting.
#define ALS_INTEGRATION_TIME0	2
#define ALS_DATA_MODE		1	// ALS Data Mode Setting.
#define ALS_SHUTDOWN_MODE	0	// ALS Shutdown Mode Setting.

#define PS_IR_LED_DUTY_RATIO1	7	// IR LED On/Off Duty Radio Setting
#define PS_IR_LED_DUTY_RAIO0	6
#define PS_INTEGRATION_TIME1	5	// PS Integration Time Setting
#define PS_INTEGRATION_TIME0	4
#define PS_ALS_INT_SETTING	3	// ALS Interruption Setting
#define PS_PS_INT_SETTING	2	// PS Interruption Setting
#define PS_SHUTDOWN_MODE	0

#define PS_NORMAL_OP_WITH_INT	4	// Normal operation mode with INT function.
#define PS_LOGIC_HIGH_LOW_MODE	5	// PS Logic High/Low mode
#define PS_PERSISTENCE		6	// PS persistence protect function.
					// (Persistence function is available when applying function for PS)
					// 0 = three integration cycle (Assert INT 3 integration cycles)
					// 1 = one integration cycle (Assert INT after 1 integration cycle)

typedef int (*power_control_func)(const int);

typedef struct {
#define INDEX_WRITE_CMD_TO_ALS	0
#define INDEX_READ_MSB_FROM_ALS	1
#define INDEX_READ_LSB_FROM_ALS	2
#define INDEX_WRITE_CMD_TO_PS	3
#define INDEX_WRITE_THD_TO_PS	4
#define INDEX_READ_FROM_PS	5
#define INDEX_INITIALIZATION	6
#define INDEX_ALERT_RESPONSE	7
	struct i2c_driver i2c_driver;	// i2c driver for all addresses
	struct i2c_client *i2c_client;

	int power_state[2];

	// reference count
	atomic_t ref_count[2];

	// semaphore
	struct semaphore sem;


	// status
	unsigned long init_status;
	unsigned long status[2];

	// threshhold
	unsigned long threshold[2];
	
	// interval
	unsigned long interval[2];

	// input device
	struct input_dev* input_dev[2];

	// irq
	int irq;
	
	// data from sensor
	unsigned short als_data;
	unsigned char  ps_data;

	// power control function
	power_control_func power_control[2];

	// sensor power status for I/C
	int sensor_power_state;

	struct work_struct work;

	struct sensors_dev sensor_dev[2];
#ifdef CONFIG_HAS_EARLYSUSPEND
	struct early_suspend early_suspend;
#endif
	atomic_t irq_enabled;

#define CM3623_THREAD	0
	unsigned long thread_status;

	pid_t thread_pid;
} CM3623_dev_t;


#endif
