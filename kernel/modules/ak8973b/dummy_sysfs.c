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

#include "dummy_sysfs.h"
#include "ak8973b.h"
#include "common.h"

#define STANDBY         0
#define NORMAL          1

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
int ak8973b_dummy_sysfs_init(struct sensors_dev *);
void ak8973b_dummy_sysfs_exit(struct sensors_dev *);


/*static functions*/
static ssize_t ak8973b_dummy_name_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_vendor_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_type_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_switch_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );
static ssize_t ak8973b_dummy_threshold_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );
static ssize_t ak8973b_dummy_interval_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count );
static ssize_t ak8973b_dummy_version_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_maxrange_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_resolution_show(struct device *dev, struct device_attribute *attr, char *buf);
static ssize_t ak8973b_dummy_current_show(struct device *dev, struct device_attribute *attr, char *buf);


static struct device_attribute attrs_dummy[] = {
    {
        .attr.name = "name",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_name_show,
        .store     = NULL,
    },
    {
        .attr.name = "vendor",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_vendor_show,
        .store     = NULL,
    },
    {
        .attr.name = "type",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_type_show,
        .store     = NULL,
    },
    {
        .attr.name = "switch",
        .attr.mode = 0666,
        .show      = ak8973b_dummy_switch_show,
        .store     = ak8973b_dummy_switch_store,
    },
    {
        .attr.name = "threshold",
        .attr.mode = 0666,
        .show      = ak8973b_dummy_threshold_show,
        .store     = ak8973b_dummy_threshold_store,
    },
    {
        .attr.name = "interval",
        .attr.mode = 0666,
        .show      = ak8973b_dummy_interval_show,
        .store     = ak8973b_dummy_interval_store,
    },
    {
        .attr.name = "version",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_version_show,
        .store     = NULL,
    },
    {
        .attr.name = "maxrange",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_maxrange_show,
        .store     = NULL,
    },
    {
        .attr.name = "resolution",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_resolution_show,
        .store     = NULL,
    },
    {
        .attr.name = "current",
        .attr.mode = 0444,
        .show      = ak8973b_dummy_current_show,
        .store     = NULL,
    },
};

static Orientation_state_t orientation_state = {
	.power_state = STANDBY,
};

int atoi_dummy( const char* ) ;
/*****************************************************************************/
/*****************************************************************************/
int ak8973b_dummy_sysfs_init(struct sensors_dev *sdev)
{
    trace_in();

    sensors_register(NULL, sdev->dev, attrs_dummy, sizeof(attrs_dummy)/sizeof(struct device_attribute), sdev);

    trace_out();
    return 0;
}	


void ak8973b_dummy_sysfs_exit(struct sensors_dev *sdev)
{
    trace_in();
    sensors_unregister(sdev);
    trace_out();
}	

static ssize_t 
ak8973b_dummy_name_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0 ;
    char* str = "orientation" ;
 
    trace_in();

    debug("ak8973b_dummy_name: %s", buf );
    ret = snprintf(buf, PAGE_SIZE, "%s\n", str );

    trace_out();
    return ret;
}


static ssize_t 
ak8973b_dummy_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    char* str= "AsahiKasei" ;
  
    trace_in();

    debug("ak8973b_dummy_vendor: %s", buf);
    ret = snprintf(buf, PAGE_SIZE, "%s\n", str );

    trace_out();
    return ret;
}
 

static ssize_t 
ak8973b_dummy_type_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    u16 type;
  
    trace_in();

    type = 0x03 ;	// orientation sensor
    debug("ak8973b_dummy_type: %d", type);
    ret = snprintf(buf, PAGE_SIZE, "%d\n", type );
 
    trace_out();
    return ret;
}
 

