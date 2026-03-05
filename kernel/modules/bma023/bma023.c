#include <linux/init.h>
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/fs.h>
#include <linux/errno.h>
#include <linux/types.h>
#include <linux/fcntl.h>
#include <linux/device.h>
#include <asm/uaccess.h>
#include <asm/io.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/gpio.h>
#include <linux/interrupt.h>
#include <linux/miscdevice.h>
#include <linux/timer.h>
#include <linux/delay.h>
#include <linux/workqueue.h>
#include <linux/input.h>
#include <linux/ioctl.h>

#include "common.h"
#include "bma023.h"


/* bma023 ioctl command label */
#define BMA023_IOC_MAGIC		        0xF6	
#define BMA023_IOC_NR_MAX               13
#define BMA023_IOC_GET_ACC       	    _IOR( BMA023_IOC_MAGIC, 0, bma023acc_t )
#define BMA023_IOC_SET_MODE             _IOWR( BMA023_IOC_MAGIC, 9, int )
#define BMA023_IOC_SET_MODE_AKMD2       _IOWR( BMA023_IOC_MAGIC, 10, int )
#define BMA023_IOC_GET_INITIAL_VALUE    _IOWR( BMA023_IOC_MAGIC, 11, bma023_convert_t )
#define BMA023_IOC_SET_CAL_VALUE        _IOWR( BMA023_IOC_MAGIC, 12, int )
#define BMA023_IOC_FREE_CAL_VALUE       _IOWR( BMA023_IOC_MAGIC, 13, int )


int bma023_open( struct inode *, struct file * ) ;
ssize_t bma023_read( struct file *, char*, size_t, loff_t ) ;
ssize_t bma023_write( struct file *, char*, size_t, loff_t ) ;
int bma023_release( struct inode *, struct file * ) ;
int bma023_ioctl( struct inode *, struct file *, unsigned int, unsigned long ) ;

struct class *acc_class;

/* create bma023 object */
bma023_t bma023;

/* create bma023 registers object */
bma023regs_t bma023regs;

int bma023_status = 0 ;

int calibration = 0 ;

bma023acc_t acc ;
bma023acc_t latest_acc ;

void (*bma023_report_func)( bma023acc_t* ) ;

/* work struct */
static void work_function( struct work_struct* ) ;
static DECLARE_DELAYED_WORK( bma023_ws, work_function ) ;

/* input device, for input_report_abs() */
static struct input_dev* input_dev ;

struct file_operations bma023_fops =
{
	.owner   = THIS_MODULE,
	.open    = bma023_open,
	.ioctl   = bma023_ioctl,
	.release = bma023_release,
} ;

static struct miscdevice bma023_misc_device = 
{
    .minor  = MISC_DYNAMIC_MINOR,
    .name   = "accel",
    .fops   = &bma023_fops,
} ;

bma023_timer_t   bma023_timer =
{
    .polling_timer= NULL,
    .polling_time=  DEFAULT_POLLING_INTERVAL,
    .current_timer_state= TIMER_OFF, 
    .saved_timer_state=   TIMER_OFF, 
};

bma023_convert_t    bma023_convert =
{
//	.name= "bma023",
    .zero_g_offset= 0, 
    .divide_unit=   256,
    .axis= { 1, 1, 1 },
    .x_y_axis_changed= 0,
} ;

bma023acc_t     bma023_calibration =
{
    .x= 0,
    .y= 0,
    .z= 0,
} ;

void work_function( struct work_struct* unused )
{
    trace_in() ;
    
    if( bma023_read_accel_xyz( &acc) < 0 )
    {
        printk("%s: bma023_dev_get_acc failed", __FUNCTION__ );	
        trace_out() ;
        return ;
    }     
    
    if( bma023_report_func == NULL )
    {
        printk("%s: work_function: bma023_report_func is NULL", __FUNCTION__ );	
        trace_out() ;
        return ;
    }
    bma023_report_func( &acc ) ;

    bma023_timer.polling_timer->expires= get_jiffies_64() + bma023_timer.polling_time ;
    add_timer( bma023_timer.polling_timer ) ;

    trace_out() ;
}


int bma023_open (struct inode *inode, struct file *filp)
{
	trace_in() ;

	nonseekable_open( inode, filp ) ;

	trace_out(); 
	return 0;
}

