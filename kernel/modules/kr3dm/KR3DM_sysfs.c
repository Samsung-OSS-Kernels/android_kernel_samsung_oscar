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

#include "KR3DM_sysfs.h"
#include "KR3DM_dev.h"
#include "common.h"

/* KR3DM driver status */
#define ACCEL           0
#define COMPASS         1

#define STANDBY         0
#define NORMAL          1

#define STANDBY         0
#define ONLYACCEL       1
#define ONLYCOMPASS     2
#define ACCELCOMPASS    3

/*output values*/
#define KR3DM_SYSFS_POLLING_ON		0
#define KR3DM_SYSFS_POLLING_OFF		1

/*input values*/
#define KR3DM_SYSFS_START_POLLING	2
#define KR3DM_SYSFS_STOP_POLLING	3

/*error*/
#define KR3DM_SYSFS_ERROR              -1	// ryun 20091031

#if defined(CONFIG_SENSORS_CORE)

#include <linux/sensors_core.h>

/*extern functions*/
int KR3DM_sysfs_init(struct sensors_dev *);
void KR3DM_sysfs_exit(struct sensors_dev *);

/*static functions*/
static ssize_t KR3DM_name_show(struct device *dev, struct device_attribute *attr, char *buf);

static ssize_t KR3DM_vendor_show(struct device *dev, struct device_attribute *attr, char *buf);

static ssize_t KR3DM_type_show(struct device *dev, struct device_attribute *attr, char *buf);

static ssize_t KR3DM_switch_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t KR3DM_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );

static ssize_t KR3DM_threshold_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t KR3DM_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );

static ssize_t KR3DM_interval_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t KR3DM_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );

static ssize_t KR3DM_calibrate_store(struct device *dev, struct device_attribute *attr,
                    const char *buf, size_t count);

static ssize_t KR3DM_data_show(struct device *dev, struct device_attribute *attr, char *buf);

/*attributes*/

static struct device_attribute attrs[8] = {
    {
        .attr.name = "name",
        .attr.mode = 0444,
        .show      = KR3DM_name_show,
        .store     = NULL,
    },
    {
        .attr.name = "vendor",
        .attr.mode = 0444,
        .show      = KR3DM_vendor_show,
        .store     = NULL,
    },
    {
        .attr.name = "type",
        .attr.mode = 0444,
        .show      = KR3DM_type_show,
        .store     = NULL,
    },
    {
        .attr.name = "switch",
        .attr.mode = 0666,
        .show      = KR3DM_switch_show,
        .store     = KR3DM_switch_store,
    },
    {
        .attr.name = "threshold",
        .attr.mode = 0666,
        .show      = KR3DM_threshold_show,
        .store     = KR3DM_threshold_store,
    },
    {
        .attr.name = "interval",
        .attr.mode = 0666,
        .show      = KR3DM_interval_show,
        .store     = KR3DM_interval_store,
    },
    {
        .attr.name = "calibrate",
        .attr.mode = 0222,
        .show      = NULL,
        .store     = KR3DM_calibrate_store,
    },
    {
        .attr.name = "data",
        .attr.mode = 0444,
        .show      = KR3DM_data_show,
        .store     = NULL,
    },
};

int atoi( const char* ) ;
/*****************************************************************************/
/*****************************************************************************/

int KR3DM_sysfs_init(struct sensors_dev *sdev)
{
    trace_in();

    sensors_register(NULL, sdev->dev, attrs, sizeof(attrs)/sizeof(struct device_attribute), sdev);

    trace_out();
    return 0;
}	

void KR3DM_sysfs_exit(struct sensors_dev *sdev)
{
    trace_in();
    sensors_unregister(sdev);
    trace_out();
}	

static ssize_t KR3DM_name_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0 ;
    char* str= "gsensor" ;
 
    trace_in();

    debug("KR3DM_name: %s", buf );
    ret = sprintf(buf, "%s\n", str );

    trace_out();
    return ret;
}


static ssize_t KR3DM_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    char* str= "samsung" ;
  
    trace_in();

    debug("KR3DM_vendor: %s", buf);
    ret = sprintf(buf, "%s\n", str );

    trace_out();
    return ret;
}
 

static ssize_t KR3DM_type_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    u16 type;
  
    trace_in();

    type= 0x01 ;
    debug("KR3DM_type: %d", type);
    ret = sprintf(buf, "%d\n", type );
 
    trace_out();
    return ret;
}
 

static ssize_t KR3DM_switch_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    int status ;
    char* str_normal = "on" ;
    char* str_standby = "off" ;
  
    trace_in();
    status= KR3DM_dev_get_status() ;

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
 
static ssize_t KR3DM_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    ssize_t ret = 0 ;
    int status ;

    trace_in() ;
	
    printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);

    status= KR3DM_dev_get_status() ;

    if( status == NORMAL ) {
        ret= strncmp( buf, "off", 3 ) ;
        if( !ret ) {
            debug( "status is NORMAL, ret= %d", ret ) ;
            KR3DM_dev_set_operation_mode( ACCEL, STANDBY  ) ;
        }
    }
    else if( status == STANDBY ) 
    {
        ret= strncmp( buf, "on", 2 ) ;
        if( !ret ) {
            debug( "status is STANDBY, ret= %d", ret ) ;
            KR3DM_dev_set_operation_mode( ACCEL, NORMAL ) ;
        }
    }
    else {
        printk( "%s, !!! illigal input statement!!! status= %d\n",
        __FUNCTION__, status ) ;
    }

    trace_out() ;
    return ret ? ret : count ;
}

static ssize_t KR3DM_threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    unsigned short threshold ;
  
    trace_in();

    threshold = KR3DM_dev_get_threshold() ;

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, threshold);

    ret = sprintf(buf, "%d\n", threshold );
 
    trace_out();
    return ret;
}
 
 
static ssize_t KR3DM_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    int operation ;
    trace_in() ;

    operation = atoi( buf ) ;
    debug( "%d", operation ) ; 

    printk("[SENSOR][SYSFS] %s: %d\n", __func__, operation);
    KR3DM_dev_set_threshold(operation);

    trace_out() ;
    return count ; 
}


static ssize_t KR3DM_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret= 0;
    unsigned long polling_time ;
  
    trace_in();

    polling_time= KR3DM_timer_get_polling_time() ; 
    
    printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);

    ret = snprintf(buf, PAGE_SIZE, "%ld\n", polling_time );
 
    trace_out();
    return ret;
}
 
static ssize_t KR3DM_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    unsigned long polling_time ;

    trace_in() ;

    polling_time= atoi( buf ) ;

    printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);

    KR3DM_timer_set_polling_time( polling_time ) ;
    
    trace_out() ;
    return count ; 
}

static ssize_t KR3DM_calibrate_store(struct device *dev, struct device_attribute *attr,
                    const char *buf, size_t count)
{
    KR3DM_calibrate();
    return count;
}

static ssize_t KR3DM_data_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;
    KR3DM_acc_t acc;

    KR3DM_dev_get_acc(&acc);

    ret = sprintf(buf, "%d,%d,%d\n", acc.X_acc, acc.Y_acc, acc.Z_acc);

    return ret;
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
