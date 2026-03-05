
#include <linux/kernel.h>
#include <linux/i2c.h>

#include "ts06_dev.h"
#include "common.h"
#include "ts06.h"

/*extern functions*/
int ts06_i2c_drv_init(void);
void ts06_i2c_drv_exit(void);

/*static functions*/
static int ts06_probe (struct i2c_client *, const struct i2c_device_id*);
static int ts06_remove(struct i2c_client *);
static void ts06_shutdown(struct i2c_client *);
static int ts06_suspend(struct i2c_client *, pm_message_t mesg);
static int ts06_resume(struct i2c_client *);

static const struct i2c_device_id ts06_i2c_id[] = {
	{ "ts06", 0 },
	{},
};

static struct i2c_driver ts06_i2c_driver =
{
    .driver = {
        .name = "ts06",
        .owner= THIS_MODULE,
    },
	
    .probe = ts06_probe,
    .remove = ts06_remove,

    .shutdown = ts06_shutdown,
    .suspend = ts06_suspend,
    .resume = ts06_resume,
    .id_table   = ts06_i2c_id,
};

static int ts06_probe (struct i2c_client *client, const struct i2c_device_id* id )
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "ts06" ) != 0 )
    {
        ret = -1;
        printk("%s: device not supported", __FUNCTION__ );
        return ret ;
    }
    else if( (ret = ts06_dev_init(client)) < 0 )
    {
        printk("%s: ts06_dev_init failed", __FUNCTION__ );
    }

    trace_out() ;
    return ret;
}

static int ts06_remove(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "ts06" ) != 0 )
    {
        ret = -1;
        printk("%s: ts06_remove: device not supported", __FUNCTION__ );
    }
    else if( (ret = ts06_dev_exit()) < 0 )
    {
        printk("%s: ts06_dev_exit failed", __FUNCTION__ );
    }
  
    trace_out() ; 
    return ret;
}

static void ts06_shutdown(struct i2c_client *client)
{
    trace_in() ;

    if( strcmp(client->name, "ts06" ) != 0 )
    {
        printk("%s: ts06_shutdown: device not supported", __FUNCTION__ );
    }
    /*
    else if( ts06_dev_disable() < 0 )
    {
        printk( "%s: ts06_dev_disable failed", __FUNCTION__ );
    }
    */

    trace_out() ; 
}

static int ts06_suspend(struct i2c_client *client, pm_message_t mesg)
{
    int ret = 0;
    trace_in() ;
	   
    if( strcmp(client->name, "ts06" ) != 0 )
    {
        ret = -1;
        printk("%s: ts06_suspend: device not supported", __FUNCTION__ );
    }
    /*
    else if( (ret = ts06_dev_disable()) < 0 )
    {
        printk("%s: ts06_dev_disable failed", __FUNCTION__ );
    }
    */

    trace_out() ; 
    return ret;
}

static int ts06_resume(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;
	   
    if( strcmp(client->name, "ts06" ) != 0 )
    {
        ret = -1;
        printk("%s: ts06_resume: device not supported", __FUNCTION__ );
    }
    /*
    else if( (ret = ts06_dev_enable()) < 0 )
    {
        printk("%s: ts06_dev_enable failed", __FUNCTION__ );
    }
    */

    trace_out() ; 
    return ret;
}

int ts06_i2c_drv_init(void)
{	
    int ret = 0;
    trace_in() ;

    if ( (ret = i2c_add_driver(&ts06_i2c_driver) < 0) ) 
    {
        printk("%s: ts06 i2c_add_driver failed", __FUNCTION__ );
    }

    trace_out() ; 
    return ret;
}

void ts06_i2c_drv_exit(void)
{
    trace_in() ;

    i2c_del_driver(&ts06_i2c_driver);

    trace_out() ; 
}


