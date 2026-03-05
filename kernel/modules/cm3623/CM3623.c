
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/i2c.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/device.h>
#include <linux/delay.h>
#include <linux/slab.h>
#include <linux/poll.h>
#include <linux/miscdevice.h>
#include <linux/platform_device.h>
#include <linux/leds.h>
#include <linux/earlysuspend.h>
#include <linux/gpio.h>

#include <mach/mux.h>
#include <mach/hardware.h>
#include <mach/gpio.h>

#include <linux/input.h>
#include <linux/workqueue.h>

#include "sysfs.h"
#include "CM3623.h"

//#define CM3623_USE_INTERRUPT
//#define CM3623_PS_TEST_MODE

#define DEFAULT_POLLING_INTERVAL	500

// extern functions
extern int CM3623_sensor_power_on(void);
extern int CM3623_sensor_power_off(void);
extern int CM3623_power_init(void);
extern void CM3623_power_exit(void);

// extern function from LCD driver
#if defined(CONFIG_MACH_HALO) && defined(CONFIG_PANEL_AMS353)
typedef void (*notification_handler)(const int);
extern int ams353_add_power_state_monitor(notification_handler);
extern void ams353_remove_power_state_monitor(notification_handler);
#endif

// function declaration
/* prototype for i2c functions */
static int CM3623_i2c_read(int address, char rxData[]);
static int CM3623_i2c_write(int address, char txData[]);
static int CM3623_i2c_init(void);

/* interrupt handler */
static irqreturn_t CM3623_irq_handler(int irq, void* dev_id);

#ifdef CONFIG_HAS_EARLYSUSPEND
/* early suspend/resume handler */
static void CM3623_early_suspend(struct early_suspend* handler);
static void CM3623_early_resume(struct early_suspend* handler);
#endif

/* suspend/resume handler */
static int __devinit CM3623_probe(struct platform_device *pdev);
static int __devexit CM3623_remove(struct platform_device *pdev);
static int CM3623_suspend(struct platform_device *pdev, pm_message_t state);
static int CM3623_resume(struct platform_device *pdev);

static void CM3623_init_hw(void);

/* late interrupt handler */
static void CM3623_int_handler(struct work_struct* work);

/* init & release */
static int __init CM3623_driver_init(void);
static void __exit CM3623_driver_exit(void);

/* power control */
static int lightsensor_power_control(const int);
static int proximity_power_control(const int);

/* file operations for ALS */
static int CM3623_light_sensor_open(struct inode *, struct file *);
static int CM3623_light_sensor_release (struct inode *, struct file *);
static int CM3623_light_sensor_ioctl(struct inode *, struct file *, unsigned int,  unsigned long);
static ssize_t CM3623_light_sensor_read(struct file *filp, char *buf, size_t count, loff_t *ofs);
static unsigned int CM3623_light_sensor_poll(struct file *filp, struct poll_table_struct *pwait);

/* file operations for PS */
static int CM3623_proximity_open (struct inode *, struct file *);
static int CM3623_proximity_release (struct inode *, struct file *);
static int CM3623_proximity_ioctl(struct inode *, struct file *, unsigned int,  unsigned long);
static ssize_t CM3623_proximity_read(struct file *filp, char *buf, size_t count, loff_t *ofs);
static unsigned int CM3623_proximity_poll(struct file *filp, struct poll_table_struct *pwait);

static int CM3623_i2c_attach_adapter(struct i2c_adapter *adapter);
static int CM3623_i2c_detach_client(struct i2c_client *client);

static void CM3623_read_from_lightsensor(void);
static void CM3623_read_from_proximity(void);
static void CM3623_power_on(void);

/* fucntions for thread */
static int CM3623_thread(void *arg);
static int CM3623_start_thread(void);
static int CM3623_stop_thread(void);

/* wait queue for thread */
static DECLARE_WAIT_QUEUE_HEAD(CM3623_wait_queue);

static struct file_operations CM3623_light_sensor_fops =
{
	.owner = THIS_MODULE,
	.open  = CM3623_light_sensor_open,
	.read  = CM3623_light_sensor_read,
	.poll  = CM3623_light_sensor_poll,
	.ioctl = CM3623_light_sensor_ioctl,
	.release = CM3623_light_sensor_release,
};

static struct file_operations CM3623_proximity_fops =
{
	.owner = THIS_MODULE,
	.open  = CM3623_proximity_open,
	.read  = CM3623_proximity_read,
	.poll  = CM3623_proximity_poll,
	.ioctl = CM3623_proximity_ioctl,
	.release = CM3623_proximity_release,
};

