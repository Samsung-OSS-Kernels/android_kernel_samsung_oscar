/*
 * sysfs.c 
 * Description: This file implements the sysfs interface
 * Author: Steve Kang <ss75.kang@samsung.com>
 */

#include <linux/device.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/err.h>
#include <linux/input.h>

#include <linux/sensors_core.h>

#include "CM3623.h"

#define MAKE_SHOW_ATTR(name)	\
	static ssize_t name##_show(struct device *dev, struct device_attribute *attr, char *buf)

#define MAKE_STORE_ATTR(name)	\
	static ssize_t name##_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t count)

/*extern functions*/
extern CM3623_dev_t CM3623_dev;

int proximity_sysfs_init(struct sensors_dev *);
void proximity_sysfs_exit(struct sensors_dev *);

int light_sensor_sysfs_init(struct sensors_dev *);
void light_sensor_sysfs_exit(struct sensors_dev *);

/* function for proximity */
MAKE_SHOW_ATTR(proximity_name);
MAKE_SHOW_ATTR(proximity_vendor);
MAKE_SHOW_ATTR(proximity_type);

MAKE_SHOW_ATTR(proximity_switch);
MAKE_STORE_ATTR(proximity_switch);

MAKE_SHOW_ATTR(proximity_threshold);
MAKE_STORE_ATTR(proximity_threshold);

MAKE_SHOW_ATTR(proximity_interval);
MAKE_STORE_ATTR(proximity_interval);

MAKE_SHOW_ATTR(proximity_state);

MAKE_SHOW_ATTR(proximity_itparam);
MAKE_STORE_ATTR(proximity_itparam);

/* function for light sensor */
MAKE_SHOW_ATTR(light_sensor_name);
MAKE_SHOW_ATTR(light_sensor_vendor);
MAKE_SHOW_ATTR(light_sensor_type);

MAKE_SHOW_ATTR(light_sensor_switch);
MAKE_STORE_ATTR(light_sensor_switch);

MAKE_SHOW_ATTR(light_sensor_threshold);
MAKE_STORE_ATTR(light_sensor_threshold);

MAKE_SHOW_ATTR(light_sensor_interval);
MAKE_STORE_ATTR(light_sensor_interval);

MAKE_SHOW_ATTR(light_sensor_state);

static struct device_attribute proximity_attrs[8] = {
	{
		.attr.name = "name",
		.attr.mode = 0444,
		.show      = proximity_name_show,
		.store     = NULL,
	},
	{
		.attr.name = "vendor",
		.attr.mode = 0444,
		.show      = proximity_vendor_show,
		.store     = NULL,
	},
	{
		.attr.name = "type",
		.attr.mode = 0444,
		.show      = proximity_type_show,
		.store     = NULL,
	},
	{
		.attr.name = "state",
		.attr.mode = 0444,
		.show      = proximity_state_show,
		.store     = NULL,
	},
	{
		.attr.name = "switch",
		.attr.mode = 0666,
		.show      = proximity_switch_show,
		.store     = proximity_switch_store,
	},
	{
		.attr.name = "threshold",
		.attr.mode = 0666,
		.show      = proximity_threshold_show,
		.store     = proximity_threshold_store,
	},
	{
		.attr.name = "interval",
		.attr.mode = 0666,
		.show      = proximity_interval_show,
		.store     = proximity_interval_store,
	},
	{
		.attr.name = "itparam",
		.attr.mode = 0666,
		.show      = proximity_itparam_show,
		.store     = proximity_itparam_store,
	},
};

