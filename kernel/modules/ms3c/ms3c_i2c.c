
#include <linux/kernel.h>
#include <linux/i2c.h>

#include "common.h"
#include "ms3c_i2c.h"

/*extern functions*/
int ms3c_i2c_drv_init(void);
int ms3c_i2c_drv_exit(void);

static struct i2c_client* this_client ; 

/*static functions*/
static int ms3c_probe (struct i2c_client *, const struct i2c_device_id*);
static int ms3c_remove(struct i2c_client *);
static void ms3c_shutdown(struct i2c_client *);
static int ms3c_suspend(struct i2c_client *, pm_message_t mesg);
static int ms3c_resume(struct i2c_client *);

static const struct i2c_device_id ms3c_i2c_id[] = {
	{ "ms3c", 0 },
	{},
};

static struct i2c_driver ms3c_i2c_driver =
{
    .driver = {
        .name = "ms3c",
        .owner= THIS_MODULE,
    },
	
    .probe = ms3c_probe,
    .remove = ms3c_remove,

    .shutdown = ms3c_shutdown,
    .suspend = ms3c_suspend,
    .resume = ms3c_resume,
    .id_table   = ms3c_i2c_id,
};

// fix for camera issue
extern int camera_handshake_w_acc;

static int ms3c_probe (struct i2c_client *client, const struct i2c_device_id* id )
{
    int ret = 0;

    trace_in() ;

    if( strcmp(client->name, "ms3c") != 0 )
    {
        ret = -1;
        debug("ms3c_probe: device not supported");
    }

    this_client = client ;
    if( !this_client )
    {
        ret = -ENOMEM ;
        debug("ms3c_probe: Can't allocate memory to this_client");
    }

    trace_out() ;
    return ret;
}

static int ms3c_remove(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "ms3c") != 0 )
    {
        ret = -1;
        debug("ms3c_remove: device not supported");
    }

    this_client = NULL ;

    trace_out() ; 
    return ret;
}

static void ms3c_shutdown(struct i2c_client *client)
{
    trace_in() ;
    debug("ms3c i2c driver ms3c_shutdown called"); 

    if( strcmp(client->name, "ms3c") != 0 )
    {
        debug("ms3c_shutdown: device not supported");
    }
    trace_out() ; 
}

static int ms3c_suspend(struct i2c_client *client, pm_message_t mesg)
{
    int ret = 0;
    trace_in() ;
	   
    debug("ms3c i2c driver ms3c_suspend called"); 

    if( strcmp(client->name, "ms3c") != 0 )
    {
        ret = -1;
        debug("ms3c_suspend: device not supported");
    }
   
    trace_out() ; 
    return ret;
}

static int ms3c_resume(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;
	   
    debug("ms3c i2c driver ms3c_resume called"); 

    if( strcmp(client->name, "ms3c") != 0 )
    {
        ret = -1;
        debug("ms3c_resume: device not supported");
    }
  
    trace_out() ; 
    return ret;
}

int ms3c_i2c_drv_init(void)
{	
    int ret = 0;
    trace_in() ;

    if ( (ret = i2c_add_driver(&ms3c_i2c_driver) < 0) ) 
    {
        error("ms3c i2c_add_driver failed");
    }

    trace_out() ; 
    return ret;
}

int ms3c_i2c_drv_exit(void)
{
    trace_in() ;
    debug("ms3c i2c driver ms3c_i2c_driver_exit called"); 

    i2c_del_driver(&ms3c_i2c_driver);
    trace_out() ; 
    return 0 ;
}

int AKI2C_RxData(char *rxData, int length)
{
    struct i2c_msg msgs[] = {
        {
            .addr = this_client->addr,
            .flags = 0,
            .len = 1,
            .buf = rxData,
        },
        {
            .addr = this_client->addr,
            .flags = I2C_M_RD,
            .len= length,
            .buf = rxData,
        },
    };

    if(camera_handshake_w_acc)
    {
        memset(rxData, 0, length);
        return 0;
    }

    if(i2c_transfer(this_client->adapter, msgs, 2) < 0 )
    {
            printk(KERN_ERR "AKI2C_RxData: transfer error \n");
            return -EIO;
    }
    else
    {
        return 0;
    }
}

int AKI2C_TxData(char *txData, int length)
{
    struct i2c_msg msgs[] = {
        {
            .addr = this_client->addr,
            .flags = 0,
            .len = length,
            .buf = txData,
        },
    };

    if(camera_handshake_w_acc)
        return 0;

    if(i2c_transfer(this_client->adapter, msgs, 1) < 0 )
    {
            printk(KERN_ERR "AKI2C_TxData: transfer error \n");
            return -EIO;
    }
    else
    {
        return 0;
    }
}
