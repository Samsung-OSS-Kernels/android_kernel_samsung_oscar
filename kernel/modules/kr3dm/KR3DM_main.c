#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <linux/miscdevice.h>
#include <linux/interrupt.h>
#include <asm/uaccess.h>
#include <linux/irq.h>
#include <linux/input.h>    // joon.c.baek, for input_device_driver
#include <linux/poll.h>

#include <mach/mux.h>
#include <mach/hardware.h>
#include <mach/gpio.h>

#include <asm/irq.h>
#include <linux/workqueue.h>
#include <linux/wait.h>
#include <linux/stat.h>
#include <linux/ioctl.h>
#include <linux/timer.h>
#include <linux/delay.h>

#include "KR3DM_sysfs.h"
#include "KR3DM_i2c_drv.h"
#include "KR3DM_dev.h"
#include "common.h"

#ifdef CONFIG_SENSORS_CORE
#include <linux/sensors_core.h>
#endif

#define DEFAULT_POLLING_INTERVAL	200

#define KR3DM_IRQ OMAP_GPIO_IRQ(OMAP_GPIO_ACC_INT)

/*****************IOCTLS******************/
/*magic no*/
#define KR3DM_IOC_MAGIC  0xF6

/*max seq no*/
#define KR3DM_IOC_NR_MAX 3

#define KR3DM_IOC_GET_ACC           	_IOR(KR3DM_IOC_MAGIC, 0, KR3DM_acc_t)
#define KR3DM_IOC_WRITE         	_IOW(KR3DM_IOC_MAGIC, 1, char[16])
#define KR3DM_IOC_READ          	_IOWR(KR3DM_IOC_MAGIC, 2, char[16])
#define KR3DM_IOC_CALIBRATE		_IOW(KR3DM_IOC_MAGIC, 3, unsigned char)

/*****************************************/

/* extern functions */
extern int kr3dm_i2c_write(char *, int);
extern int kr3dm_i2c_read(char *, int);

KR3DM_status_t KR3DM_status;

int KR3DM_operation_mode;

KR3DM_acc_t latest_acc ;
void (*KR3DM_report_func)( KR3DM_acc_t* ) ;

static struct workqueue_struct* accel_wq ;

/*file operatons*/
static int KR3DM_open (struct inode *, struct file *);
static int KR3DM_release (struct inode *, struct file *);
static int KR3DM_ioctl(struct inode *, struct file *, unsigned int,  unsigned long);
static ssize_t KR3DM_read(struct file *filp, char *buf, size_t count, loff_t *ofs);
static unsigned int KR3DM_poll(struct file *filp, struct poll_table_struct *pwait);

/*work struct*/
static void work_function( struct work_struct* ) ;
static DECLARE_DELAYED_WORK( KR3DM_ws, work_function ) ;

/*input device, for input_report_abs()*/
static struct input_dev* input_dev ;

static struct file_operations KR3DM_fops =
{
	.owner = THIS_MODULE,
	.open = KR3DM_open,
	.read = KR3DM_read,
	.poll = KR3DM_poll,
	.ioctl = KR3DM_ioctl,
	.release = KR3DM_release,
};

#if defined(CONFIG_SENSORS_CORE)
static struct sensors_dev sensor_dev = {
	.minor = 0,
	.fops = &KR3DM_fops,
#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
	.name = "accel",
#endif
};
#endif

KR3DM_timer_t   KR3DM_timer =
{
	.polling_timer 	= NULL,
	.polling_time  	= DEFAULT_POLLING_INTERVAL,
	.current_timer_state= TIMER_OFF, 
	.saved_timer_state	= TIMER_OFF, 
};

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
static KR3DM_acc_t g_acc_val;
static struct semaphore KR3DM_sem;
static atomic_t KR3DM_ref_count;
#endif

static DECLARE_WAIT_QUEUE_HEAD(KR3DM_poll_wait);
static DECLARE_WAIT_QUEUE_HEAD(KR3DM_wait_queue);

