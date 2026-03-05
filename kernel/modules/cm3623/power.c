
#include <linux/device.h>
#include <linux/platform_device.h>
#include <linux/regulator/consumer.h>
#include <linux/err.h>
#include "CM3623.h"

#define POWER_DRIVER_NAME "secPLSensorPower"

/* extern variable */
extern CM3623_dev_t CM3623_dev;

struct regulator *vaux1;

int CM3623_sensor_power_on( void );
int CM3623_sensor_power_off( void );

static int __devinit CM3623_power_probe( struct platform_device *pdev );
static int __devexit CM3623_power_remove( struct platform_device *pdev );
int CM3623_power_init( void );
void CM3623_power_exit( void );

struct platform_driver CM3623_power_platform_driver = {
	.probe		= CM3623_power_probe,
	.remove		= __devexit_p( CM3623_power_remove ),
	.driver		= {
		.name = POWER_DRIVER_NAME,
		.owner = THIS_MODULE,
	},
};

int CM3623_sensor_power_on( void )
{
	int ret;
	
	ENTER_FUNC();
	
	if(CM3623_dev.sensor_power_state == POWER_ON)
	{
		printk("[CM3623][%s] Power on already!\n", __func__);
		return 0;
	}

	if( !vaux1 )
	{
		printk("[CM3623][%s]: vaux1 is NULL!\n", __func__);
		return -1;
	}

	ret = regulator_enable( vaux1 );
	if ( ret )
	{
		printk("[CM3623]:[%s] regulator_enable failed![%d]\n", __func__, ret);
		return ret;
	}
	
	CM3623_dev.sensor_power_state = POWER_ON;

	LEAVE_FUNC();
	return ret;

}

int CM3623_sensor_power_off( void )
{
	int ret = 0;
	ENTER_FUNC();
	
	if(CM3623_dev.sensor_power_state == POWER_OFF)
	{
		printk("[CM3623][%s] Power off already!\n", __func__);
		return 0;
	}

        if( !vaux1 )
		return 0;
	
	ret = regulator_disable( vaux1 );
	if(!ret)
		CM3623_dev.sensor_power_state = POWER_OFF;
	return ret;
}

static int __devinit CM3623_power_probe( struct platform_device *pdev )
{ 
	ENTER_FUNC();

	vaux1 = regulator_get( &pdev->dev, "vaux1" );
	if( IS_ERR( vaux1 ) )
	{
		printk("[CM3623]:[%s]: regulator_get failed to get vaux1\n", __func__);
		return -1;
	}

	LEAVE_FUNC();
	return 0;
}

static int __devexit CM3623_power_remove( struct platform_device *pdev )
{
	ENTER_FUNC();
        if( !vaux1 )
		return 0;
	regulator_put( vaux1 );

	LEAVE_FUNC();
	return 0;
}

int CM3623_power_init( void )
{
	int ret;
	
	ENTER_FUNC();
	ret = platform_driver_register( &CM3623_power_platform_driver );
	LEAVE_FUNC();
	return ret;
}

void CM3623_power_exit( void )
{
	ENTER_FUNC();
	platform_driver_unregister( &CM3623_power_platform_driver );
	LEAVE_FUNC();
}