static struct device_attribute light_sensor_attrs[7] = {
	{
		.attr.name = "name",
		.attr.mode = 0444,
		.show      = light_sensor_name_show,
		.store     = NULL,
	},
	{
		.attr.name = "vendor",
		.attr.mode = 0444,
		.show      = light_sensor_vendor_show,
		.store     = NULL,
	},
	{
		.attr.name = "type",
		.attr.mode = 0444,
		.show      = light_sensor_type_show,
		.store     = NULL,
	},
	{
		.attr.name = "state",
		.attr.mode = 0444,
		.show      = light_sensor_state_show,
		.store     = NULL,
	},
	{
		.attr.name = "switch",
		.attr.mode = 0666,
		.show      = light_sensor_switch_show,
		.store     = light_sensor_switch_store,
	},
	{
		.attr.name = "threshold",
		.attr.mode = 0666,
		.show      = light_sensor_threshold_show,
		.store     = light_sensor_threshold_store,
	},
	{
		.attr.name = "interval",
		.attr.mode = 0666,
		.show      = light_sensor_interval_show,
		.store     = light_sensor_interval_store,
	}
};
int atoi( const char* ) ;
/*****************************************************************************/
/*****************************************************************************/

int proximity_sysfs_init(struct sensors_dev *sdev)
{
	ENTER_FUNC();
	
	sensors_register(NULL, sdev->dev, proximity_attrs, 
			 sizeof(proximity_attrs)/sizeof(struct device_attribute), sdev);
	
	LEAVE_FUNC();
	return 0;
}	

void proximity_sysfs_exit(struct sensors_dev *sdev)
{
	ENTER_FUNC();
	sensors_unregister(sdev);
	LEAVE_FUNC();
}	

int light_sensor_sysfs_init(struct sensors_dev *sdev)
{
	ENTER_FUNC();
	
	sensors_register(NULL, sdev->dev, light_sensor_attrs, 
			 sizeof(light_sensor_attrs)/sizeof(struct device_attribute), sdev);
	
	LEAVE_FUNC();
	return 0;
}	

void light_sensor_sysfs_exit(struct sensors_dev *sdev)
{
	ENTER_FUNC();
	sensors_unregister(sdev);
	LEAVE_FUNC();
}	
static ssize_t proximity_name_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret = 0;
	char* str= "psensor";
	
	ENTER_FUNC();
	
	ret = sprintf(buf, "%s\n", str );
	
	LEAVE_FUNC();
	return ret;
}


static ssize_t proximity_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	char* str= "Yamaha";
	
	ENTER_FUNC();
	
	ret = sprintf(buf, "%s\n", str );
	
	LEAVE_FUNC();
	return ret;
}
 

static ssize_t proximity_type_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	u16 type;
	
	ENTER_FUNC();
	
	type= 0x08;
	ret = sprintf(buf, "%d\n", type );
	
	LEAVE_FUNC();
	return ret;
}
 
static ssize_t proximity_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	
	ret = sprintf(buf, "%d\n", CM3623_dev.ps_data);
	
	return ret;
}

static ssize_t proximity_switch_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	int status;
	char* str_normal = "on";
	char* str_standby = "off";
	
	ENTER_FUNC();
	status = CM3623_dev.power_state[INDEX_FOR_PS];
	
	printk("[SENSOR][SYSFS] %s: %d\n", __func__, status);
	
	if( status == POWER_OFF ) {
		ret = sprintf(buf, "%s\n", str_standby );
	} 
	else if( status == POWER_ON ) {
		ret = sprintf(buf, "%s\n", str_normal );
	}
	else {
		printk( "%s, unknown status check it!!!\n", __FUNCTION__ ) ;
		ret= -1 ;
	}
	
	LEAVE_FUNC();
	return ret;
}
 
static ssize_t proximity_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
	ssize_t ret = 0;
	int status;

	ENTER_FUNC() ;
	
	printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);
	
	status = CM3623_dev.power_state[INDEX_FOR_PS];
	
	if( status == POWER_ON ) {
		ret = strncmp( buf, "off", 3 ) ;
		if( !ret ) {
			CM3623_dev.power_state[INDEX_FOR_PS] = POWER_OFF;
			CM3623_dev.power_control[INDEX_FOR_PS](POWER_OFF);
		}
	}
	else if( status == POWER_OFF ) 
	{
		ret= strncmp( buf, "on", 2 ) ;
		if( !ret ) {
			CM3623_dev.power_state[INDEX_FOR_PS] = POWER_ON;
			CM3623_dev.power_control[INDEX_FOR_PS](POWER_ON);
		}
	}
	else {
		printk( "%s, !!! illigal input statement!!! status= %d\n", __FUNCTION__, status ) ;
	}
	
	LEAVE_FUNC() ;
	return ret ? ret : count ;
}

