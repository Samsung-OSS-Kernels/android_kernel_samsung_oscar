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

#include "ts06_i2c.h"
#include "ts06_dev.h"
#include "common.h"

/*ts06 IRQ*/
#define ts06_IRQ OMAP_GPIO_IRQ(OMAP3430_GPIO_ACC_INT)

/*****************IOCTLS******************/
/*magic no*/
#define ts06_IOC_MAGIC  0xF4
/*max seq no*/
#define ts06_IOC_NR_MAX 10 
/*
#define ts06_IOC_GET_ACC           _IOR(ts06_IOC_MAGIC, 0, ts06_acc_t)
#define ts06_IOC_DISB_MWUP         _IO(ts06_IOC_MAGIC, 1)
#define ts06_IOC_ENB_MWUP          _IOW(ts06_IOC_MAGIC, 2, unsigned short)
#define ts06_IOC_MWUP_WAIT         _IO(ts06_IOC_MAGIC, 3)
#define ts06_IOC_GET_SENSITIVITY   _IOR(ts06_IOC_MAGIC, 4, ts06_sensitivity_t)
#define ts06_IOC_GET_ZERO_G_OFFSET _IOR(ts06_IOC_MAGIC, 5, ts06_zero_g_offset_t )  
#define ts06_IOC_GET_DEFAULT       _IOR(ts06_IOC_MAGIC, 6, ts06_acc_t)
#define ts06_IOC_SET_RANGE         _IOWR( ts06_IOC_MAGIC, 7, int )
#define ts06_IOC_SET_BANDWIDTH     _IOWR( ts06_IOC_MAGIC, 8, int )
#define ts06_IOC_SET_MODE          _IOWR( ts06_IOC_MAGIC, 9, int )
#define ts06_IOC_SET_MODE_AKMD2    _IOWR( ts06_IOC_MAGIC, 10, int )
*/
/*****************************************/

int ts06_status= 0 ;

/*file operatons*/
static int ts06_open (struct inode *, struct file *);
static int ts06_release (struct inode *, struct file *);
static int ts06_ioctl(struct inode *, struct file *, unsigned int,  unsigned long);

/*input device, for input_report_abs()*/
static struct input_dev* input_dev ;

static struct file_operations ts06_fops =
{
    .owner = THIS_MODULE,
    .open = ts06_open,
    .ioctl = ts06_ioctl,
    .release = ts06_release,
};

static struct miscdevice ts06_misc_device = {
    .minor = MISC_DYNAMIC_MINOR,
    .name = "ts06",
    .fops = &ts06_fops,
};

static int ts06_open (struct inode *inode, struct file *filp)
{
    int ret = 0;
    trace_in() ; 
    
    nonseekable_open( inode, filp ) ;

    trace_out() ;
    return ret;
}

static int ts06_release (struct inode *inode, struct file *filp)
{
    trace_in() ;
    
    trace_out() ;
    return 0;
}


static int ts06_ioctl(struct inode *inode, struct file *filp, unsigned int ioctl_cmd,  unsigned long arg)
{
    int ret = 0;
    int range = 0 , bandwidth = 0 , mode = 0 ;
    void __user *argp = (void __user *)arg;   
    trace_in() ;

    if( _IOC_TYPE(ioctl_cmd) != ts06_IOC_MAGIC )
    {
        printk("%s: Inappropriate kxsd9 ioctl 1 0x%x", __FUNCTION__, ioctl_cmd);
        trace_out() ;
        return -ENOTTY;
    }
    if( _IOC_NR(ioctl_cmd) > ts06_IOC_NR_MAX )
    {
        printk("%s: Inappropriate kxsd9 ioctl 2 0x%x", __FUNCTION__, ioctl_cmd);	
        trace_out() ;
        return -ENOTTY;
    }

    trace_out() ;
    return ret;
}

/************************************************************/

int __init ts06_driver_init(void)
{
    int ret = 0;
    trace_in() ;

    /*Initilize the ts06 dev mutex*/
    ts06_dev_mutex_init();

    /*Add the i2c driver*/
    if ( (ret = ts06_i2c_drv_init() < 0) ) 
    {
         goto MISC_IRQ_DREG;
    }

    /*Add the input device driver*/
    input_dev= input_allocate_device() ;

    if( !input_dev ) {
    	error( "Input_allocate_deivce failed!" ) ;
    	return -ENODEV ;
    }

    set_bit( EV_ABS, input_dev->evbit ) ;
    set_bit( EV_SYN, input_dev->evbit ) ;

    input_set_abs_params( input_dev, ABS_GAS, 0, 4095, 0, 0 ) ;

    input_dev->name= "ts06" ;

    ret= input_register_device( input_dev ) ;
    if( ret ) {
    	error( "Unable to register Input device: %s\n", input_dev->name ) ;
    	return ret ;
    }

    /*misc device registration*/
    if( (ret = misc_register(&ts06_misc_device)) < 0 )
    {
        error("ts06_driver_init misc_register failed", __FUNCTION__ );
        goto MISC_DREG;
    }

    /*
    set_irq_type ( ts06_IRQ, IRQF_TRIGGER_RISING );
    */

    /*
    if( (ret = request_irq(ts06_IRQ,ts06_isr,0 ,"accel", (void *)NULL)) < 0 )
    {
        error("ts06_driver_init request_irq failed %d",ts06_IRQ);
    }
    */

    trace_out() ;
    return ret;

MISC_IRQ_DREG:
/*
    free_irq(ts06_IRQ, (void *)NULL);
    */

MISC_DREG:
    misc_deregister(&ts06_misc_device);
		
    trace_out() ;
    return ret; 
}


void __exit ts06_driver_exit(void)
{
    trace_in() ;
		  
    /*Delete the i2c driver*/
    ts06_i2c_drv_exit();

    /*
    free_irq(ts06_IRQ, (void *)NULL);
    */
    
    input_unregister_device( input_dev ) ;

    /*misc device deregistration*/
    misc_deregister(&ts06_misc_device);

    trace_out() ;
}

module_init(ts06_driver_init);
module_exit(ts06_driver_exit);

MODULE_AUTHOR("joon.c.baek <joon.c.baek@samsung.com>");
MODULE_DESCRIPTION("ts06 accel driver");
MODULE_LICENSE("GPL");