KR3DM_acc_t cal_data;

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
static int KR3DM_new_data(KR3DM_acc_t *old, KR3DM_acc_t *new)
{
	int threshold = KR3DM_dev_get_threshold();
	if(abs(old->X_acc - new->X_acc) >= threshold || 
		abs(old->Y_acc - new->Y_acc) >= threshold ||
		abs(old->Z_acc - new->Z_acc) >= threshold)
		return 1;
	else
		return 0;
}
#endif

static int KR3DM_open (struct inode *inode, struct file *filp)
{
	int ret = 0;
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	trace_in() ; 
	
	printk("OPEN GRAVITY SENSOR!\n");
	if(down_trylock(&KR3DM_sem))
	{
		printk(KERN_ERR "KR3DM: %s: down_trylock failed!\n", __func__);
		return -ERESTARTSYS;
	}

	atomic_inc(&KR3DM_ref_count);
	up(&KR3DM_sem);
    
	trace_out() ;
#else
	trace_in();
	printk("OPEN GRAVITY SENSOR!\n");
	nonseekable_open(inode, filp);
	trace_out();
#endif
	return ret;
}

static ssize_t KR3DM_read (struct file *filp, char *buf, size_t count, loff_t *ofs)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	struct input_event data[3];
	ssize_t size = sizeof(data);
	int ret;
	
	trace_in();
	
	if(down_trylock(&KR3DM_sem))
		return -ERESTARTSYS;
	
	if(count < size)
	{
		ret = -EINVAL;
		goto err_out;
	}
	
	do_gettimeofday(&(data[0].time));
	data[0].type = EV_ABS;
	data[0].code = ABS_X;
	data[0].value = (__s32)g_acc_val.X_acc;
	
	data[1].time = data[0].time;
	data[1].type = EV_ABS;
	data[1].code = ABS_Y;
	
	data[1].value = (__s32)g_acc_val.Y_acc;
	
	data[2].time = data[0].time;
	data[2].type = EV_ABS;
	data[2].code = ABS_Z;
	data[2].value = (__s32)g_acc_val.Z_acc;
	
	if(copy_to_user(buf, &data, size)) 
	{
		printk(KERN_ERR "%s: copy_to_user error!\n", __func__);
		return -EIO;
	}
	
	*ofs += size;
	
	clear_bit(KR3DM_NEWDATA, &KR3DM_status.status);
	up(&KR3DM_sem);
	trace_out();
	
	debug("x[%d], y[%d], z[%d]\n", g_acc_val.X_acc, g_acc_val.Y_acc, g_acc_val.Z_acc);
	return size;
	
err_out:
	up(&KR3DM_sem);
	return ret;
#else
	trace_in();
	trace_out();
	return 0;
#endif	// CONFIG_SENSORS_SUPPORT_OMS
}


static unsigned int KR3DM_poll(struct file *filp, struct poll_table_struct *pwait)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	unsigned int mask = 0;
	
	trace_in();
	poll_wait(filp, &KR3DM_poll_wait, pwait);
	
	if (down_trylock(&KR3DM_sem))
		return -ERESTARTSYS;
	
	if (test_bit(KR3DM_NEWDATA, &KR3DM_status.status))  
		mask |= (POLLIN | POLLRDNORM);
	
	trace_out();
	
	up(&KR3DM_sem);
	return mask;
#else
	trace_in();
	trace_out();
	return 0;
#endif	// CONFIG_SENSORS_SUPPORT_OMS
}

static int KR3DM_release (struct inode *inode, struct file *filp)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	trace_in() ;
	
	printk("CLOSE GRAVITY SENSOR!\n");
	if(down_trylock(&KR3DM_sem))
		return -ERESTARTSYS;
	
	atomic_dec(&KR3DM_ref_count); 
	
	up(&KR3DM_sem);
	trace_out() ;
#else
	trace_in();
	printk("CLOSE GRAVITY SENSOR!\n");
	trace_out();