int bma023_release (struct inode *inode, struct file *filp)
{
	trace_in() ;
	trace_out(); 
	return 0;
}

int bma023_ioctl(struct inode *inode, struct file *filp, unsigned int ioctl_num,  unsigned long arg)
{
	
	bma023acc_t accels;
	unsigned int arg_data; 
	int err = 0;

    trace_in() ;

    if( _IOC_TYPE( ioctl_num ) != BMA023_IOC_MAGIC ) {
    	printk( "%s, Inappropriate bma023 1 0x%x\n", __FUNCTION__, ioctl_num );
        trace_out() ;
        return -ENOTTY ;
    }

    if( _IOC_NR( ioctl_num ) > BMA023_IOC_NR_MAX ) {
    	printk( "%s, Inappropriate bma023 2 0x%x\n", __FUNCTION__, ioctl_num );
        trace_out() ;
        return -ENOTTY ;
    }
	
	switch( ioctl_num )
	{

        case BMA023_IOC_SET_CAL_VALUE:
            { 
                if( bma023_read_accel_xyz( &acc) < 0 )
                {
                    printk("%s: bma023_dev_get_acc failed", __FUNCTION__ );	
                    trace_out() ;
                    return ;
                }     

                bma023_calibration.x= acc.x ;
                bma023_calibration.y= acc.y ;
                bma023_calibration.z= acc.z - 256 ;

                calibration = TRUE ;
                printk( "Calibration Value [%d, %d, %d]\n",
                        bma023_calibration.x, 
                        bma023_calibration.y, 
                        bma023_calibration.z
                      ) ;

                err = bma023_set_operation_mode( ACCEL, CALIBRATION, calibration ) ;
            }
            break;
        case BMA023_IOC_FREE_CAL_VALUE:
            {
                calibration = FALSE ;
                bma023_calibration.x= 0 ;
                bma023_calibration.y= 0 ;
                bma023_calibration.z= 0 ;

                err = bma023_set_operation_mode( ACCEL, CALIBRATION, calibration ) ;

                printk( "Free Calibration Value\n" ); 
            }
            break ;
        case BMA023_IOC_GET_INITIAL_VALUE:  
            {
            	debug( "divide_unit= %d\n", bma023_convert.divide_unit ) ;
            	debug( "bma023_convert_t size= %d\n", sizeof(
            	bma023_convert_t ) ) ;
                if( copy_to_user( (bma023_convert_t*)arg, 
                            &bma023_convert, 
                            sizeof(bma023_convert_t) ) )
                {
                    err = -EFAULT;
                }   
                debug( "bma023 initialize value transferred to akmd2 or sensorhal, %d", err ) ;
            }
            break ;

		case BMA023_IOC_GET_ACC:
			{
				debug( "acc data x = %d  /  y =  %d  /  z = %d\n", acc.x, acc.y, acc.z );
				
				if( copy_to_user( (bma023acc_t*)arg, &acc, sizeof(bma023acc_t) ) )
				{
					err = -EFAULT;
				}   

			}
			break;
		
		case BMA023_IOC_SET_MODE:  
			{
				if( copy_from_user( (unsigned int*)&arg_data, (unsigned int*)arg, sizeof(unsigned int) ) ) {
					err = -EFAULT ;
				}
				else {
					err = bma023_set_operation_mode( ACCEL, arg_data, calibration ) ;
                }
			}
    		break;

		case BMA023_IOC_SET_MODE_AKMD2:  
			{
				if( copy_from_user( (unsigned int*)&arg_data, (unsigned int*)arg, sizeof(unsigned int) ) ) {
					err = -EFAULT ;
					return err ;
				}
				else {
					err = bma023_set_operation_mode( COMPASS, arg_data,	calibration ) ;
                }
            }
            break ;

		default : 
			break;
	}

	trace_out(); 
	return err;
}


void bma023_chip_init(void)
{
trace_in() ;
	/*assign register memory to bma023 object */
	bma023.image = &bma023regs;

	bma023.bma023_bus_write = i2c_acc_bma023_write;
	bma023.bma023_bus_read  = i2c_acc_bma023_read;

	/*call init function to set read write functions, read registers */
	bma023_init( &bma023 );

	/* from this point everything is prepared for sensor communication */


	/* set range to 2G mode, other constants: 
	 * 	   			4G: bma023_RANGE_4G, 
	 * 	    		8G: bma023_RANGE_8G */

	bma023_set_range(bma023_RANGE_2G); 

	/* set bandwidth to 25 HZ */
	bma023_set_bandwidth(bma023_BW_25HZ);
}

