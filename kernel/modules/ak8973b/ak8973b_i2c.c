
#include <linux/kernel.h>
#include <linux/i2c.h>
#include <linux/interrupt.h>
#include <linux/gpio.h>

#include "common.h"
#include "ak8973b_dev.h"
#include "ak8973b.h"

/*extern functions*/
int ak8973b_i2c_drv_init(void);
void ak8973b_i2c_drv_exit(void);

/* following are the sysfs callback functions */

#define config_ctrl_reg(name,address) \
static ssize_t name##_show(struct device *dev, struct device_attribute *attr, char *buf) \
{ \
struct i2c_client *client = to_i2c_client(dev); \
        return sprintf(buf, "%u\n", i2c_smbus_read_byte_data(client,address)); \
} \
static ssize_t name##_store(struct device *dev, struct device_attribute *attr, \
            const char *buf,size_t count) \
{ \
struct i2c_client *client = to_i2c_client(dev); \
        unsigned long val = simple_strtoul(buf, NULL, 10); \
        if (val > 0xff) \
            return -EINVAL; \
                i2c_smbus_write_byte_data(client,address, val); \
                return count; \
} \
static DEVICE_ATTR(name, S_IWUSR | S_IRUGO, name##_show, name##_store)

config_ctrl_reg(ms1, AKECS_REG_MS1);

static struct i2c_client* this_client ; 

/*static functions*/
static int ak8973b_probe (struct i2c_client *, const struct i2c_device_id*);
static int ak8973b_remove(struct i2c_client *);
static void ak8973b_shutdown(struct i2c_client *);
static int ak8973b_suspend(struct i2c_client *, pm_message_t mesg);
static int ak8973b_resume(struct i2c_client *);

extern irqreturn_t ak8973b_irq(int irq, void *dev_id);

#define AK8973B_IRQ OMAP_GPIO_IRQ(OMAP_GPIO_COMPASS_INT)

static const struct i2c_device_id ak8973b_i2c_id[] = {
	{ "ak8973b", 0 },
	{},
};

static struct i2c_driver ak8973b_i2c_driver =
{
    .driver = {
        .name = "ak8973b",
        .owner= THIS_MODULE,
    },
	
    .probe = ak8973b_probe,
    .remove = ak8973b_remove,

    .shutdown = ak8973b_shutdown,
    .suspend = ak8973b_suspend,
    .resume = ak8973b_resume,
    .id_table   = ak8973b_i2c_id,
};

static int ak8973b_probe (struct i2c_client *client, const struct i2c_device_id* id )
{
    int ret = 0;

    trace_in() ;

    if( strcmp(client->name, "ak8973b") != 0 )
    {
        ret = -1;
        debug("ak8973b_probe: device not supported");
    }

    /*
    this_client = kzalloc( sizeof( struct i2c_client ), GFP_KERNEL ) ;
    */
    this_client = client ;
    if( !this_client )
    {
        ret = -ENOMEM ;
        debug("ak8973b_probe: Can't allocate memory to this_client");
    }

    if( device_create_file( &client->dev, &dev_attr_ms1 ) != 0 ) 
    {
        ret = -1 ;
        debug("ak8973b_probe: device_create_file failed");
    }

    if( AKECS_GetEEPROMData() != 0 )
    {
        ret = -1 ;
        debug("ak8973b_probe: AKECS_GetEEPROMData failed");
    }

/*
	if( (ret = request_irq(AK8973B_IRQ, ak8973b_irq, IRQF_TRIGGER_HIGH, "ak8973b", (void*)NULL)) < 0 )
	{
		printk(KERN_ERR "COMPASS: %s: request_irq failed[%d]!\n", __func__, ret);
		return -EIO;
	}
	enable_irq(AK8973B_IRQ);
*/
    /* joon.c.baek
    else if( (ret = ak8973b_dev_init(client, ak8973b_main_getparam())) < 0 )
    {
        debug("ak8973b_dev_init failed");
    }
    */

    trace_out() ;
    return ret;
}

static int ak8973b_remove(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;

    if( strcmp(client->name, "ak8973b") != 0 )
    {
        ret = -1;
        debug("ak8973b_remove: device not supported");
    }

    this_client = NULL ;
    /*
    kfree( this_client ) ;
    */
    /* joon.c.baek
    else if( (ret = ak8973b_dev_exit()) < 0 )
    {
        debug("ak8973b_dev_exit failed");
    }
    */

    trace_out() ; 
    return ret;
}

static void ak8973b_shutdown(struct i2c_client *client)
{
    trace_in() ;
    debug("ak8973b i2c driver ak8973b_shutdown called"); 

    if( strcmp(client->name, "ak8973b") != 0 )
    {
        debug("ak8973b_shutdown: device not supported");
    }
    /* joon.c.baek
    else if( ak8973b_dev_disable() < 0 )
    {
        debug("ak8973b_dev_disable failed");
    }
    */
    trace_out() ; 
}

static int ak8973b_suspend(struct i2c_client *client, pm_message_t mesg)
{
    int ret = 0;
    trace_in() ;
	   
    debug("ak8973b i2c driver ak8973b_suspend called"); 

    if( strcmp(client->name, "ak8973b") != 0 )
    {
        ret = -1;
        debug("ak8973b_suspend: device not supported");
    }
    /* joon.c.baek
    else if( (ret = ak8973b_dev_disable()) < 0 )
    {
        debug("ak8973b_dev_disable failed");
    }
    */

    trace_out() ; 
    return ret;
}

static int ak8973b_resume(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;
	   
    debug("ak8973b i2c driver ak8973b_resume called"); 

    if( strcmp(client->name, "ak8973b") != 0 )
    {
        ret = -1;
        debug("ak8973b_resume: device not supported");
    }
    /*
    else if( (ret = ak8973b_dev_enable()) < 0 )
    {
        debug("ak8973b_dev_enable failed");
    }
    */
 
    trace_out() ; 
    return ret;
}

int ak8973b_i2c_drv_init(void)
{	
    int ret = 0;
    trace_in() ;

    if ( (ret = i2c_add_driver(&ak8973b_i2c_driver) < 0) ) 
    {
        error("ak8973b i2c_add_driver failed");
    }

    trace_out() ; 
    return ret;
}

void ak8973b_i2c_drv_exit(void)
{
    trace_in() ;
    debug("ak8973b i2c driver ak8973b_i2c_driver_exit called"); 

    i2c_del_driver(&ak8973b_i2c_driver);
    trace_out() ; 
}

int AKI2C_RxData(char *rxData, int length)
{
	int ret = -1 ;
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

    ret= i2c_transfer(this_client->adapter, msgs, 2) ;
    if( ret < 0 )
    {
            printk(KERN_ERR "AKI2C_RxData: transfer error, ret= %d\n", ret );
        if(ret == -ETIMEDOUT)
        {
            printk(KERN_ERR "We got timeout error and reset ak8973b chipset!\n");
            AKECS_Reset();
        }
            return ret ;
    }
    else
    {
        return 0;
    }
}

int AKI2C_TxData(char *txData, int length)
{
	int ret= -1 ;
    struct i2c_msg msgs[] = {
        {
            .addr = this_client->addr,
            .flags = 0,
            .len = length,
            .buf = txData,
        },
    };

    ret= i2c_transfer(this_client->adapter, msgs, 1) ;
    if( ret < 0 )
    {
            printk(KERN_ERR "AKI2C_TxData: transfer error, ret= %d\n", ret );
        if(ret == -ETIMEDOUT)
        {
            printk(KERN_ERR "We got timeout error and reset ak8973b chipset!\n");
            AKECS_Reset();
        }
            return ret ;
    }
    else
    {
        return 0;
    }
}

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
int AKI2C_blkread(u8 reg, u8 *pval, u8 len)
{
	int ret;
	struct i2c_client *compass_client = this_client;
	if (!compass_client)
		return -EINVAL;
	ret = i2c_smbus_read_i2c_block_data(compass_client, reg, len, pval);
        if(ret == -ETIMEDOUT)
        {
            AKECS_Reset();
        }
	return ret;
}
#endif

