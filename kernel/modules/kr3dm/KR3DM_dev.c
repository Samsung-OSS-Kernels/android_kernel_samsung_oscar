
#include <linux/kernel.h>
#include <linux/i2c.h>
#include <linux/mutex.h>
#include <linux/delay.h>

#include "KR3DM_regs.h"
#include "KR3DM_main.h"
#include "KR3DM_dev.h"
#include "common.h"

#define I2C_M_WR    0

typedef struct 
{
    /*Any function which 
      - views/modifies the fields of this structure
      - does i2c communication 
        should lock the mutex before doing so.
        Recursive locking should not be done.
        In this file all the exported functions will take care
        of this. The static functions will not deal with the
        mutex*/
    struct mutex lock;
	
    struct i2c_client const *client;

    /* OMS use this value. If the gap between old x(y) and new x(y) is 
       bigger than threshhold, OMS know that new data was received */
    unsigned short threshold;
}KR3DM_device_t;

int KR3DM_dev_init(struct i2c_client *client);
int KR3DM_dev_exit(void);

void KR3DM_dev_mutex_init(void);

int KR3DM_dev_set_operation_mode( int, int ) ;

int KR3DM_dev_set_status( int, int ) ;
int KXSd9_dev_get_status( void ) ;

int KR3DM_dev_enable(void);
int KR3DM_dev_disable(void);

/*static functions*/
static inline int get_X_acc(short *);
static inline int get_Y_acc(short *);
static inline int get_Z_acc(short *);
static int get_acc(char, short *);

static int i2c_read(unsigned char, unsigned char *);
static int i2c_write(unsigned char, unsigned char);

// for camera issue
extern int camera_handshake_w_acc;

/**********************************************/

static KR3DM_device_t KR3DM_dev =
{
    .client = NULL,
};    

int KR3DM_dev_init(struct i2c_client *client)
{
    int ret = 0;
    trace_in() ;

    mutex_lock(&(KR3DM_dev.lock));   

    /*KR3DM_dev.client should be set before doing i2c communication
      At this point KR3DM_dev.valid = eFALSE. This is the only point
      where i2c communication will be done with KR3DM_dev.valid = eFALSE
      In all other places the caller should ensure that KR3DM_dev.valid =
      eTRUE before doing i2c communication*/
    KR3DM_dev.client = client;	

    mutex_unlock(&(KR3DM_dev.lock));   	 

    KR3DM_dev_enable();
	
    trace_out() ;
    return ret;
}

int KR3DM_dev_exit(void)
{
    int ret = 0;
    trace_in() ;
	 
    mutex_lock(&(KR3DM_dev.lock));   

    KR3DM_dev.client = NULL;	

    mutex_unlock(&(KR3DM_dev.lock)); 

    trace_out() ;
    return ret;
}

void KR3DM_dev_mutex_init(void)
{
    trace_in() ;
    
    mutex_init(&(KR3DM_dev.lock));
    
    trace_out() ;
}