CM3623_dev_t CM3623_dev = {
	.i2c_driver = {
		.driver = {
			.name = "cm3623_i2c_driver",
			.owner = THIS_MODULE,
		},
		.attach_adapter = &CM3623_i2c_attach_adapter,
		.detach_client = &CM3623_i2c_detach_client,
	},

	.power_state[INDEX_FOR_ALS] = POWER_OFF,
	.power_state[INDEX_FOR_PS]  = POWER_OFF,
	.sensor_power_state 	    = POWER_OFF,
	.threshold[INDEX_FOR_ALS] = 3,
	.threshold[INDEX_FOR_PS]  = 3,
	
	.interval[INDEX_FOR_PS] = DEFAULT_POLLING_INTERVAL,
	.interval[INDEX_FOR_ALS]= DEFAULT_POLLING_INTERVAL,

	.irq = OMAP_GPIO_IRQ(OMAP_GPIO_PS_VOUT),

	.power_control[INDEX_FOR_ALS] = lightsensor_power_control,
	.power_control[INDEX_FOR_PS]  = proximity_power_control,
	.sensor_dev[INDEX_FOR_ALS] = {
		.minor = 0,
		.fops = &CM3623_light_sensor_fops,
#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
		.name = "light_sensor",
#endif
	},
	.sensor_dev[INDEX_FOR_PS] = {
		.minor = 0,
		.fops = &CM3623_proximity_fops,
#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
		.name = "proximity_sensor",
#endif
	},
	.irq_enabled = ATOMIC_INIT(0),
};

static int CM3623_thread(void *arg)
{
	int wait_ms = CM3623_dev.interval[INDEX_FOR_PS];
	
	DEFINE_WAIT(wait);
	
	ENTER_FUNC();
	
	printk("CM3623: %s: interval[%d], threshold[%lu]\n", __func__, wait_ms, CM3623_dev.threshold[INDEX_FOR_PS]);

	daemonize("CM3623 thread");

	while(1)
	{
		// stop thread
		if(!test_bit(CM3623_THREAD, &(CM3623_dev.thread_status)))
			break;
		
		// check power state
		if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_OFF 
#if defined(CM3623_PS_TEST_MODE)
		   && CM3623_dev.power_state[INDEX_FOR_PS] == POWER_OFF
#endif
		  )
			break;

		wait_ms = CM3623_dev.interval[INDEX_FOR_PS];

		prepare_to_wait(&CM3623_wait_queue, &wait, TASK_INTERRUPTIBLE);
		schedule_timeout(msecs_to_jiffies(wait_ms));
		finish_wait(&CM3623_wait_queue, &wait);

#if defined(CM3623_PS_TEST_MODE)		
		if(CM3623_dev.power_state[INDEX_FOR_PS] == POWER_ON)
			CM3623_read_from_proximity();
#endif

		if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_ON)
			CM3623_read_from_lightsensor();

	}

	clear_bit(CM3623_THREAD, &(CM3623_dev.thread_status));

	return 0;

	LEAVE_FUNC();
}

static int CM3623_start_thread()
{
	ENTER_FUNC();

	if(down_trylock(&(CM3623_dev.sem)))
	{
		printk(KERN_ERR "[CM3623][%s] down_trylock failed\n", __func__);
		return -1;
	}

	if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_OFF 
#if defined(CM3623_PS_TEST_MODE)
	   && CM3623_dev.power_state[INDEX_FOR_PS] == POWER_OFF
#endif
	   )
	{
		printk("[CM3623][%s] all sensor were power off\n", __func__);
		up(&(CM3623_dev.sem));
		return -1;
	}

	if(!test_bit(CM3623_THREAD, &CM3623_dev.thread_status))
	{
		set_bit(CM3623_THREAD, &CM3623_dev.thread_status);

		CM3623_dev.thread_pid = kernel_thread(CM3623_thread, &CM3623_dev.thread_pid, 0);
		if(CM3623_dev.thread_pid < 0)
		{
			printk(KERN_ERR "[CM3623][%s] start kernel thread failed]n", __func__);
			clear_bit(CM3623_THREAD, &(CM3623_dev.thread_status));
			up(&(CM3623_dev.sem));
			return -1;
		}
	}
	
	up(&(CM3623_dev.sem));
	
	DBG("[CM3623][%s] reference count: [%d] [%d]\n", __func__, atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_PS])),
							 atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_ALS])));
	LEAVE_FUNC();

	return 0;
}

static int CM3623_stop_thread()
{
	ENTER_FUNC();
	
	if(down_trylock(&CM3623_dev.sem))
	{
		printk(KERN_ERR "[CM3623]:[%s] down_trylock failed\n", __func__);
		return -1;
	}

	if(!atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_ALS])) 
#if defined(CM3623_PS_TEST_MODE)
	   && !atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_PS]))
