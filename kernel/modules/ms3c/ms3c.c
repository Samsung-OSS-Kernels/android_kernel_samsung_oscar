 
 /*****************************************************************************
 *
 * COPYRIGHT(C) : Samsung Electronics Co.Ltd, 2006-2015 ALL RIGHTS RESERVED
 *
 *****************************************************************************/
 


#include <linux/interrupt.h>
#include <linux/i2c.h>
#include <linux/slab.h>
#include <linux/irq.h>
#include <linux/gpio.h>
#include <linux/earlysuspend.h>

#include <mach/mux.h>
#include <mach/hardware.h>
#include <mach/gpio.h>

#include <asm/uaccess.h>
#include <linux/delay.h>
#include <linux/input.h>
#include <linux/workqueue.h>
#include <linux/freezer.h>

#include "ms3c.h"
#include "common.h"
#include "ms3c_i2c.h"

#if defined(CONFIG_SENSORS_CORE)
#include <linux/sensors_core.h>
extern int ms3c_sysfs_init(struct sensors_dev*);
extern int ms3c_sysfs_exit(struct sensors_dev*);
#endif

static int ms3c_open( struct inode*, struct file* ) ;
static int ms3c_release( struct inode*, struct file* ) ;
static int ms3c_ioctl( struct inode*, struct file*, unsigned int, unsigned long ) ;

static struct file_operations ms3c_fops = 
{
	.owner = THIS_MODULE,
	.open = ms3c_open,
	.ioctl = ms3c_ioctl,
	.release = ms3c_release,
};

#if defined(CONFIG_SENSORS_CORE)
static struct sensors_dev sensor_dev =
{
	.minor = 0,
	.fops = &ms3c_fops,
#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
	.name = "compass",
#endif
};
#endif

static int ms3c_open(struct inode *inode, struct file *file)
{
	trace_in() ;   
 	printk("OPEN MAGNETIC SENSOR\n"); 
	trace_out() ;
	return nonseekable_open(inode, file);
}

static int ms3c_release(struct inode *inode, struct file *file)
{
	trace_in() ;
	printk("CLOSE MAGNETIC SENSOR\n");
	trace_out() ;
	return 0;
}

static int ms3c_ioctl(struct inode *inode, struct file *file, unsigned int cmd, unsigned long arg)
{
	int i;
	void __user *argp = (void __user *)arg;
	char rwbuf[16];
	int ret = -1;

	trace_in() ;
	debug( "cmd= %x", cmd ) ;

	switch (cmd) {
		case ECS_IOCTL_READ:
		case ECS_IOCTL_WRITE:
			{
			ret= copy_from_user(rwbuf, argp, sizeof(rwbuf)) ;
			debug( "ret= %d", ret ) ;
			if( ret < 0 )
				break ;
			}
			break;
		default:
			break;
	}

	switch (cmd) {
		case ECS_IOCTL_READ:
		{
			debug(" len= %d", rwbuf[0]);
			if (rwbuf[0] < 1)
				break ; 

			ret = AKI2C_RxData( &rwbuf[1], rwbuf[0] );
			for( i = 0 ; i < rwbuf[0] ; i++ ){
				debug("%d", rwbuf[i+1]);
			}

			debug(" ret = %d", ret);
			if (ret < 0)
				break ;
		}
		break;
        case ECS_IOCTL_WRITE:
		{
                debug( " len= %d", rwbuf[0] );
                for( i = 0 ; i < rwbuf[0] ; i++ ){
			debug(" %d", rwbuf[i+1]);
		}

		if (rwbuf[0] < 1)
			break ;

		ret = AKI2C_TxData(&rwbuf[1], rwbuf[0]);
		debug(" ret = %d", ret);
		if (ret < 0)
			break ;
		}
		break;
	default:
		return -ENOTTY;
	}

	switch (cmd) {
		case ECS_IOCTL_READ:
		{
		if( copy_to_user(argp, rwbuf, sizeof(rwbuf)))
			return -EFAULT;
		}
		break;
	default:
		break;
	}
	
	trace_out();
	return 0;
}


static int __init ms3c_driver_init(void)
{
	int ret = 0 ;
	trace_in() ;

	if( ( ret = ms3c_i2c_drv_init() < 0 ) )
	{
	    	printk(KERN_ERR  "[MS3C][%s] ak8973_i2c_drv_init failed![%d]\n", __func__, ret);
        	goto out;
	}

#if defined(CONFIG_SENSORS_CORE)
	if( (ret = ms3c_sysfs_init(&sensor_dev)) < 0)
	{
		printk(KERN_ERR "[MS3C][%s] ms3c_sysfs_init failed![%d]\n", __func__, ret);
		ms3c_i2c_drv_exit();
	}
#endif
out:
	trace_out() ;
	return ret ;
}

static void __exit ms3c_driver_exit(void)
{
	int ret = 0 ;

	trace_in() ;

	if( ( ret = ms3c_i2c_drv_exit() < 0 ) )
	{
		printk(KERN_ERR "[MS3C][%s] ms3c_i2c_drv_exit() failed![%d]\n", __func__, ret) ;
	}
    
#if defined(CONFIG_SENSORS_CORE)
	if( (ret = ms3c_sysfs_exit(&sensor_dev)) < 0)
	{
		printk(KERN_ERR "[MS3C][%s] ms3c_sysfs_exit failed![%d]\n", __func__, ret);
	}
#endif
	trace_out() ;
}

module_init(ms3c_driver_init);
module_exit(ms3c_driver_exit);

MODULE_AUTHOR("SAMSUNG");
MODULE_DESCRIPTION("ms3c compass driver");
MODULE_LICENSE("GPL");