int KR3DM_dev_enable(void)
{
    int ret = 0;
    unsigned char data;	 
    trace_in() ;
	 
    mutex_lock(&(KR3DM_dev.lock));   
	
    /* PM2|PM1|PM0|DR1|DR0|Zen|Yen|Xen */
    /*  0   0   1   0   1   1   1   1 */
    /* NORMAL MODE|100HZ|x/y/z axis enabled */
    data = 0x27; 
    if( (ret = i2c_write(CTRL_REG1, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for CTRL_REG1 failed![%d]\n", __func__, ret );
	goto out;
    }

    /* BOOT|HPM1|HPM0|FDS|HPen2|HPen1|HPCF1|HPCF0 */
    /*   0    0    0   0    0     0     0     0   */
    data = 0x00;
    if( (ret = i2c_write(CTRL_REG2, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for CTRL_REG2 failed![%d]\n", __func__, ret);
        goto out;
    }
    
    /* IHL|PP_OD|LIR2|I2_CFG1|I2_CFG0|LIR1|I1_CFG1|I1_CFG0 */
    /*  0    0     0     0       0      0     0       0    */
    data = 0x00;
    if( (ret = i2c_write(CTRL_REG3, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for CTRL_REG3 failed![%d]\n", __func__, ret);
        goto out;
    }

    if( (ret = i2c_write(INT1_THS, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for INT_THS failed![%d]\n", __func__, ret);
        goto out;
    }

    if( (ret = i2c_write(CTRL_REG4, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for CTRL_REG4 failed![%d]\n", __func__, ret);
        goto out;
    }

    if( (ret = i2c_write(INT2_THS, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for INT2_THS failed![%d]\n", __func__, ret);
        goto out;
    }

    if( (ret = i2c_write(INT2_DURATION, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for INT2_DURATION failed![%d]\n", __func__, ret);
        goto out;
    }
    
out: 
    mutex_unlock(&(KR3DM_dev.lock)); 

    set_bit(KR3DM_ON, &KR3DM_status.status);
    trace_out() ;
    return ret;
}

int KR3DM_dev_disable(void)
{
    int ret = 0;
    unsigned char data;	 
    trace_in() ;
	 
    mutex_lock(&(KR3DM_dev.lock));   

    data = 0x07;
    if( (ret = i2c_write(CTRL_REG1, data)) < 0 )
    {
        printk("[KR3DM][%s] i2c_write for CTRL_REG1 failed![%d]\n", __func__, ret);
    }

    mutex_unlock(&(KR3DM_dev.lock)); 

    clear_bit(KR3DM_ON, &KR3DM_status.status);

    trace_out() ;
    return ret;
}

unsigned short KR3DM_dev_get_threshold( void )
{
    trace_in();
    trace_out();
    return KR3DM_dev.threshold;
}

void KR3DM_dev_set_threshold( unsigned short new_threshold )
{
    trace_in();
    KR3DM_dev.threshold = new_threshold;
    trace_out();
}

int KR3DM_dev_set_status( int module, int param ) 
{
    trace_in() ;

    if( param == STANDBY ) 
    {
        KR3DM_operation_mode = KR3DM_operation_mode & (~(1 << module)) ;
    }
    else if( param == NORMAL )
    {
    	KR3DM_operation_mode = KR3DM_operation_mode | ( 1 << module ) ;
    }
    else
    {
        printk( "KR3DM_dev_get_status() Fault argument!!! module= %d, param=%d\n", module, param  ) ;
    }

    trace_out() ;
    return KR3DM_operation_mode ;
}

int KR3DM_dev_get_status( void )
{
    trace_in() ;

    trace_out() ;
    return KR3DM_operation_mode ;
}

int KR3DM_dev_set_operation_mode( int module, int param )
{
    int status= 0 ;

    trace_in() ;

    status= KR3DM_dev_set_status( module, param ) ;

    switch( status )
    {
        case STANDBY:
            KR3DM_dev_disable() ;
            KR3DM_timer.saved_timer_state= TIMER_OFF ;
            KR3DM_timer_disable() ;
            break ;
        case ONLYACCEL:
        case ONLYCOMPASS:
        case ACCELCOMPASS:
            KR3DM_dev_enable() ;
            KR3DM_timer.saved_timer_state= TIMER_ON ;
            KR3DM_timer_enable( KR3DM_timer.polling_time ) ;
            break ;
        default:
            KR3DM_dev_disable() ;
            KR3DM_timer.saved_timer_state= TIMER_OFF ;
            KR3DM_timer_disable() ;
            printk("%s: KR3DM_dev_set_operation_mode Fault argument!!! Disable of all in force\n", __FUNCTION__ );
            break ;
    }

    switch( status )
    {
        case STANDBY:
            KR3DM_report_func= NULL ;
            printk("%s: KR3DM_dev_set_operation_mode STANDBY\n", __FUNCTION__ );
        break ;
        case ONLYACCEL:
            KR3DM_report_func= KR3DM_report_sensorhal ;
            printk("%s: KR3DM_dev_set_operation_mode ONLYACCEL\n", __FUNCTION__ );
        break ;
        case ONLYCOMPASS:
            KR3DM_report_func= KR3DM_report_akmd2 ;
            printk("%s: KR3DM_dev_set_operation_mode ONLYCOMPASS\n", __FUNCTION__ );
        break ;
        case ACCELCOMPASS:
            KR3DM_report_func= KR3DM_report_sensorhal_akmd2 ;
            printk("%s: KR3DM_dev_set_operation_mode ACCELCOMPASS\n", __FUNCTION__ );
        break ;
        default:
            KR3DM_report_func= NULL ;
            printk("%s: KR3DM_dev_set_operation_mode Fault argument!!! Disable of all in force\n", __FUNCTION__ );
        break ;
    }
    
    trace_out() ; 
    return status ;
}

extern KR3DM_acc_t cal_data;

int KR3DM_dev_get_acc(KR3DM_acc_t *acc)
{
    int ret = 0;
    trace_in() ;

    mutex_lock(&(KR3DM_dev.lock));

    if( (ret = get_X_acc(&(acc->X_acc)) ) < 0 )
    {
        printk("%s: get_X_acc failed\n", __FUNCTION__ );
    }
    else if( (ret = get_Y_acc(&(acc->Y_acc)) ) < 0 )
    {
        printk("%s: get_Y_acc failed\n", __FUNCTION__ );	 
    }
    else if( (ret = get_Z_acc(&(acc->Z_acc)) ) < 0 )
    {
        printk("%s: get_Z_acc failed\n", __FUNCTION__ );	 
    }

    acc->X_acc -= cal_data.X_acc;
    acc->Y_acc -= cal_data.Y_acc;
    acc->Z_acc -= cal_data.Z_acc;

    mutex_unlock(&(KR3DM_dev.lock));

    debug("%d, %d, %d\n", acc->X_acc, acc->Y_acc, acc->Z_acc);	
    trace_out() ;
    return ret;
}


/*********************************************************/
static inline int get_X_acc(short *X_acc)
{
    trace_in() ;
    trace_out() ;
    return get_acc(OUT_X, X_acc);
}

static inline int get_Y_acc(short *Y_acc)
{
    trace_in() ;
    trace_out() ;
    return get_acc(OUT_Y, Y_acc);
}

static inline int get_Z_acc(short *Z_acc)
{
    trace_in() ;
    trace_out() ;
    return get_acc(OUT_Z, Z_acc);
}

static int get_acc(char reg, short *acc)
{
    int ret = 0;
    unsigned char data;	 
    trace_in() ;

    if( (ret = i2c_read( reg, &data)) < 0 )
    {
        printk("%s: i2c_read(_H) failed\n", __FUNCTION__ );
    }
    else
    {
        if(data & 0x80)
            *acc = (0x100 - data) * -1;
        else
            *acc = data;
    }
    
    trace_out() ;
    return ret;
}

/*i2c read function*/
/*KR3DM_dev.client should be set before calling this function.
   If KR3DM_dev.valid = eTRUE then KR3DM_dev.client will b valid
   This function should be called from the functions in this file. The 
   callers should check if KR3DM_dev.valid = eTRUE before
   calling this function. If it is eFALSE then this function should not
   be called. Init function is the only exception*/
static int i2c_read(unsigned char reg, unsigned char *data)
{
    int ret = 0;
    struct i2c_msg msg[1];
    unsigned char aux[1];
    trace_in() ;

    msg[0].addr	= KR3DM_dev.client->addr;
    msg[0].flags = I2C_M_WR;
    msg[0].len = 1;
    aux[0] = reg;
    msg[0].buf = aux;

    ret = i2c_transfer(KR3DM_dev.client->adapter, msg, 1);

    if( ret < 0 )
    {
        printk( "%s: i2c_read->i2c_transfer 1 failed\n", __FUNCTION__ );
    }
    else 
    {
        msg[0].flags = I2C_M_RD;
        msg[0].len   = 1;
        msg[0].buf   = data;
        ret = i2c_transfer(KR3DM_dev.client->adapter, msg, 1);

        if( ret < 0 )
        {
            printk( "%s: i2c_read->i2c_transfer 2 failed\n", __FUNCTION__ );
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
/*KR3DM_dev.client should be set before calling this function.
   If KR3DM_dev.valid = eTRUE then KR3DM_dev.client will b valid
   This function should be called from the functions in this file. The 
   callers should check if KR3DM_dev.valid = eTRUE before
   calling this function. If it is eFALSE then this function should not
   be called. Init function is the only exception*/
static int i2c_write( unsigned char reg, unsigned char data )
{
    int ret = 0;
    struct i2c_msg msg[1];
    unsigned char buf[2];
    trace_in() ;

    msg[0].addr	= KR3DM_dev.client->addr;
    msg[0].flags = I2C_M_WR;
    msg[0].len = 2;

    buf[0] = reg;
    buf[1] = data;
    msg[0].buf = buf;

    ret = i2c_transfer(KR3DM_dev.client->adapter, msg, 1);

    if( ret < 0 )
    {
        printk("%s: i2c_write->i2c_transfer failed\n", __FUNCTION__ );
    }

    if( ret >= 0 )
    {
    trace_out() ;
        return 0;
    }

    trace_out() ;
    return ret;
}

int kr3dm_i2c_write(char *txData, int length)
{
	struct i2c_msg msgs[] = {
		{
			.addr = KR3DM_dev.client->addr,
			.flags = 0,
			.len = length,
			.buf = txData,
		},
	};

	if(camera_handshake_w_acc)
		return 0;
	
	if(i2c_transfer(KR3DM_dev.client->adapter, msgs, 1) < 0)
	{
		printk(KERN_ERR "[KR3DM][%s] : i2c_transfer failed!\n", __func__);
                return -EIO;
	}

	return 0;
}

int kr3dm_i2c_read(char *rxData, int length)
{
	KR3DM_acc_t acc;
	
	if(camera_handshake_w_acc)
	{
		memset(rxData, 0, length);
		return 0;
	}

	KR3DM_dev_get_acc(&acc);

	rxData[0] = (acc.X_acc & 0xFF00) >> 8;
	rxData[1] = acc.X_acc & 0xFF;
	rxData[2] = (acc.Y_acc & 0xFF00) >> 8;
	rxData[3] = acc.Y_acc & 0xFF;
	rxData[4] = (acc.Z_acc & 0xFF00) >> 8;
	rxData[5] = acc.Z_acc & 0xFF;

	return 0;
}