#endif
	  )
	{
		printk("[CM3623]:[%s] Terminate thread!\n", __func__);
		clear_bit(CM3623_THREAD, &(CM3623_dev.thread_status));
	}

	up(&(CM3623_dev.sem));

	DBG("[CM3623][%s] reference count: [%d] [%d]\n", __func__, atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_PS])),
							 atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_ALS])));
	LEAVE_FUNC();

	return 0;
}

/* file operations for ALS */
static int CM3623_light_sensor_open(struct inode *inode, struct file *filp)
{
	return 0;
}

static int CM3623_light_sensor_release (struct inode *inode, struct file *filp)
{
	return 0;
}

static int CM3623_light_sensor_ioctl(struct inode *inode, struct file *filp, unsigned int cmd,  unsigned long arg)
{
	return 0;
}

static ssize_t CM3623_light_sensor_read(struct file *filp, char *buf, size_t count, loff_t *ofs)
{
	return 0;
}

static unsigned int CM3623_light_sensor_poll(struct file *filp, struct poll_table_struct *pwait)
{
	return 0;
}


/* file operations for PS */
static int CM3623_proximity_open (struct inode *inode, struct file *filp)
{
	return 0;
}

static int CM3623_proximity_release (struct inode *inode, struct file *filp)
{
	return 0;
}

static int CM3623_proximity_ioctl(struct inode *inode, struct file *file, unsigned int cmd,  unsigned long arg)
{
	return 0;
}

static ssize_t CM3623_proximity_read(struct file *filp, char *buf, size_t count, loff_t *ofs)
{
	return 0;
}

static unsigned int CM3623_proximity_poll(struct file *filp, struct poll_table_struct *pwait)
{
	return 0;
}


static int lightsensor_power_control(const int onoff)
{
	char buffer[2];

	DBG("[CM3623][%s] ENTER(%d)\n", __func__, onoff);

	if(onoff == POWER_ON)
	{
		CM3623_power_on();

		// set ALS status
		set_bit(ALS_DATA_MODE, &(CM3623_dev.status[INDEX_FOR_ALS]));
		set_bit(ALS_THRESHOLD0, &(CM3623_dev.status[INDEX_FOR_ALS]));
		set_bit(ALS_GAIN0, &(CM3623_dev.status[INDEX_FOR_ALS]));
		set_bit(ALS_GAIN1, &(CM3623_dev.status[INDEX_FOR_ALS]));

		// set PS status
#if defined(CM3623_USE_INTERRUPT)
		set_bit(PS_ALS_INT_SETTING, &(CM3623_dev.status[INDEX_FOR_PS]));
#endif

		// write command
		buffer[0] = CM3623_dev.status[INDEX_FOR_ALS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_CMD_FOR_ALS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for ALS to power on failed!\n", __func__);
			return -1;
		}

		// write threshold
		buffer[0] = CM3623_dev.threshold[INDEX_FOR_PS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_THD_FOR_PS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for THD to power on failed!\n", __func__);
			return -1;
		}
		
		buffer[0] = CM3623_dev.status[INDEX_FOR_PS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_CMD_FOR_PS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for PS to power on failed!\n", __func__);
			return -1;
		}
		
		msleep(5);
		
		// read to save the initial status
		CM3623_read_from_lightsensor();
		
#if defined(CM3623_USE_INTERRUPT)
		if(!atomic_read(&(CM3623_dev.irq_enabled)))
		{
			enable_irq(CM3623_dev.irq);
		}
		atomic_inc(&(CM3623_dev.irq_enabled));
#else
		if(!CM3623_start_thread())
			atomic_inc(&(CM3623_dev.ref_count[INDEX_FOR_ALS]));
		else
			return -1;
#endif
	}
	else
	{
#if defined(CM3623_USE_INTERRUPT)
		// disable irq first
		atomic_dec(&(CM3623_dev.irq_enabled));
		if(!atomic_read(&(CM3623_dev.irq_enabled)))
		{
			disable_irq(CM3623_dev.irq);
		}
		// clear interrupt flag
		clear_bit(PS_ALS_INT_SETTING, &(CM3623_dev.status[INDEX_FOR_PS]));
#else
		// decrease reference count
		if(atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_ALS])))
			atomic_dec(&(CM3623_dev.ref_count[INDEX_FOR_ALS]));
		
		// stop thread
		CM3623_stop_thread();
#endif
		// write command
		buffer[0] = CM3623_dev.status[INDEX_FOR_PS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_CMD_FOR_PS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for ALS to power off failed!\n", __func__);
			return -1;
		}
	}
	
	LEAVE_FUNC();
	return 0;
}