int bma023_timer_init( void )
{
    trace_in() ;

    bma023_timer.polling_timer= kmalloc( sizeof( struct timer_list ), GFP_KERNEL ) ;
    if( bma023_timer.polling_timer == NULL ) 
    {
        return -ENOMEM ;
    }

    memset( bma023_timer.polling_timer, 0, sizeof( struct timer_list ) ) ; 

    trace_out() ;

    return 0 ;
}

int bma023_timer_exit( void )
{
    trace_in() ;

    if( bma023_timer.polling_timer != NULL )
    {
        del_timer( bma023_timer.polling_timer ) ;
        kfree( bma023_timer.polling_timer ) ;
    }

    trace_out() ;

    return 0 ;
}

int bma023_timer_enable( unsigned long timeout ) 
{
    trace_in() ;

    if( bma023_timer.current_timer_state == TIMER_ON )
    {
        printk( "Timer ON already!!!\n" ) ;
        return bma023_timer.current_timer_state ;
    }   

    bma023_timer.polling_time= timeout ;

    init_timer( bma023_timer.polling_timer ) ;
    bma023_timer.polling_timer->expires=  get_jiffies_64() + timeout ;
    bma023_timer.polling_timer->data=    (unsigned long)&bma023_timer ;
    bma023_timer.polling_timer->function= bma023_timer_timeout ;

    add_timer( bma023_timer.polling_timer ) ;
    bma023_timer.current_timer_state= TIMER_ON ;

    printk( "bma023_timer_enable() Success!!!\n" ) ;

    trace_out() ;
    return bma023_timer.current_timer_state ;
}

int bma023_timer_disable( void )
{
    trace_in() ;
    if( bma023_timer.current_timer_state == TIMER_OFF )
    {
        printk( "Timer OFF already!!!\n" ) ;
        return bma023_timer.current_timer_state ;
    }   

    try_to_del_timer_sync( bma023_timer.polling_timer ) ;
    bma023_timer.current_timer_state= TIMER_OFF ;

    printk( "bma023_timer_disable() Success!!!\n" ) ;

    trace_out() ;
    return bma023_timer.current_timer_state ;
}

void bma023_timer_timeout( unsigned long dataAddr )
{
    trace_in() ;

    schedule_delayed_work( &bma023_ws, 0 ) ;

    trace_out() ;
}

unsigned long bma023_timer_get_polling_time( void )
{
	trace_in() ;

	trace_out() ;
	return bma023_timer.polling_time ;
}

void bma023_timer_set_polling_time( unsigned long timeout )
{
	trace_in() ;

	bma023_timer.polling_time= timeout ;

	trace_out() ;
}

void bma023_report_sensorhal( bma023acc_t* acc )
{
    trace_in() ;

/*
    input_report_abs( input_dev, ABS_X, latest_acc.x ) ;
    input_report_abs( input_dev, ABS_Y, latest_acc.y ) ;
    input_report_abs( input_dev, ABS_Z, latest_acc.z ) ;
    input_sync( input_dev ) ;
*/

#ifdef  CONFIG_ARCHER_TARGET_SK 
    #if (CONFIG_ARCHER_REV >= ARCHER_REV11)
    input_report_abs( input_dev, ABS_X, acc->x) ;
    input_report_abs( input_dev, ABS_Y, acc->y) ;
    input_report_abs( input_dev, ABS_Z, acc->z) ;
    input_sync( input_dev ) ;
    debug( "%d\t, %d\t, %d\n", acc->x, acc->y, acc->z ) ;
    #elif (CONFIG_ARCHER_REV == ARCHER_REV10)
    input_report_abs( input_dev, ABS_X, acc->x) ;
    input_report_abs( input_dev, ABS_Y, acc->y) ;
    input_report_abs( input_dev, ABS_Z, acc->z) ;
    input_sync( input_dev ) ;
    debug( "%d\t, %d\t, %d\n", acc->x, acc->y, acc->z ) ;
    #else 
    input_report_abs( input_dev, ABS_X, (acc->y)* -1 );
    input_report_abs( input_dev, ABS_Y, acc->x );
    input_report_abs( input_dev, ABS_Z, acc->z );
    input_sync( input_dev ) ;
    debug( "bma023_report_sensorhal:: %d\t, %d\t, %d\n", acc->y, acc->x, acc->z );
    #endif 
#else 
    input_report_abs( input_dev, ABS_X, acc->x) ;
    input_report_abs( input_dev, ABS_Y, acc->y) ;
    input_report_abs( input_dev, ABS_Z, acc->z) ;
    input_sync( input_dev ) ;

    debug( "%d\t, %d\t, %d\n", acc->x, acc->y, acc->z ) ;
#endif 

    trace_out() ;
}

