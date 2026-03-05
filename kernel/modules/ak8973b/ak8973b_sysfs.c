/*
 * sysfs.c 
 *
 * Description: This file implements the sysfs interface
 *
 * Author: Varun Mahajan <m.varun@samsung.com>
 */

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/err.h>
#include <linux/input.h>

#ifdef CONFIG_MACH_OSCAR
#include <linux/sensors_core.h>
#endif

#include "ak8973b_sysfs.h"
#include "ak8973b.h"
#include "ak8973b_dev.h"
#include "ak8973b_i2c.h"
#include "common.h"

/* ak8973b driver status */
#define ACCEL           0
#define COMPASS         1

#define STANDBY         0
#define NORMAL          1

#define STANDBY         0
#define ONLYACCEL       1
#define ONLYCOMPASS     2
#define ACCELCOMPASS    3

/*output values*/
#define ak8973b_SYSFS_POLLING_ON		0
#define ak8973b_SYSFS_POLLING_OFF		1

/*input values*/
#define ak8973b_SYSFS_START_POLLING	2
#define ak8973b_SYSFS_STOP_POLLING	3

/*error*/
#define ak8973b_SYSFS_ERROR              -1	// ryun 20091031


#if defined(CONFIG_SENSORS_SUPPORT_OMS)

/*extern functions*/
int ak8973b_sysfs_init(struct sensors_dev *);
void ak8973b_sysfs_exit(struct sensors_dev *);

/* extern functions */
extern void ak8973b_start_thread(void);
extern void ak8973b_stop_thread(void);
extern AK8973B_internal_state_t ak8973b_state;

/*static functions*/
static ssize_t ak8973b_name_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_vendor_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_type_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_switch_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );
static ssize_t ak8973b_threshold_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );
static ssize_t ak8973b_interval_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );
static ssize_t ak8973b_adjust_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_version_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_maxrange_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_resolution_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_current_show(struct device *dev, struct device_attribute *attr, char *buf);

/*attributes*/
static struct device_attribute attrs[] = {
    {
        .attr.name = "name",
        .attr.mode = 0444,
        .show      = ak8973b_name_show,
        .store     = NULL,
    },
    {
        .attr.name = "vendor",
        .attr.mode = 0444,
        .show      = ak8973b_vendor_show,
        .store     = NULL,
    },
    {
        .attr.name = "type",
        .attr.mode = 0444,
        .show      = ak8973b_type_show,
        .store     = NULL,
    },
    {
        .attr.name = "switch",
        .attr.mode = 0666,
        .show      = ak8973b_switch_show,
        .store     = ak8973b_switch_store,
    },
    {
        .attr.name = "threshold",
        .attr.mode = 0666,
        .show      = ak8973b_threshold_show,
        .store     = ak8973b_threshold_store,
    },
    {
        .attr.name = "interval",
        .attr.mode = 0666,
        .show      = ak8973b_interval_show,
        .store     = ak8973b_interval_store,
    },
   {
        .attr.name = "adj",
        .attr.mode = 0444,
        .show      = ak8973b_adjust_show,
        .store     = NULL,
    },
    {
        .attr.name = "version",
        .attr.mode = 0444,
        .show      = ak8973b_version_show,
        .store     = NULL,
    },
    {
        .attr.name = "maxrange",
        .attr.mode = 0444,
        .show      = ak8973b_maxrange_show,
        .store     = NULL,
    },
    {
        .attr.name = "resolution",
        .attr.mode = 0444,
        .show      = ak8973b_resolution_show,
        .store     = NULL,
    },
    {
        .attr.name = "current",
        .attr.mode = 0444,
        .show      = ak8973b_current_show,
        .store     = NULL,
    },
};

int atoi( const char* ) ;
/*****************************************************************************/
/*****************************************************************************/
int ak8973b_sysfs_init(struct sensors_dev *sdev)
{
    trace_in();

    sensors_register(NULL, sdev->dev, attrs, sizeof(attrs)/sizeof(struct device_attribute), sdev);

    trace_out();
    return 0;
}	

void ak8973b_sysfs_exit(struct sensors_dev *sdev)
{
    trace_in();
    trace_out();
}	

static ssize_t 
ak8973b_name_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0 ;
    char* str= "magnetic" ;
 
    trace_in();

    debug("ak8973b_name: %s", buf );
    ret = snprintf(buf, PAGE_SIZE, "%s\n", str );

    trace_out();
    return ret;
}


static ssize_t 
ak8973b_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    char* str= "AsahiKasei" ;
  
    trace_in();

    debug("ak8973b_vendor: %s", buf);
    ret = snprintf(buf, PAGE_SIZE, "%s\n", str );

    trace_out();
    return ret;
}
 

static ssize_t 
ak8973b_type_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    u16 type;
  
    trace_in();

    type= 0x02 ;	// magnetic sensor
    debug("ak8973b_type: %d", type);
    ret = snprintf(buf, PAGE_SIZE, "%d\n", type );
 
    trace_out();
    return ret;
}
 

static ssize_t 
ak8973b_switch_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    char* str_normal = "on" ;
    char* str_standby = "off" ;
  
    trace_in();

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, ak8973b_state.power_state);
    if( ak8973b_state.power_state == POWER_OFF ) {
        ret = snprintf(buf, PAGE_SIZE, "%s\n", str_standby );
    } 
    else if( ak8973b_state.power_state == POWER_ON ) {
        ret = snprintf(buf, PAGE_SIZE, "%s\n", str_normal );
    }
    else {
        printk( "%s, unknown status check it!!!\n", __FUNCTION__ ) ;
        ret= -1 ;
    }
 
    trace_out();
    return ret;
}
 