#endif	// CONFIG_SENSORS_SUPPORT_OMS

    return 0;
}

void work_function( struct work_struct* unused )
{
	KR3DM_acc_t *acc = NULL;
	
	trace_in() ;
	
	if( (acc = (KR3DM_acc_t *)kzalloc(sizeof(KR3DM_acc_t), GFP_KERNEL)) == NULL )
	{
		printk("%s: no memory", __FUNCTION__ );
		trace_out() ;
		return ;
	}
	else if( KR3DM_dev_get_acc(acc) < 0 )
	{
		printk("%s: KR3DM_dev_get_acc failed", __FUNCTION__ );	
		trace_out() ;
		return ;
	}     
	
	if( acc == NULL ) 
	{
		printk("%s: work_function: acc is NULL", __FUNCTION__ );	
		trace_out() ;
		return ;	
	}

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	if(KR3DM_new_data(&g_acc_val, acc))	
	{
		g_acc_val = *acc;
		set_bit(KR3DM_NEWDATA, &KR3DM_status.status);
		wake_up(&KR3DM_poll_wait);
	}
#else
	KR3DM_report_func( acc ) ;
	
	if( acc != NULL )
	{
		kfree(acc);
	}
#endif	// CONFIG_SENSORS_SUPPORT_OMS
	queue_delayed_work( accel_wq, &KR3DM_ws, msecs_to_jiffies(KR3DM_timer.polling_time) ) ;
	
	trace_out() ;
}



static int KR3DM_ioctl(struct inode *inode, struct file *filp, unsigned int ioctl_cmd,  unsigned long arg)
{
	int ret = 0;
	void __user *argp = (void __user *)arg;   
	char rwbuf[16];
	
	trace_in() ;

	if( _IOC_TYPE(ioctl_cmd) != KR3DM_IOC_MAGIC )
	{
		printk("%s: Inappropriate kxsd9 ioctl 1 0x%x", __FUNCTION__, ioctl_cmd);
		trace_out() ;
		return -ENOTTY;
	}
	
	if( _IOC_NR(ioctl_cmd) > KR3DM_IOC_NR_MAX )
	{
		printk("%s: Inappropriate kxsd9 ioctl 2 0x%x", __FUNCTION__, ioctl_cmd);	
		trace_out() ;
		return -ENOTTY;
	}

	switch (ioctl_cmd)
	{
		case KR3DM_IOC_GET_ACC:
		{
			KR3DM_acc_t acc;
			KR3DM_dev_get_acc(&acc);
			if( copy_to_user( argp, (const void *)&acc, sizeof(KR3DM_acc_t) ) )
			{
				ret = -EFAULT;
			}
	
		}
		break;
	
		case KR3DM_IOC_WRITE:
		{
			if( copy_from_user( &rwbuf, argp, sizeof(rwbuf) ) )
			{
				ret= -EFAULT ;
			}
			else 
			{
				ret = kr3dm_i2c_write(&rwbuf[1], rwbuf[0]);
				if(ret < 0)
				{
					printk(KERN_ERR "[KR3DM][%s] kr3dm_i2c_write failed![%d]\n", __func__, ret);
					ret = -EFAULT;
				}
			}
		}
		break ;
	
		case KR3DM_IOC_READ:
		{
			if( copy_from_user( &rwbuf, argp, sizeof(rwbuf) ) )
			{
				ret = -EFAULT ;
			}
			else 
			{
				ret = kr3dm_i2c_read(&rwbuf[1], rwbuf[0]);
				if(ret < 0)
				{
					printk(KERN_ERR "[KR3DM][%s] kr3dm_i2c_read failed![%d]\n", __func__, ret);
					ret = -EFAULT;
				}
				else
				{
					if(copy_to_user(argp, &rwbuf, sizeof(rwbuf)))
					{
						printk("[KR3DM][%s][%d] copy_to_user failed!\n", __func__, __LINE__);
						ret = -EFAULT;
					}
				}
			}
		}
		break ;
		case KR3DM_IOC_CALIBRATE:
			printk("### KR3DM_CALIBRATE\n");
			KR3DM_calibrate();
			break;
		default:
			printk( "%s: ERROR!!! default!!!\n", __FUNCTION__ ) ;
			ret = -ENOTTY;
			break;
	}
	
	trace_out() ;
	return ret;
}