void bma023_report_akmd2( bma023acc_t* acc )
{
    trace_in() ;

    latest_acc.x= acc->x ;
    latest_acc.y= acc->y ;
    latest_acc.z= acc->z ;

    trace_out() ;
}

void bma023_report_sensorhal_akmd2( bma023acc_t* acc )
{
	trace_in() ;

    input_report_abs( input_dev, ABS_X, acc->x) ;
    input_report_abs( input_dev, ABS_Y, acc->y) ;
    input_report_abs( input_dev, ABS_Z, acc->z) ;
    input_sync( input_dev ) ;

	trace_out() ;
}

void bma023_report_calibration( bma023acc_t* acc )
{
	trace_in() ;

    latest_acc.x= acc->x - bma023_calibration.x ;
    latest_acc.y= acc->y - bma023_calibration.y ;
    latest_acc.z= acc->z - bma023_calibration.z ;

    input_report_abs( input_dev, ABS_X, latest_acc.x )  ;
    input_report_abs( input_dev, ABS_Y, latest_acc.y ) ;
    input_report_abs( input_dev, ABS_Z, latest_acc.z ) ;
    input_sync( input_dev ) ;

	trace_out() ;
}

int __init bma023_driver_init(void)
{
    int ret;

    trace_in() ;

    /* Add the i2c driver */ 
	if( ( ret = bma023_i2c_drv_init() < 0 ) ) {
		goto MISC_IRQ_DREG ;
    }

    /* bma023 register setting */
	bma023_chip_init();

    /* Add the input device driver */
    input_dev= input_allocate_device() ;
    if( !input_dev ) {
        error( "Input_allocation_device failed!!!" ) ;
        return -ENODEV ;
    }

    set_bit( EV_ABS, input_dev->evbit ) ;
    set_bit( EV_SYN, input_dev->evbit ) ;

    input_set_abs_params( input_dev, ABS_X, 0, 4095, 0, 0 ) ;
    input_set_abs_params( input_dev, ABS_Y, 0, 4095, 0, 0 ) ;
    input_set_abs_params( input_dev, ABS_Z, 0, 4095, 0, 0 ) ;

    input_dev->name = "accel" ;

    ret = input_register_device( input_dev ) ;
    if( ret ) {
        error( "Unable to register input device: %s\n", input_dev->name ) ;
        return ret ;
    }

    /* misc device registration */
    if( ( ret = misc_register( &bma023_misc_device ) ) < 0 ) {
    	error( "bma023_driver_init misc_register failed" ) ;
    }
    
    /* connect function pointer for report forcely */
    bma023_report_func = NULL ;

    /* init work function */
    INIT_DELAYED_WORK( &bma023_ws, (void(*)(struct work_struct*))work_function ) ;

    /* Timer init */
    bma023_timer_init() ;


MISC_IRQ_DREG:

    trace_out(); 
    return 0;
}

void __exit bma023_driver_exit( void )
{
	trace_in() ;

	bma023_i2c_drv_exit();

	input_unregister_device( input_dev ) ;
	misc_deregister( &bma023_misc_device ) ;
	bma023_timer_exit() ;

	trace_out() ;
}

module_init(bma023_driver_init);
module_exit(bma023_driver_exit);

MODULE_AUTHOR("joon.c.baek <joon.c.baek@samsung.com");
MODULE_DESCRIPTION("BMA023 accel driver");
MODULE_LICENSE("GPL") ;