static int proximity_power_control(const int onoff)
{
	char buffer[2];

	DBG("[CM3623][%s] ENTER(%d)\n", __func__, onoff);

	if(onoff == POWER_ON)
	{
		CM3623_power_on();

		// Set ALS Data Mode to WORD mode
		set_bit(ALS_DATA_MODE, &(CM3623_dev.status[INDEX_FOR_ALS]));

		// set PS command register
#if !defined(CM3623_PS_TEST_MODE)
		set_bit(PS_PS_INT_SETTING, &(CM3623_dev.status[INDEX_FOR_PS]));
#endif
		
		// write command
		buffer[0] = CM3623_dev.status[INDEX_FOR_ALS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_CMD_FOR_ALS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for ALS to power on failed!\n", __func__);
			return -1;
		}

		// write threshold
		buffer[0] = CM3623_dev.threshold[INDEX_FOR_PS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_THD_FOR_PS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for THD to power on failed!\n", __func__);
			return -1;
		}
		
		buffer[0] = CM3623_dev.status[INDEX_FOR_PS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_CMD_FOR_PS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for PS to power on failed!\n", __func__);
			return -1;
		}
		
		// read to save the initial status
		CM3623_read_from_proximity();

#if !defined(CM3623_PS_TEST_MODE)
		if(!atomic_read(&(CM3623_dev.irq_enabled)))
		{
			enable_irq(CM3623_dev.irq);
		}
		atomic_inc(&(CM3623_dev.irq_enabled));
#else
		if(!CM3623_start_thread())
			atomic_inc(&(CM3623_dev.ref_count[INDEX_FOR_PS]));
		else
			return -1;
#endif
	}
	else	// power off PS
	{
#if !defined(CM3623_PS_TEST_MODE)
		// disable irq first
		atomic_dec(&(CM3623_dev.irq_enabled));
		if(!atomic_read(&(CM3623_dev.irq_enabled)))
		{
			disable_irq(CM3623_dev.irq);
		}

		// clear interrupt flag
		clear_bit(PS_PS_INT_SETTING, &(CM3623_dev.status[INDEX_FOR_PS]));
#else
		if(atomic_read(&(CM3623_dev.ref_count[INDEX_FOR_PS])))
			atomic_dec(&(CM3623_dev.ref_count[INDEX_FOR_PS]));

		CM3623_stop_thread();
#endif
		// write command
		buffer[0] = CM3623_dev.status[INDEX_FOR_PS] & 0xFF;
		if(CM3623_i2c_write(ADDR_WRITE_CMD_FOR_PS, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write for PS to power off failed!\n", __func__);
		}

	}
	
	LEAVE_FUNC();

	return 0;
}

static int CM3623_i2c_probe_client(struct i2c_adapter *adapter, int address, int kind)
{
	struct i2c_client *new_client;
	
	ENTER_FUNC();

	if ( !i2c_check_functionality(adapter,I2C_FUNC_SMBUS_BYTE_DATA) ) {
		printk("byte op is not permited.\n");
                return -1;
        }

        new_client = kzalloc(sizeof(struct i2c_client), GFP_KERNEL );

        if ( !new_client )      {
                return -ENOMEM;
        }

        new_client->addr = address;
        new_client->adapter = adapter;
        new_client->driver = &(CM3623_dev.i2c_driver);
        
        CM3623_dev.i2c_client = new_client;
        
	strlcpy(new_client->name, "cm3623_i2c_driver", I2C_NAME_SIZE);
	
	LEAVE_FUNC();

	return 0;
}

static int CM3623_i2c_attach_adapter(struct i2c_adapter *adapter)
{
	int addr = 0;
	int id = 0;
	
	ENTER_FUNC();

	addr = ADDR_FOR_INITIALIZATION >> 1;
	id = adapter->nr;
	
	DBG("[%s]:[%s] addr=[0x%x], id=[%d]\n", DRIVER_NAME, __func__, addr, id);

	if(id == 3)
		return CM3623_i2c_probe_client(adapter, addr, 0);

	LEAVE_FUNC();

	return 0;

//	return i2c_probe(adapter, &addr_data, &CM3623_i2c_probe_client);
}

// real interrupt handler
static void CM3623_int_handler(struct work_struct *work)
{
	// read from sensor
	char buffer[2];

	// Read ADDR_ALERT_RESPONSE register to find out the source of interrupt
	CM3623_i2c_read(ADDR_ALERT_RESPONSE, buffer);
	
	if(buffer[0] == 0x20)
	{
		DBG("[CM3623][%s] ALS Interrupt\n", __func__);
		CM3623_read_from_lightsensor();
	}
	else if(buffer[0] == 0XB0)
	{
		DBG("[CM3623][%s] PS Interrupt\n", __func__);
		CM3623_read_from_proximity();
	}

	// update current status
	enable_irq(CM3623_dev.irq);

}

static void CM3623_read_from_lightsensor()
{
	char buffer[2];
	ENTER_FUNC();
	// interrupt is genreated by ALS
	// read ALS data
	if(CM3623_i2c_read(ADDR_READ_MSB_FOR_ALS, buffer))
	{
		printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_read for MSB of ALS failed!\n", __func__);
		return;
	}

	if(CM3623_i2c_read(ADDR_READ_LSB_FOR_ALS, &buffer[1]))
	{
		printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_read for LSB of ALS failed!\n", __func__);
		return;
	}

	// keep this value
	CM3623_dev.als_data = buffer[0] << 8 | buffer[1];
		
	DBG("[CM3623][%s] ALS = %d\n", __func__, CM3623_dev.als_data);
	// report
	input_report_abs(CM3623_dev.input_dev[INDEX_FOR_ALS], ABS_MISC, CM3623_dev.als_data);
	input_sync(CM3623_dev.input_dev[INDEX_FOR_ALS]);
	LEAVE_FUNC();
}

static void CM3623_read_from_proximity()
{
	char buffer[2];
	ENTER_FUNC();

	// interrupt is generated by PS
	// read PS data
	if(CM3623_i2c_read(ADDR_READ_FOR_PS, buffer))
	{
		printk(KERN_ERR "[CM3623][%s] : CM3523_i2c_read for PS failed\n", __func__);
		return;
	}
		
	printk("[CM3623][%s] PS=%d\n", __func__, buffer[0]);
		
	// keep value
#if defined(CM3623_PS_TEST_MODE)
	CM3623_dev.ps_data = buffer[0];
#else
	CM3623_dev.ps_data = buffer[0] > CM3623_dev.threshold[INDEX_FOR_PS] ? 0 : 1;
#endif
	input_report_abs(CM3623_dev.input_dev[INDEX_FOR_PS], ABS_DISTANCE, CM3623_dev.ps_data);
	input_sync(CM3623_dev.input_dev[INDEX_FOR_PS]);

	LEAVE_FUNC();
}

static int CM3623_i2c_detach_client(struct i2c_client *client)
{
	return 0;
}

irqreturn_t CM3623_irq_handler(int irq, void *dev_id)
{	
	disable_irq(CM3623_dev.irq);
	schedule_work(&CM3623_dev.work);
	return IRQ_HANDLED;
}



static int CM3623_i2c_init(void) 
{
	int i = 0;

	ENTER_FUNC();

	if(i2c_add_driver(&CM3623_dev.i2c_driver))
	{
		printk(KERN_ERR "[%s]:[%s] i2c_add_driver failed![%d]\n", DRIVER_NAME, __func__, i);
	}

	LEAVE_FUNC();
	return 0;
}


static int CM3623_i2c_read(int address, char rxData[])
{
	struct i2c_msg msgs[] = {
		{
			.addr = address >> 1,
			.flags = I2C_M_RD,
			.len = 1,
			.buf = rxData,
		},
	};
	int ret = 0;

	if(CM3623_dev.i2c_client == NULL)
	{
		printk(KERN_ERR "%s]:[%s] i2c_client[%x] is NULL\n", DRIVER_NAME, __func__, address);
		return -EIO;
	}

	if((ret = i2c_transfer(CM3623_dev.i2c_client->adapter, msgs, 1)) < 0)
	{
		printk(KERN_ERR "[%s]:[%s] transfer error![%x][%d]\n", DRIVER_NAME, __func__, address, ret);
		return -EIO;
	}
	return 0;
}

static int CM3623_i2c_write(int address, char txData[])
{
	struct i2c_msg msgs[] = {
		{
			.addr = address >> 1,
			.flags = 0,
			.len = 1,
			.buf = txData,
		},
	};
	int ret = 0;

	if(CM3623_dev.i2c_client == NULL)
	{
		printk(KERN_ERR "[%s]:[%s] i2c_client[%x] is NULL\n", DRIVER_NAME, __func__, address);
		return -EIO;
	}

	if((ret = i2c_transfer(CM3623_dev.i2c_client->adapter, msgs, 1)) < 0)
	{
		printk(KERN_ERR "[%s]:[%s] transfer error![%x][%x][%d]\n", DRIVER_NAME, __func__, address, txData[0], ret);
		return -EIO;
	}

	return 0;
}

#if defined(CONFIG_MACH_HALO) && defined(CONFIG_PANEL_AMS353)
static void CM3623_LCD_power_state_change_handler(const int onoff)
{
	printk("[CM3623][%s] PARAM = [%d]\n", __func__, onoff);
	if(onoff)	// POWER ON
	{
		CM3623_dev.threshold[INDEX_FOR_PS] = 2;
	}
	else
	{
		CM3623_dev.threshold[INDEX_FOR_PS] = 3;
	}

	if(CM3623_dev.power_state[INDEX_FOR_PS] == POWER_ON)
	{
		CM3623_dev.power_control[INDEX_FOR_PS](POWER_OFF);
		CM3623_dev.power_control[INDEX_FOR_PS](POWER_ON);
	}
}
#endif

//
// Initialize GPIO and set irq
//
static void CM3623_init_hw(void)
{
	ENTER_FUNC();

	if(gpio_is_valid(OMAP_GPIO_PS_VOUT))
	{
		if(gpio_request(OMAP_GPIO_PS_VOUT, NULL))
		{
			printk(KERN_ERR "[%s]:[%s] can't request PS_VOUT\n", DRIVER_NAME, __func__);
			return;
		}
		gpio_direction_input(OMAP_GPIO_PS_VOUT);
	}
	else
	{
		printk(KERN_ERR "[%s]:[%s] OMAP_GPIO_PS_VOUT is not valid!\n", DRIVER_NAME, __func__);
	}

#if defined(CM3623_USE_INTERRUPT) || !defined(CM3623_PS_TEST_MODE)
	// setup irq
	set_irq_type(CM3623_dev.irq, IRQF_TRIGGER_LOW);

	if(request_irq(CM3623_dev.irq, CM3623_irq_handler, 0, "CM3623_int", NULL))
	{
		printk(KERN_ERR "[%s]:[%s] Unable to request irq %d\n", 
				DRIVER_NAME, __func__, CM3623_dev.irq);
		return;
	}
	disable_irq(CM3623_dev.irq);
#endif

	LEAVE_FUNC();
}


static int CM3623_probe(struct platform_device* pdev)
{	
	int ret;

	ENTER_FUNC();

	// initialize i2c interface
	CM3623_i2c_init();
	
	// create input device for light sensor
	CM3623_dev.input_dev[INDEX_FOR_ALS] = input_allocate_device();
	if( CM3623_dev.input_dev[INDEX_FOR_ALS] == NULL ) 
	{
		printk(KERN_ERR "[%s]:[%s] Failed to allocate input device![%d]\n", 
				DRIVER_NAME, __func__, INDEX_FOR_ALS);
		return -ENOMEM;
	}

	// create input device for proximity
	CM3623_dev.input_dev[INDEX_FOR_PS] = input_allocate_device();
	if( CM3623_dev.input_dev[INDEX_FOR_PS] == NULL )
	{
		printk(KERN_ERR "[%s]:[%s] Failed to allocate input device![%d]\n", 
				DRIVER_NAME, __func__, INDEX_FOR_PS);
		return -ENOMEM;
	}
	
	// initialize input_dev
	(CM3623_dev.input_dev[INDEX_FOR_PS])->name = "proximity sensor";
	(CM3623_dev.input_dev[INDEX_FOR_ALS])->name = "light sensor";
	
	set_bit(EV_SYN, (CM3623_dev.input_dev[INDEX_FOR_PS])->evbit);
	set_bit(EV_ABS, (CM3623_dev.input_dev[INDEX_FOR_PS])->evbit);
	set_bit(EV_ABS, (CM3623_dev.input_dev[INDEX_FOR_ALS])->evbit);
	set_bit(EV_SYN, (CM3623_dev.input_dev[INDEX_FOR_ALS])->evbit);
	
	input_set_abs_params(CM3623_dev.input_dev[INDEX_FOR_PS], ABS_DISTANCE, 0, 1, 0, 0);
	input_set_abs_params(CM3623_dev.input_dev[INDEX_FOR_ALS], ABS_MISC, 0, 100, 0, 0);

	// register input device for proximity
	ret = input_register_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
	if (ret) 
	{
		printk(KERN_ERR "[%s]:[%s] Unable to register %s input device!\n", 
				DRIVER_NAME, __func__, CM3623_dev.input_dev[INDEX_FOR_PS]->name);
		input_free_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
		return -1;
	}

	// register input device for light sensor
	ret = input_register_device(CM3623_dev.input_dev[INDEX_FOR_ALS]);
	if(ret)
	{
		printk(KERN_ERR "[%s]:[%s] Unable to register %s input device!\n", 
				DRIVER_NAME, __func__, CM3623_dev.input_dev[INDEX_FOR_ALS]->name);
		input_unregister_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
		input_free_device(CM3623_dev.input_dev[INDEX_FOR_ALS]);
		return -1;
	}

	// init work and semaphore
	INIT_WORK(&(CM3623_dev.work), CM3623_int_handler);
	init_MUTEX(&(CM3623_dev.sem));

	// TODO : initialize sysfs
	if(proximity_sysfs_init(&(CM3623_dev.sensor_dev[INDEX_FOR_PS])))
	{
		printk(KERN_ERR "[CM3623][%s] : proximity_sysfs_init failed!\n", __func__);
	}

	if(light_sensor_sysfs_init(&(CM3623_dev.sensor_dev[INDEX_FOR_ALS])))
	{
		printk(KERN_ERR "[CM3623][%s] : light_sensor_sysfs_init failed!\n", __func__);
	}
	
	// initialize sensor
	// use interrupt mode
	set_bit(PS_NORMAL_OP_WITH_INT, &(CM3623_dev.init_status));
	clear_bit(PS_LOGIC_HIGH_LOW_MODE, &(CM3623_dev.init_status));

	// one integration cycle
	set_bit(PS_PERSISTENCE, &(CM3623_dev.init_status));
	
	{
		char buffer[1] = {CM3623_dev.init_status & 0xFF};
		if(CM3623_i2c_write(ADDR_FOR_INITIALIZATION, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write failed!\n", __func__);
		}
	}

#ifdef CONFIG_HAS_EARLYSUSPEND	
	CM3623_dev.early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	CM3623_dev.early_suspend.suspend = CM3623_early_suspend;
	CM3623_dev.early_suspend.resume  = CM3623_early_resume;
	register_early_suspend(&(CM3623_dev.early_suspend));
#endif

	LEAVE_FUNC();

	return 0;
}

static int __devexit CM3623_remove(struct platform_device *pdev)
{
	// free irq
	free_irq(CM3623_dev.irq, 0);
	
	// unregister input device
	input_unregister_device(CM3623_dev.input_dev[INDEX_FOR_ALS]);
	input_unregister_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
	return 0;
}

#ifdef CONFIG_HAS_EARLYSUSPEND
static void CM3623_early_suspend(struct early_suspend* handler)
{
	ENTER_FUNC();

	if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_ON)	// suspend ALS
	{
		CM3623_dev.power_control[INDEX_FOR_ALS](POWER_OFF);
	}

	if(CM3623_dev.power_state[INDEX_FOR_PS] == POWER_OFF)	// suspend PS
	{
		CM3623_sensor_power_off();
	}
	

	LEAVE_FUNC();
}

static void CM3623_early_resume(struct early_suspend* handler)
{
	ENTER_FUNC();
	
	/* wake_up source handler */
	if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_ON)	// turn on ALS
	{
		CM3623_dev.power_control[INDEX_FOR_ALS](POWER_ON);
	}

	LEAVE_FUNC();
}
#endif