/************************************************************/

int KR3DM_timer_init( void )
{
	trace_in() ;
	
	trace_out() ;
	
	return 0 ;
}

int KR3DM_timer_exit( void )
{
	trace_in() ;
	
	trace_out() ;
	
	return 0 ;
}

int KR3DM_timer_enable( unsigned long timeout ) 
{
	trace_in() ;
	
	if( KR3DM_timer.current_timer_state == TIMER_ON )
	{
		printk( "Timer ON already!!!\n" ) ;
		return KR3DM_timer.current_timer_state ;
	}   
	
	KR3DM_timer.polling_time= timeout ;
	
	cancel_delayed_work_sync( &KR3DM_ws ) ;
	queue_delayed_work( accel_wq, &KR3DM_ws, msecs_to_jiffies(KR3DM_timer.polling_time) ) ;
	
	KR3DM_timer.current_timer_state= TIMER_ON ;
	
	printk( "[ACCEL] KR3DM_timer_enable() Success!!!\n" ) ;
	
	trace_out() ;
	return KR3DM_timer.current_timer_state ;
}

int KR3DM_timer_disable( void )
{
	trace_in() ;
	
	if( KR3DM_timer.current_timer_state == TIMER_OFF )
	{
		printk( "Timer OFF already!!!\n" ) ;
		return KR3DM_timer.current_timer_state ;
	}   
	
	flush_work( &KR3DM_ws ) ;
	cancel_delayed_work_sync( &KR3DM_ws ) ;
	
	KR3DM_timer.current_timer_state= TIMER_OFF ;
	
	printk( "[ACCEL] KR3DM_timer_disable() Success!!!\n" ) ;
	
	trace_out() ;
	return KR3DM_timer.current_timer_state ;
}

void KR3DM_timer_timeout( unsigned long dataAddr )
{
	trace_in() ;
	
	schedule_delayed_work( &KR3DM_ws, 0 ) ;
	
	trace_out() ;
}

unsigned long KR3DM_timer_get_polling_time( void )
{
	trace_in() ;
	
	trace_out() ;
	return KR3DM_timer.polling_time ;
}

void KR3DM_timer_set_polling_time( unsigned long timeout )
{
	trace_in() ;
	
	if( timeout > 0 )
		KR3DM_timer.polling_time= timeout ;
	
	trace_out() ;
}

void KR3DM_report_sensorhal( KR3DM_acc_t* acc )
{
	trace_in() ;
	
	input_report_abs( input_dev, ABS_X, acc->X_acc ) ;
	input_report_abs( input_dev, ABS_Y, acc->Y_acc ) ;
	input_report_abs( input_dev, ABS_Z, acc->Z_acc ) ;
	input_sync( input_dev ) ;
	
	trace_out() ;
}

void KR3DM_report_akmd2( KR3DM_acc_t* acc )
{
	trace_in() ;
	
	latest_acc.X_acc= acc->X_acc ;
	latest_acc.Y_acc= acc->Y_acc ;
	latest_acc.Z_acc= acc->Z_acc ;
	
	trace_out() ;
}

void KR3DM_report_sensorhal_akmd2( KR3DM_acc_t* acc )
{
	trace_in() ;
	
	latest_acc.X_acc= acc->X_acc ;
	latest_acc.Y_acc= acc->Y_acc ;
	latest_acc.Z_acc= acc->Z_acc ;
	
	input_report_abs( input_dev, ABS_X, acc->X_acc ) ;
	input_report_abs( input_dev, ABS_Y, acc->Y_acc ) ;
	input_report_abs( input_dev, ABS_Z, acc->Z_acc ) ;
	input_sync( input_dev ) ;
	
	trace_out() ;
}

