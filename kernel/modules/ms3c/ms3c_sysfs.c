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

#include "ms3c_dev.h"
#include "common.h"

/* ms3c driver status */
#define STANDBY         0
#define NORMAL          1

#if defined(CONFIG_SENSORS_CORE)
#include <linux/sensors_core.h>

/*extern functions*/
int ms3c_sysfs_init(struct sensors_dev *);
int ms3c_sysfs_exit(struct sensors_dev *);

/*static functions*/
static ssize_t ms3c_name_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ms3c_vendor_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ms3c_type_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ms3c_switch_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ms3c_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );

static ssize_t ms3c_threshold_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ms3c_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );

static ssize_t ms3c_interval_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ms3c_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );

struct ms3c_status_t {
	int power_state;
	unsigned long threshold;
	unsigned long interval;
};

struct ms3c_status_t ms3c_status = {
	.power_state = STANDBY,
	.threshold = 0,
	.interval = 0,
};

/*attributes*/
static struct device_attribute attrs[6] = {
    {
        .attr.name = "name",
        .attr.mode = 0444,
        .show      = ms3c_name_show,
        .store     = NULL,
    },
    {
        .attr.name = "vendor",
        .attr.mode = 0444,
        .show      = ms3c_vendor_show,
        .store     = NULL,
    },
    {
        .attr.name = "type",
        .attr.mode = 0444,
        .show      = ms3c_type_show,
        .store     = NULL,
    },
    {
        .attr.name = "switch",
        .attr.mode = 0666,
        .show      = ms3c_switch_show,
        .store     = ms3c_switch_store,
    },
    {
        .attr.name = "threshold",
        .attr.mode = 0666,
        .show      = ms3c_threshold_show,
        .store     = ms3c_threshold_store,
    },
    {
        .attr.name = "interval",
        .attr.mode = 0666,
        .show      = ms3c_interval_show,
        .store     = ms3c_interval_store,
    },
};

int atoi( const char* ) ;
/*****************************************************************************/
/*****************************************************************************/

int ms3c_sysfs_init(struct sensors_dev *sdev)
{
    trace_in();

    sensors_register(NULL, sdev->dev, attrs, sizeof(attrs)/sizeof(struct device_attribute), sdev);

    trace_out();
    return 0;
}	

int ms3c_sysfs_exit(struct sensors_dev *sdev)
{
    trace_in();
    sensors_unregister(sdev);
    trace_out();
    return 0;
}	

static ssize_t ms3c_name_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0 ;
    char* str= "ms3c" ;
 
    trace_in();

    debug("ms3c_name: %s", buf );
    ret = sprintf(buf, "%s\n", str );

    trace_out();
    return ret;
}


static ssize_t ms3c_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    char* str= "Yamaha" ;
  
    trace_in();

    debug("ms3c_vendor: %s", buf);
    ret = sprintf(buf, "%s\n", str );

    trace_out();
    return ret;
}
 

static ssize_t ms3c_type_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    u16 type;
  
    trace_in();

    type= 0x02;
    debug("ms3c_type: %d", type);
    ret = sprintf(buf, "%d\n", type );
 
    trace_out();
    return ret;
}
 

static ssize_t ms3c_switch_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    int status ;
    char* str_normal = "on" ;
    char* str_standby = "off" ;
  
    trace_in();
    status= ms3c_status.power_state ;

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, status);

    if( status == STANDBY ) {
        ret = sprintf(buf, "%s\n", str_standby );
    } 
    else if( status == NORMAL ) {
        ret = sprintf(buf, "%s\n", str_normal );
    }
    else {
        printk( "%s, unknown status check it!!!\n", __FUNCTION__ ) ;
        ret= -1 ;
    }
 
    trace_out();
    return ret;
}
 
static ssize_t ms3c_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    ssize_t ret = 0;
    int status;

    trace_in();
	
    printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);

    status= ms3c_status.power_state;

    if( status == NORMAL ) {
        ret= strncmp( buf, "off", 3 );
        if( !ret ) {
            debug( "status is NORMAL, ret= %d", ret );
            ms3c_status.power_state = STANDBY;
        }
    }
    else if( status == STANDBY ) 
    {
        ret= strncmp( buf, "on", 2 );
        if( !ret ) {
            debug( "status is STANDBY, ret= %d", ret );
            ms3c_status.power_state = NORMAL;
        }
    }
    else {
        printk( "%s, !!! illigal input statement!!! status= %d\n",
        __FUNCTION__, status );
    }

    trace_out();

    return ret ? ret : count;
}

static ssize_t ms3c_threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    unsigned short threshold;
  
    trace_in();

    threshold = ms3c_status.threshold;

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, threshold);

    ret = sprintf(buf, "%d\n", threshold );
 
    trace_out();
    return ret;
}
 
 
static ssize_t ms3c_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    int operation ;
    trace_in() ;

    operation = atoi( buf ) ;
    debug( "%d", operation ) ; 

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, operation);
    ms3c_status.threshold = operation;

    trace_out() ;
    return count ; 
}


static ssize_t 
ms3c_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret= 0;
    unsigned long polling_time ;
  
    trace_in();

    polling_time= ms3c_status.interval; 
    
    printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);

    ret = sprintf(buf, "%lu\n", polling_time );
 
    trace_out();
    return ret;
}
 
static ssize_t ms3c_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    unsigned long polling_time ;

    trace_in() ;

    polling_time= atoi( buf ) ;

    printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);

    ms3c_status.interval = polling_time;
    
    trace_out();
    return count ; 
}

int atoi( const char* name )
{
    int value = 0;
	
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
    
    debug(" %d\n", value);

    trace_out() ;
    return value ;
}

#endif	// CONFIG_SENSORS_CORE