static ssize_t proximity_threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	unsigned short threshold ;
	
	ENTER_FUNC();
	
	threshold = CM3623_dev.threshold[INDEX_FOR_PS];
	
	printk("[SENSOR][SYSFS] %s: %d\n", __func__, threshold);
	
	ret = sprintf(buf, "%d\n", threshold );
	
	LEAVE_FUNC();
	return ret;
}
 
 
static ssize_t proximity_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
	int threshold;
	ENTER_FUNC();
	
	threshold = atoi( buf );
	
	printk("[SENSOR][SYSFS] %s: %d\n", __func__, threshold);
	CM3623_dev.threshold[INDEX_FOR_PS] = threshold;
	
	LEAVE_FUNC() ;
	return count ; 
}


static ssize_t proximity_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret= 0;
	unsigned long polling_time;
	
	ENTER_FUNC();
	
	polling_time = CM3623_dev.interval[INDEX_FOR_PS]; 
	
	printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);
	
	ret = sprintf(buf, "%lu\n", polling_time );
	
	LEAVE_FUNC();
	return ret;
}
 
static ssize_t proximity_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
	unsigned long polling_time;
	
	ENTER_FUNC();
	
	polling_time = atoi( buf );
	
	printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);
	
	CM3623_dev.interval[INDEX_FOR_PS] = polling_time;
	
	LEAVE_FUNC() ;
	return count ; 
}

static ssize_t proximity_itparam_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret = 0;
	unsigned long it_param = 0;

	ENTER_FUNC();
	
	it_param = test_bit(PS_INTEGRATION_TIME1, &(CM3623_dev.status[INDEX_FOR_PS])) << 1 |
		   test_bit(PS_INTEGRATION_TIME0, &(CM3623_dev.status[INDEX_FOR_PS]));
	
	ret = sprintf(buf, "%lu\n", it_param);

	LEAVE_FUNC();

	return ret;
}

static ssize_t proximity_itparam_store(struct device *dev, struct device_attribute *attr,
				       const char *buf, size_t count)
{
	unsigned long it_param = 0;
	ENTER_FUNC();

	it_param = atoi(buf);

	clear_bit(PS_INTEGRATION_TIME1, &(CM3623_dev.status[INDEX_FOR_PS]));
	clear_bit(PS_INTEGRATION_TIME0, &(CM3623_dev.status[INDEX_FOR_PS]));

	if(it_param & 0x02)
		set_bit(PS_INTEGRATION_TIME1, &(CM3623_dev.status[INDEX_FOR_PS] ));
	
	if(it_param & 0x01)
		set_bit(PS_INTEGRATION_TIME0, &(CM3623_dev.status[INDEX_FOR_PS]));

	if(CM3623_dev.power_state[INDEX_FOR_PS] == POWER_ON)
	{
		CM3623_dev.power_control[INDEX_FOR_PS](POWER_OFF);
		CM3623_dev.power_control[INDEX_FOR_PS](POWER_ON);
	}

	LEAVE_FUNC();

	return count;
}

static ssize_t light_sensor_name_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret = 0;
	char* str= "lsensor";
	
	ENTER_FUNC();
	
	ret = sprintf(buf, "%s\n", str );
	
	LEAVE_FUNC();
	return ret;
}


static ssize_t light_sensor_vendor_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	char* str= "Yamaha";
	
	ENTER_FUNC();
	
	ret = sprintf(buf, "%s\n", str );
	
	LEAVE_FUNC();
	return ret;
}
 

static ssize_t light_sensor_type_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	u16 type;
	
	ENTER_FUNC();
	
	type= 0x07;
	ret = sprintf(buf, "%d\n", type );
	
	LEAVE_FUNC();
	return ret;
}
 