static ssize_t 
ak8973b_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    ssize_t ret ;
    char* operation ;

    trace_in() ;

    printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);
    operation= (char*)kmalloc( sizeof(char)*4, GFP_KERNEL ) ;

    sscanf( buf, "%s", operation ) ;
    debug( "%s", operation ) ;

    ret = strncmp( operation, "off", 3 ) ;
    if( !ret ) {
        ak8973b_state.power_state = POWER_OFF;
	clear_bit(AK8973B_NEWDATA, &ak8973b_state.state);
	clear_bit(AK8973B_ESTIMATING, &ak8973b_state.state);
//	ak8973b_stop_thread();
	printk("ECOMPASS: STOPPED FROM SYSFS!\n");
    }
    else {
        ret= strncmp( operation, "on", 2 ) ;
        if( !ret ) {
		ak8973b_state.power_state = POWER_ON;
		clear_bit(AK8973B_NEWDATA, &ak8973b_state.state);
		clear_bit(AK8973B_ESTIMATING, &ak8973b_state.state);
//		ak8973b_start_thread();
		printk("ECOMPASS: STARTED FROM SYSFS\n");
	}
    }

    kfree( operation ) ;

    trace_out() ;
    return count ;
}

static ssize_t 
ak8973b_threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
  
    trace_in();

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, ak8973b_state.threshold);
    ret = snprintf(buf, PAGE_SIZE, "%d\n", ak8973b_state.threshold );
 
    trace_out();
    return ret;
}
 
 
static ssize_t 
ak8973b_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    char* str ;
    trace_in() ;

    str= (char*)kmalloc( sizeof(char)*4, GFP_KERNEL ) ;

    sscanf( buf, "%s", str ) ;
    debug( "%s", str ) ;

    ak8973b_state.threshold = atoi( str ) ;
    printk( "[SENSOR][SYSFS] %s: %d\n", __func__, ak8973b_state.threshold ) ; 

    kfree( str ) ;
    
    trace_out() ;
    return count ; 
}


static ssize_t 
ak8973b_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret= 0;
    unsigned long polling_time  = ak8973b_state.polling_interval;
  
    trace_in();

    printk("[SENSOR][SYSFS] %s: %ld\n", __func__, polling_time);
    ret = snprintf(buf, PAGE_SIZE, "%ld\n", polling_time );
 
    trace_out();
    return ret;
}
 
static ssize_t 
ak8973b_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    char* str ;
    unsigned long polling_time ;
    
    trace_in() ;

    str= (char*)kmalloc( sizeof(char)*128, GFP_KERNEL ) ;
    sscanf( buf, "%s", str ) ;
    debug( "%s", str ) ;

    polling_time = atoi( str ) ;
    printk("[SENSOR][SYSFS] %s: %ld\n", __func__, polling_time );

    if(polling_time > 0)
	ak8973b_state.polling_interval = polling_time;

    kfree(str);
    trace_out() ;
    return count; 
}


static ssize_t 
ak8973b_adjust_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret= 0 ;
    char buffer[RBUFF_SIZE + 1];

    trace_in() ;

    ret = AKECS_SetE2PRead();
    if (ret < 0) 
    {
        printk("[SENSOR][SYSFS] %s: AKECS_SetE2PRead error![%d]\n", __func__, ret); 
    	return ret;
    }

    memset(buffer, 0, RBUFF_SIZE + 1);
    buffer[0] = AKECS_EEP_EHXGA;

    ret =  AKI2C_RxData(buffer, 3);
    if (ret < 0) 
    {
        printk("[SENSOR][SYSFS] %s: AKI2C_RxData error![%d]\n", __func__, ret);
    	return ret;
    }

    // now go into power down mode
    ret = AKECS_PowerDown();
    if (ret < 0)
    {
        printk("[SENSOR][SYSFS] %s: AKECS_PowerDown error![%d]\n", __func__, ret);
        return ret;
    }

    printk("[SENSOR][SYSFS] %s: %d %d %d\n", __func__, buffer[0], buffer[1], buffer[2]);
    ret = snprintf(buf, PAGE_SIZE, "%d %d %d\n", buffer[0], buffer[1], buffer[2]);

    trace_out();
    return ret;
}

static ssize_t ak8973b_version_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();
    ret = snprintf(buf, PAGE_SIZE, "1.0\n");

    trace_out();

    return ret;
}

static ssize_t ak8973b_maxrange_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();
    ret = snprintf(buf, PAGE_SIZE, "255\n");

    trace_out();

    return ret;
}

static ssize_t ak8973b_resolution_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();
    ret = snprintf(buf, PAGE_SIZE, "1\n");

    trace_out();

    return ret;
}

static ssize_t ak8973b_current_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();
    ret = snprintf(buf, PAGE_SIZE, "1\n");

    trace_out();

    return ret;
}

int atoi( const char* name )
{
    int value  = 0;
	
    trace_in() ;

    for( ; *name >= '0' && *name <= '9'; name++ ) {
        switch( *name ) {
            case '0'...'9':
                value= 10 * value + ( *name - '0' ) ;
            break ;
            default:
                break ;
        }
    }
    
    debug("%d\n", value);
    trace_out() ;
    return value ;
}

#endif	// CONFIG_SENSORS_SUPPORT_OMS
