
#include <linux/kernel.h>
#include <linux/i2c.h>

#include "KR3DM_dev.h"
#include "common.h"
#include "KR3DM_main.h"

/*extern functions*/
int KR3DM_i2c_drv_init(void);
void KR3DM_i2c_drv_exit(void);

/*static functions*/
static int KR3DM_probe (struct i2c_client *, const struct i2c_device_id*);
static int KR3DM_remove(struct i2c_client *);
static void KR3DM_shutdown(struct i2c_client *);
static int KR3DM_suspend(struct i2c_client *, pm_message_t mesg);
static int KR3DM_resume(struct i2c_client *);

static const struct i2c_device_id KR3DM_i2c_id[] = {
	{ "kr3dm", 0 },
	{},
};

static struct i2c_driver KR3DM_i2c_driver =
{
    .driver = {
        .name = "kr3dm",
        .owner= THIS_MODULE,
    },
	
    .probe = KR3DM_probe,
    .remove = KR3DM_remove,

    .shutdown = KR3DM_shutdown,
    .suspend = KR3DM_suspend,
    .resume = KR3DM_resume,
    .id_table   = KR3DM_i2c_id,
};

static int KR3DM_probe (struct i2c_client *client, const struct i2c_device_id* id )
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "kr3dm" ) != 0 )
    {
        ret = -1;
        printk("%s: device not supported", __FUNCTION__ );
        return ret ;
    }
    else if( (ret = KR3DM_dev_init(client)) < 0 )
    {
        printk("%s: KR3DM_dev_init failed", __FUNCTION__ );
    }

    trace_out() ;
    return ret;
}

static int KR3DM_remove(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "kr3dm" ) != 0 )
    {
        ret = -1;
        printk("%s: KR3DM_remove: device not supported", __FUNCTION__ );
    }
    else if( (ret = KR3DM_dev_exit()) < 0 )
    {
        printk("%s: KR3DM_dev_exit failed", __FUNCTION__ );
    }
  
    trace_out() ; 
    return ret;
}

static void KR3DM_shutdown(struct i2c_client *client)
{
    trace_in() ;

    if( strcmp(client->name, "kr3dm" ) != 0 )
    {
        printk("%s: KR3DM_shutdown: device not supported", __FUNCTION__ );
    }
    else if( KR3DM_dev_disable() < 0 )
    {
        printk( "%s: KR3DM_dev_disable failed", __FUNCTION__ );
    }

    if( KR3DM_timer_disable() != TIMER_OFF ) 
    {
        printk( "%s: KR3DM_timer_ON, this is fail", __FUNCTION__ ) ;
    }

    trace_out() ; 
}

static int KR3DM_suspend(struct i2c_client *client, pm_message_t mesg)
{
    int ret = 0;
    trace_in() ;
	   
    if( strcmp(client->name, "kr3dm" ) != 0 )
    {
        ret = -1;
        printk("%s: KR3DM_suspend: device not supported", __FUNCTION__ );
    }
    else if( (ret = KR3DM_dev_disable()) < 0 )
    {
        printk("%s: KR3DM_dev_disable failed", __FUNCTION__ );
    }

    if( (ret= KR3DM_timer_disable()) != TIMER_OFF ) 
    {
        printk( "%s: KR3DM_timer_ON, this is fail", __FUNCTION__ ) ;
        return ret ;
    }
    trace_out() ; 
    return ret;
}

static int KR3DM_resume(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;
	   
    if( strcmp(client->name, "kr3dm" ) != 0 )
    {
        ret = -1;
        printk("%s: KR3DM_resume: device not supported", __FUNCTION__ );
    }
    else if( (ret = KR3DM_dev_enable()) < 0 )
    {
        printk("%s: KR3DM_dev_enable failed", __FUNCTION__ );
    }

    if( KR3DM_timer.saved_timer_state == TIMER_ON ) 
    {
        if( (ret= KR3DM_timer_enable( KR3DM_timer_get_polling_time() )) != TIMER_ON ) 
        {
            printk( "%s: KR3DM_timer_OFF, this is fail", __FUNCTION__ ) ;
            return ret ;
        }
    }
 
    trace_out() ; 
    return ret;
}

int KR3DM_i2c_drv_init(void)
{	
    int ret = 0;
    trace_in() ;

    if ( (ret = i2c_add_driver(&KR3DM_i2c_driver) < 0) ) 
    {
        printk("%s: KR3DM i2c_add_driver failed", __FUNCTION__ );
    }

    trace_out() ; 
    return ret;
}

void KR3DM_i2c_drv_exit(void)
{
    trace_in() ;

    i2c_del_driver(&KR3DM_i2c_driver);

    trace_out() ; 
}