static ssize_t light_sensor_state_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	
	ret = sprintf(buf, "%d\n", CM3623_dev.als_data );
	
	return ret;
}
 
static ssize_t light_sensor_switch_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	int status;
	char* str_normal = "on";
	char* str_standby = "off";
	
	ENTER_FUNC();
	status = CM3623_dev.power_state[INDEX_FOR_ALS];
	
	printk("[SENSOR][SYSFS] %s: %d\n", __func__, status);
	
	if( status == POWER_OFF ) {
		ret = sprintf(buf, "%s\n", str_standby );
	} 
	else if( status == POWER_ON ) {
		ret = sprintf(buf, "%s\n", str_normal );
	}
	else {
		printk( "%s, unknown status check it!!!\n", __FUNCTION__ ) ;
		ret= -1 ;
	}
	
	LEAVE_FUNC();
	return ret;
}
 
static ssize_t light_sensor_switch_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
	ssize_t ret = 0;
	int status;

	ENTER_FUNC() ;
	
	printk("[SENSOR][SYSFS] %s: %s\n", __func__, buf);
	
	status = CM3623_dev.power_state[INDEX_FOR_ALS];
	
	if( status == POWER_ON ) {
		ret = strncmp( buf, "off", 3 ) ;
		if( !ret ) {
			CM3623_dev.power_state[INDEX_FOR_ALS] = POWER_OFF;
			CM3623_dev.power_control[INDEX_FOR_ALS](POWER_OFF);
		}
	}
	else if( status == POWER_OFF ) 
	{
		ret= strncmp( buf, "on", 2 ) ;
		if( !ret ) {
			CM3623_dev.power_state[INDEX_FOR_ALS] = POWER_ON;
			CM3623_dev.power_control[INDEX_FOR_ALS](POWER_ON);
		}
	}
	else {
		printk( "%s, !!! illigal input statement!!! status= %d\n", __FUNCTION__, status ) ;
	}
	
	LEAVE_FUNC() ;
	return ret ? ret : count ;
}

static ssize_t light_sensor_threshold_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret;
	unsigned short threshold;
	
	ENTER_FUNC();
	
	threshold = CM3623_dev.threshold[INDEX_FOR_ALS];
	
	printk("[SENSOR][SYSFS] %s: %d\n", __func__, threshold);
	
	ret = sprintf(buf, "%d\n", threshold );
	
	LEAVE_FUNC();
	return ret;
}
 
 
static ssize_t light_sensor_threshold_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
	int threshold;
	ENTER_FUNC();
	
	threshold = atoi( buf );
	
	printk("[SENSOR][SYSFS] %s: %d\n", __func__, threshold);
	CM3623_dev.threshold[INDEX_FOR_ALS] = threshold;
	
	LEAVE_FUNC() ;
	return count ; 
}


static ssize_t light_sensor_interval_show(struct device *dev, struct device_attribute *attr, char *buf)
{
	ssize_t ret= 0;
	unsigned long polling_time;
	
	ENTER_FUNC();
	
	polling_time = CM3623_dev.interval[INDEX_FOR_ALS]; 
	
	printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);
	
	ret = sprintf(buf, "%lu\n", polling_time );
	
	LEAVE_FUNC();
	return ret;
}
 
static ssize_t light_sensor_interval_store(struct device *dev, struct device_attribute *attr, 
                    const char *buf, size_t count )
{
	unsigned long polling_time;
	
	ENTER_FUNC();
	
	polling_time = atoi( buf );
	
	printk("[SENSOR][SYSFS] %s: %lu\n", __func__, polling_time);
	
	CM3623_dev.interval[INDEX_FOR_ALS] = polling_time;
	
	LEAVE_FUNC();
	return count; 
}
int atoi( const char* name )
{
	int value = 0;
	
	ENTER_FUNC() ;
	
	for( ; *name >= '0' && *name <= '9'; name++ ) {
		switch( *name ) {
			case '0'...'9':
				value= 10 * value + ( *name - '0' ) ;
				break ;
			default:
				break ;
		}
	}
	
	LEAVE_FUNC() ;
	return value ;
}