static int CM3623_suspend( struct platform_device* pdev, pm_message_t state )
{
	ENTER_FUNC();

	if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_ON)	// suspend ALS
	{
		CM3623_dev.power_control[INDEX_FOR_ALS](POWER_OFF);
	}

	if(CM3623_dev.power_state[INDEX_FOR_PS] == POWER_OFF)	// suspend PS
	{
		CM3623_sensor_power_off();
	}
	

	LEAVE_FUNC();

	return 0;
}

static int CM3623_resume(struct platform_device* pdev)
{
	ENTER_FUNC();
	
	/* wake_up source handler */
	if(CM3623_dev.power_state[INDEX_FOR_ALS] == POWER_ON)	// turn on ALS
	{
		CM3623_dev.power_control[INDEX_FOR_ALS](POWER_ON);
	}

	LEAVE_FUNC();

	return 0;
}

static struct platform_driver CM3623_driver = {
	.probe 	 = CM3623_probe,
	.remove  = CM3623_remove,
	.suspend = CM3623_suspend,
	.resume  = CM3623_resume,
	.driver  = {
		.name = "cm3623",
		.owner = THIS_MODULE,
	},
};

static int __init CM3623_driver_init(void)
{
	int ret = 0;

	ENTER_FUNC();
	
	CM3623_init_hw();
	
	ret = CM3623_power_init();
	if(ret)
	{
		printk(KERN_ERR "[CM3623][%s] CM3623_power_init failed![%d]\n", __func__, ret);
		return -1;
	}

	// initialize i2c interface
	CM3623_i2c_init();
	
	// create input device for light sensor
	CM3623_dev.input_dev[INDEX_FOR_ALS] = input_allocate_device();
	if( CM3623_dev.input_dev[INDEX_FOR_ALS] == NULL ) 
	{
		printk(KERN_ERR "[%s]:[%s] Failed to allocate input device![%d]\n", 
				DRIVER_NAME, __func__, INDEX_FOR_ALS);
		return -ENOMEM;
	}

	// create input device for proximity
	CM3623_dev.input_dev[INDEX_FOR_PS] = input_allocate_device();
	if( CM3623_dev.input_dev[INDEX_FOR_PS] == NULL )
	{
		printk(KERN_ERR "[%s]:[%s] Failed to allocate input device![%d]\n", 
				DRIVER_NAME, __func__, INDEX_FOR_PS);
		return -ENOMEM;
	}
	
	// initialize input_dev
	(CM3623_dev.input_dev[INDEX_FOR_PS])->name = "proximity sensor";
	(CM3623_dev.input_dev[INDEX_FOR_ALS])->name = "light sensor";
	
	set_bit(EV_SYN, (CM3623_dev.input_dev[INDEX_FOR_PS])->evbit);
	set_bit(EV_ABS, (CM3623_dev.input_dev[INDEX_FOR_PS])->evbit);
	set_bit(EV_ABS, (CM3623_dev.input_dev[INDEX_FOR_ALS])->evbit);
	set_bit(EV_SYN, (CM3623_dev.input_dev[INDEX_FOR_ALS])->evbit);
	
	input_set_abs_params(CM3623_dev.input_dev[INDEX_FOR_PS], ABS_DISTANCE, 0, 1, 0, 0);
	input_set_abs_params(CM3623_dev.input_dev[INDEX_FOR_ALS], ABS_MISC, 0, 100, 0, 0);

	// register input device for proximity
	ret = input_register_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
	if (ret) 
	{
		printk(KERN_ERR "[%s]:[%s] Unable to register %s input device!\n", 
				DRIVER_NAME, __func__, CM3623_dev.input_dev[INDEX_FOR_PS]->name);
		input_free_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
		return -1;
	}

	// register input device for light sensor
	ret = input_register_device(CM3623_dev.input_dev[INDEX_FOR_ALS]);
	if(ret)
	{
		printk(KERN_ERR "[%s]:[%s] Unable to register %s input device!\n", 
				DRIVER_NAME, __func__, CM3623_dev.input_dev[INDEX_FOR_ALS]->name);
		input_unregister_device(CM3623_dev.input_dev[INDEX_FOR_PS]);
		input_free_device(CM3623_dev.input_dev[INDEX_FOR_ALS]);
		return -1;
	}

	// init work and semaphore
	INIT_WORK(&(CM3623_dev.work), CM3623_int_handler);
	init_MUTEX(&(CM3623_dev.sem));

	// TODO : initialize sysfs
	if(proximity_sysfs_init(&(CM3623_dev.sensor_dev[INDEX_FOR_PS])))
	{
		printk(KERN_ERR "[CM3623][%s] : proximity_sysfs_init failed!\n", __func__);
	}

	if(light_sensor_sysfs_init(&(CM3623_dev.sensor_dev[INDEX_FOR_ALS])))
	{
		printk(KERN_ERR "[CM3623][%s] : light_sensor_sysfs_init failed!\n", __func__);
	}
	
	// initial integration time	
	set_bit(PS_INTEGRATION_TIME1, &(CM3623_dev.status[INDEX_FOR_PS]));
	clear_bit(PS_INTEGRATION_TIME0, &(CM3623_dev.status[INDEX_FOR_PS]));

	// register to LCD driver
#if defined(CONFIG_MACH_HALO) && defined(CONFIG_PANEL_AMS353)
	if(ams353_add_power_state_monitor(CM3623_LCD_power_state_change_handler))
	{
		printk(KERN_ERR "[CM3623][%s] : ams353_add_power_state_monitor failed!\n", __func__);
	}
#endif

#ifdef CONFIG_HAS_EARLYSUSPEND	
	CM3623_dev.early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1;
	CM3623_dev.early_suspend.suspend = CM3623_early_suspend;
	CM3623_dev.early_suspend.resume  = CM3623_early_resume;
	register_early_suspend(&(CM3623_dev.early_suspend));
#endif
//	return platform_driver_register(&CM3623_driver);
	return 0;
}

