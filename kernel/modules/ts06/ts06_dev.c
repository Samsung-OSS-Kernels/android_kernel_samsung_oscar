
#include <linux/kernel.h>
#include <linux/i2c.h>
#include <linux/mutex.h>
#include <linux/delay.h>

#include "ts06_regs.h"
#include "ts06.h"
#include "ts06_dev.h"
#include "common.h"

#define I2C_M_WR    0

enum
{
    eTRUE,
    eFALSE,
} dev_struct_status_t ;

typedef struct
{
	struct mutex lock ;
	struct i2c_client const* client ;
	unsigned short valid ;
	int status ;
} ts06_device_t ;

static ts06_device_t    ts06_dev =
{
    .client= NULL,
    .valid=  eFALSE,
} ;

/*extern functions*/
/**********************************************/
/*All the exported functions which view or modify the device
  state/data, do i2c com will have to lock the mutex before 
  doing so*/
/**********************************************/
int ts06_dev_init(struct i2c_client *client );
int ts06_dev_exit(void);

void ts06_dev_mutex_init(void);

int ts06_dev_set_status( int, int ) ;
int ts06_dev_get_status( void ) ;

/***********************************************/

/*static functions*/
/**********************************************/
static int i2c_read(unsigned char, unsigned char *);
static int i2c_write(unsigned char, unsigned char);
/**********************************************/

int ts06_dev_init(struct i2c_client *client )
{
    int ret = 0;

    /*these have to be initialized to 0*/	 
    unsigned char ctrl_regsc=0, ctrl_regsb=0;
    trace_in() ;

    mutex_lock(&(ts06_dev.lock));   
/*
    if( (ret = i2c_write(CTRL_REGSB,ctrl_regsb)) < 0 )
    {
        printk("%s: ts06_dev_init->i2c_write 1 failed", __FUNCTION__ );
    }
    else
    {
        //Delay required for the stablization of device after enabling
        mdelay(16);
        
        if( (ret = i2c_write(CTRL_REGSC,ctrl_regsc)) < 0 )
        {
            printk("%s: ts06_dev_init->i2c_write 2 failed", __FUNCTION__ );
        }
        else
        {
            printk("%s: ts06_dev_init, ts06_dev.valid == eTRUE", __FUNCTION__ );
            printk("%s: ts06_dev_init, ts06_dev.valid == eTRUE", __FUNCTION__ );

        }
    }
*/

    mutex_unlock(&(ts06_dev.lock));   	 

    trace_out() ;
    return ret;
}

int ts06_dev_exit(void)
{
    int ret = 0;
    trace_in() ;
	 
    mutex_lock(&(ts06_dev.lock));   

    ts06_dev.client = NULL;	

    ts06_dev.valid = eFALSE;

    mutex_unlock(&(ts06_dev.lock)); 

    trace_out() ;
    return ret;
}

void ts06_dev_mutex_init(void)
{
    trace_in() ;
    
    mutex_init(&(ts06_dev.lock));
    
    trace_out() ;
}

int ts06_dev_set_status( int module, int param ) 
{
	trace_in() ;

    /*
    if( param == STANDBY ) 
    {
        ts06_status= ts06_status & (~(1 << module)) ;
    }
    else if( param == NORMAL )
    {
    	ts06_status= ts06_status | ( 1 << module ) ;
    }
    else
    {
        printk( "ts06_dev_get_status() Fault argument!!! module= %d, param=%d\n", module, param  ) ;
    }
    */

	trace_out() ;
    return ts06_dev.status ;
}

int ts06_dev_get_status( void )
{
    trace_in() ;

    trace_out() ;
    return ts06_dev.status ;
}

/*i2c read function*/
/*ts06_dev.client should be set before calling this function.
   If ts06_dev.valid = eTRUE then ts06_dev.client will b valid
   This function should be called from the functions in this file. The 
   callers should check if ts06_dev.valid = eTRUE before
   calling this function. If it is eFALSE then this function should not
   be called. Init function is the only exception*/
static int i2c_read(unsigned char reg, unsigned char *data)
{
    int ret = 0;
    struct i2c_msg msg[1];
    unsigned char aux[1];
    trace_in() ;

    msg[0].addr	= ts06_dev.client->addr;
    msg[0].flags = I2C_M_WR;
    msg[0].len = 1;
    aux[0] = reg;
    msg[0].buf = aux;

    ret = i2c_transfer(ts06_dev.client->adapter, msg, 1);

    if( ret < 0 )
    {
        printk( "%s: i2c_read->i2c_transfer 1 failed", __FUNCTION__ );
    }
    else 
    {
        msg[0].flags = I2C_M_RD;
        msg[0].len   = 1;
        msg[0].buf   = data;
        ret = i2c_transfer(ts06_dev.client->adapter, msg, 1);

        if( ret < 0 )
        {
            printk( "%s: i2c_read->i2c_transfer 2 failed", __FUNCTION__ );
        }
    }

    if( ret >= 0 )
    {
    trace_out() ;
        return 0;
    }

    trace_out() ;
    return ret;
}

/*i2c write function*/
/*ts06_dev.client should be set before calling this function.
   If ts06_dev.valid = eTRUE then ts06_dev.client will b valid
   This function should be called from the functions in this file. The 
   callers should check if ts06_dev.valid = eTRUE before
   calling this function. If it is eFALSE then this function should not
   be called. Init function is the only exception*/
static int i2c_write( unsigned char reg, unsigned char data )
{
    int ret = 0;
    struct i2c_msg msg[1];
    unsigned char buf[2];
    trace_in() ;

    msg[0].addr	= ts06_dev.client->addr;
    msg[0].flags = I2C_M_WR;
    msg[0].len = 2;

    buf[0] = reg;
    buf[1] = data;
    msg[0].buf = buf;

    ret = i2c_transfer(ts06_dev.client->adapter, msg, 1);

    if( ret < 0 )
    {
        printk("%s: i2c_write->i2c_transfer failed", __FUNCTION__ );
    }

    if( ret >= 0 )
    {
    trace_out() ;
        return 0;
    }

    trace_out() ;
    return ret;
}