/************************************************************/

int __init KR3DM_driver_init(void)
{
	int ret = 0;
	trace_in() ;
	
	/*Initilize the KR3DM dev mutex*/
	KR3DM_dev_mutex_init();
	
	/*Add the i2c driver*/
	if ( (ret = KR3DM_i2c_drv_init() < 0) ) 
	{
		goto MISC_IRQ_DREG;
	}

#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
	/*Add the input device driver*/
	input_dev= input_allocate_device() ;
	
	if( !input_dev ) {
		error( "Input_allocate_deivce failed!" ) ;
		return -ENODEV ;
	}
	
	set_bit( EV_ABS, input_dev->evbit ) ;
	set_bit( EV_SYN, input_dev->evbit ) ;
	
	input_set_abs_params( input_dev, ABS_X, 0, 4095, 0, 0 ) ;
	input_set_abs_params( input_dev, ABS_Y, 0, 4095, 0, 0 ) ;
	input_set_abs_params( input_dev, ABS_Z, 0, 4095, 0, 0 ) ;
	
	input_dev->name= "accel" ;
	
	ret= input_register_device( input_dev ) ;
	if( ret ) {
		error( "Unable to register Input device: %s\n", input_dev->name ) ;
		return ret ;
	}

#else
	init_MUTEX(&KR3DM_sem);
	init_waitqueue_head(&KR3DM_poll_wait);
#endif


	INIT_DELAYED_WORK( &KR3DM_ws, (void(*)(struct work_struct*))work_function ) ;
	accel_wq= create_singlethread_workqueue( "accel_wq" ) ;
	if( accel_wq < 0 )
	{
		printk( "%s, Can't create_singlethread_workqueue, ret= %x\n", __FUNCTION__, (unsigned int)accel_wq ) ;
		goto MISC_DREG ;
	}

#ifdef CONFIG_SENSORS_CORE
	if( (ret= KR3DM_sysfs_init( &sensor_dev )) < 0 )
	{
		error( "Unable to sysfs init!!!" ) ;
		goto SYSFS_DREG ;
	}
#endif
	trace_out() ;
	return ret;

SYSFS_DREG:
#ifdef CONFIG_SENSORS_CORE
	KR3DM_sysfs_exit( &sensor_dev );
#endif

MISC_IRQ_DREG:
MISC_DREG:
	trace_out() ;
	return ret; 
}


void __exit KR3DM_driver_exit(void)
{
	trace_in() ;
		  
	/*Delete the i2c driver*/
	KR3DM_i2c_drv_exit();
	
	/*
	free_irq(KR3DM_IRQ, (void *)NULL);
	*/
    
#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
	input_unregister_device( input_dev ) ;
#endif

	destroy_workqueue( accel_wq ) ;
#ifdef CONFIG_SENSORS_CORE
	KR3DM_sysfs_exit( &sensor_dev );
#endif

	trace_out() ;
}

void KR3DM_calibrate()
{
	int sum_x = 0;
	int sum_y = 0;
	int sum_z = 0;
	KR3DM_acc_t cur_val;
	int i = 0;
	
	cal_data.X_acc = cal_data.Y_acc = cal_data.Z_acc = 0;
	
	for(; i < 20; i++)
	{
		KR3DM_dev_get_acc(&cur_val);
		sum_x += cur_val.X_acc;
		sum_y += cur_val.Y_acc;
		sum_z += cur_val.Z_acc;
	}
	
	cal_data.X_acc = (sum_x / 20);
	cal_data.Y_acc = (sum_y / 20);
	cal_data.Z_acc = (sum_z / 20);
}

module_init(KR3DM_driver_init);
module_exit(KR3DM_driver_exit);

MODULE_AUTHOR("joon.c.baek <joon.c.baek@samsung.com>");
MODULE_DESCRIPTION("KR3DM accel driver");
MODULE_LICENSE("GPL");