static void CM3623_power_on()
{
	ENTER_FUNC();

	// power on
	CM3623_sensor_power_on();

	// initialize sensor
	// use interrupt mode
	set_bit(PS_NORMAL_OP_WITH_INT, &(CM3623_dev.init_status));
	clear_bit(PS_LOGIC_HIGH_LOW_MODE, &(CM3623_dev.init_status));

	// three integration cycle
	clear_bit(PS_PERSISTENCE, &(CM3623_dev.init_status));
	
	{
		char buffer[1] = {CM3623_dev.init_status & 0xFF};
		if(CM3623_i2c_write(ADDR_FOR_INITIALIZATION, buffer))
		{
			printk(KERN_ERR "[CM3623][%s] : CM3623_i2c_write failed!\n", __func__);
		}
	}
	
	LEAVE_FUNC();
}

static void __exit CM3623_driver_exit(void)
{
	ENTER_FUNC();

	// register to LCD driver
#if defined(CONFIG_MACH_HALO) && defined(CONFIG_PANEL_AMS353)
	ams353_remove_power_state_monitor(CM3623_LCD_power_state_change_handler);
#endif

	// unregister platform driver
	platform_driver_unregister(&CM3623_driver);
	
	CM3623_power_exit();

	LEAVE_FUNC();
}


module_init( CM3623_driver_init );
module_exit( CM3623_driver_exit );

MODULE_AUTHOR("SAMSUNG");
MODULE_DESCRIPTION("Optical Sensor driver for CM3623");
MODULE_LICENSE("GPL");