static ssize_t 
ak8973b_dummy_switch_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
    char* str_normal = "on" ;
    char* str_standby = "off" ;
  
    trace_in();

    printk("[SENSOR][SYSFS] %s: %d", __func__, orientation_state.power_state);

    if( orientation_state.power_state == STANDBY ) {
        ret = snprintf(buf, PAGE_SIZE, "%s\n", str_standby );
    } 
    else if( orientation_state.power_state == NORMAL ) {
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
ak8973b_dummy_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    ssize_t ret ;
    char* operation ;

    trace_in() ;

    printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);
    operation = (char*)kmalloc( sizeof(char)*4, GFP_KERNEL ) ;

    sscanf( buf, "%s", operation ) ;
    debug( "%s", operation ) ;

    if( orientation_state.power_state == NORMAL ) {
        ret = strncmp( operation, "off", 3 ) ;
        if( !ret ) {
            debug( "status is NORMAL, ret= %d", ret ) ;
            orientation_state.power_state = STANDBY;
        }
        else {
            ret = strncmp( operation, "on", 2 ) ;
            if( !ret ) {
                debug( "status is NORMAL, ret= %d", ret ) ;
                printk("%s, ak8973b_dummy running already!!!\n", __FUNCTION__ ) ;
            }
        }
    }
    else if( orientation_state.power_state == STANDBY ) 
    {
        ret= strncmp( operation, "on", 2 ) ;
        if( !ret ) {
            debug( "status is STANDBY, ret= %d", ret ) ;
            orientation_state.power_state = NORMAL;
        }
        else {
            ret = strncmp( operation, "off", 2 ) ;
            if( !ret ) {
                debug( "status is STANDBY, ret= %d", ret ) ;
                printk("%s, ak8973b_dummy stopped already!!!\n", __FUNCTION__ ) ;
            }
        }
    }

    kfree( operation ) ;

    trace_out() ;
    return count ;
}

static ssize_t 
ak8973b_dummy_threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret;
  
    trace_in();

    printk("[SENSOR][SYSFS] %s: %d", __func__, orientation_state.threshold);
    ret = snprintf(buf, PAGE_SIZE, "%d\n", orientation_state.threshold );
 
    trace_out();
    return ret;
}
 
 
static ssize_t 
ak8973b_dummy_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    char* str ;

    printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);
    trace_in() ;

    str= (char*)kmalloc( sizeof(char)*4, GFP_KERNEL ) ;

    sscanf( buf, "%s", str ) ;
    debug( "%s", str ) ;

    orientation_state.threshold = atoi_dummy( str ) ;
    debug( "%d", orientation_state.threshold ) ; 

    kfree( str ) ;

    trace_out() ;
    return count; 
}


static ssize_t 
ak8973b_dummy_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret= 0;
  
    trace_in();

    printk( "[SENSOR][SYSFS] %s: %d", __func__, orientation_state.polling_interval );
    ret = snprintf(buf, PAGE_SIZE, "%d\n", orientation_state.polling_interval );
 
    trace_out();
    return ret;
}
 
static ssize_t 
ak8973b_dummy_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
    char* str ;

    trace_in() ;

    printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);

    str = (char*)kmalloc( sizeof(char)*128, GFP_KERNEL ) ;
    sscanf( buf, "%s", str ) ;
    debug( "%s", str ) ;

    orientation_state.polling_interval = atoi_dummy( str ) ;
    debug("ak8973b_dummy_polling_time: %ld", orientation_state.polling_interval );

    kfree(str);

    trace_out() ;
    return count; 
}

static ssize_t ak8973b_dummy_version_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();

    ret = snprintf(buf, PAGE_SIZE, "1.0\n");

    trace_out();

    return ret;
}

static ssize_t ak8973b_dummy_maxrange_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();

    ret = snprintf(buf, PAGE_SIZE, "359\n");

    trace_out();

    return ret;
}

static ssize_t ak8973b_dummy_resolution_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();

    ret = snprintf(buf, PAGE_SIZE, "1\n");

    trace_out();

    return ret;
}

static ssize_t ak8973b_dummy_current_show(struct device *dev, struct device_attribute *attr, char *buf)
{
    ssize_t ret = 0;

    trace_in();

    ret = snprintf(buf, PAGE_SIZE, "1\n");

    trace_out();

    return ret;
}

int atoi_dummy( const char* name )
{
    int value = 0;
	
    trace_in() ;

    for( ; *name >= '0' && *name <= '9'; name++ ) {
        switch( *name ) {
            case '0'...'9':
                value = 10 * value + ( *name - '0' ) ;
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

