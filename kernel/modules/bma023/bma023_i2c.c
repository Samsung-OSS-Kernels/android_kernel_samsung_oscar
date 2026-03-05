
#include <linux/kernel.h>
#include <linux/i2c.h>

#include "common.h"

/*extern functions*/
int bma023_i2c_drv_init(void);
void bma023_i2c_drv_exit(void);

/*static functions*/
static int bma023_probe (struct i2c_client *, const struct i2c_device_id*);
static int bma023_remove(struct i2c_client *);
static void bma023_shutdown(struct i2c_client *);
static int bma023_suspend(struct i2c_client *, pm_message_t mesg);
static int bma023_resume(struct i2c_client *);

static const struct i2c_device_id bma023_i2c_id[] = {
	{ "bma023", 0 },
	{},
};


#define	ACC_SENSOR_ADDRESS		0x38

#define I2C_M_WR				0x00
#define I2C_DF_NOTIFY			0x01

struct i2c_driver bma023_i2c_driver =
{
    .driver = {
        .name = "bma023",
        .owner= THIS_MODULE,
    },
	
    .probe = bma023_probe,
    .remove = bma023_remove,

    .shutdown = bma023_shutdown,
    .suspend = bma023_suspend,
    .resume = bma023_resume,
    .id_table   = bma023_i2c_id,
};

static struct i2c_client *g_client;
static int bma023_probe (struct i2c_client *client, const struct i2c_device_id* id )
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "bma023" ) != 0 )
    {
        ret = -1;
        printk("%s: device not supported", __FUNCTION__ );
        return ret ;
    }

    /*
    else if( (ret = bma023_dev_init(client, bma023_main_getparam())) < 0 )
    {
        printk("%s: bma023_dev_init failed", __FUNCTION__ );
    }
    */

    g_client = client ;
    if( !g_client )
    {
        ret= -ENOMEM ;
        printk( "client is NULL\n" ) ;
    }

    /*
    if( (ret= bma023_timer_init()) < 0 ) 
    {
    	printk( "%s: bma023_timer_init failed", __FUNCTION__ ) ;
    	return ret ;
    }
    */

    trace_out() ;
    return ret;
}

static int bma023_remove(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "bma023" ) != 0 )
    {
        ret = -1;
        printk("%s: bma023_remove: device not supported", __FUNCTION__ );
    }
    /*
    else if( (ret = bma023_dev_exit()) < 0 )
    {
        printk("%s: bma023_dev_exit failed", __FUNCTION__ );
    }
    */
   
    /*
    if( (ret= bma023_timer_exit()) < 0 ) 
    {
    	printk( "%s: bma023_timer_exit failed", __FUNCTION__ ) ;
    	return ret ;
    }
    */

    trace_out() ; 
    return ret;
}

static void bma023_shutdown(struct i2c_client *client)
{
    trace_in() ;

    if( strcmp(client->name, "bma023" ) != 0 )
    {
        printk("%s: bma023_shutdown: device not supported", __FUNCTION__ );
    }

    /*
    else if( bma023_dev_disable() < 0 )
    {
        printk( "%s: bma023_dev_disable failed", __FUNCTION__ );
    }
    */

    /*
    if( bma023_timer_disable() != TIMER_OFF ) 
    {
        printk( "%s: bma023_timer_ON, this is fail", __FUNCTION__ ) ;
    }
    */

    trace_out() ; 
}

static int bma023_suspend(struct i2c_client *client, pm_message_t mesg)
{
    int ret = 0;
    trace_in() ;
	   
    if( strcmp(client->name, "bma023" ) != 0 )
    {
        ret = -1;
        printk("%s: bma023_suspend: device not supported", __FUNCTION__ );
    }
    /*
    else if( (ret = bma023_dev_disable()) < 0 )
    {
        printk("%s: bma023_dev_disable failed", __FUNCTION__ );
    }
    */

/*    if( (ret= bma023_timer_disable()) != TIMER_OFF ) 
    {
        printk( "%s: bma023_timer_ON, this is fail", __FUNCTION__ ) ;
        return ret ;
    }
    */

    trace_out() ; 
    return ret;
}

static int bma023_resume(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;
	   
    if( strcmp(client->name, "bma023" ) != 0 )
    {
        ret = -1;
        printk("%s: bma023_resume: device not supported", __FUNCTION__ );
    }
    /*
    else if( (ret = bma023_dev_enable()) < 0 )
    {
        printk("%s: bma023_dev_enable failed", __FUNCTION__ );
    }
    */

/*
    if( bma023_timer.saved_timer_state == TIMER_ON ) 
    {
        if( (ret= bma023_timer_enable( POLLING_INTERVAL )) != TIMER_ON ) 
        {
            printk( "%s: bma023_timer_OFF, this is fail", __FUNCTION__ ) ;
            return ret ;
        }
    }
    */
 
    trace_out() ; 
    return ret;
}

char i2c_acc_bma023_read(u8 reg, u8 *val, unsigned int len )
{
	int 	 err;
	struct 	 i2c_msg msg[1];
	
	unsigned char data[1];
trace_in() ;
	if( (g_client == NULL) || (!g_client->adapter) )
	{
		printk( "ERROR 1\n" ) ;
		return -ENODEV;
	}
	
	msg->addr 	= g_client->addr;
	msg->flags 	= I2C_M_WR;
	msg->len 	= 1;
	msg->buf 	= data;
	*data       = reg;

	err = i2c_transfer(g_client->adapter, msg, 1);
	debug( "MGS 2, err= %d\n", err ) ;

	if (err >= 0) 
	{
		msg->flags = I2C_M_RD;
		msg->len   = len;
		msg->buf   = val;
		err = i2c_transfer(g_client->adapter, msg, 1);
    	debug( "MSG 3, err= %d\n", err ) ;
	}

	if (err >= 0) 
	{
    	debug( "ERROR 4, err= %d\n", err ) ;
		trace_out() ;
		return 0;
	}
	printk("%s %d i2c transfer error\n", __func__, __LINE__);/* add by inter.park */

	trace_out(); 
	return err;

}

char i2c_acc_bma023_write( u8 reg, u8 *val )
{
	int err;
    struct i2c_msg msg[1];
    unsigned char data[2];
    trace_in() ;


    if( (g_client == NULL) || (!g_client->adapter) ){
        trace_out(); 
        return -ENODEV;
    }

    data[0] = reg;
    data[1] = *val;

    msg->addr = g_client->addr;
    msg->flags = I2C_M_WR;
    msg->len = 2;
    msg->buf = data;

    err = i2c_transfer(g_client->adapter, msg, 1);

    if (err >= 0) trace_out(); 
    return 0;

    printk("%s %d i2c transfer error\n", __func__, __LINE__);/* add by inter.park */
    trace_out(); 
    return err;
}

int bma023_i2c_drv_init(void)
{	
    int ret = 0;
    trace_in() ;

    if ( (ret = i2c_add_driver(&bma023_i2c_driver) < 0) ) 
    {
        printk("%s: bma023 i2c_add_driver failed", __FUNCTION__ );
    }

    trace_out() ; 
    return ret;
}

void bma023_i2c_drv_exit(void)
{
    trace_in() ;

    i2c_del_driver(&bma023_i2c_driver);

    trace_out() ; 
}


