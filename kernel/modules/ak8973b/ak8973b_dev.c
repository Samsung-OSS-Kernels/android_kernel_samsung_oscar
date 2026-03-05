
#include <linux/interrupt.h>
#include <linux/i2c.h> 
#include <linux/slab.h> 
#include <linux/irq.h> 
#include <linux/miscdevice.h> 
#include <linux/gpio.h> 
#include <linux/earlysuspend.h> 

#include <mach/mux.h>
#include <mach/hardware.h>
#include <mach/gpio.h>

#include <asm/uaccess.h>
#include <linux/delay.h>
#include <linux/input.h>
#include <linux/workqueue.h>
#include <linux/freezer.h>


#include "common.h" 
#include "ak8973b.h"
#include "ak8973b_i2c.h"

static char ak_e2prom_data[3] ;

/*----------------------------------------------------------------------------*/
//Description : Resetting AKECS
//WHO : AKEK GWLEE
//DATE : 2008 12 08
/*----------------------------------------------------------------------------*/
void AKECS_Reset (void)
{
	trace_in() ;

    gpio_set_value(OMAP3430_GPIO_COMPASS_RST, GPIO_LEVEL_LOW);
    udelay(120);
    gpio_set_value(OMAP3430_GPIO_COMPASS_RST, GPIO_LEVEL_HIGH);
    gprintk("AKECS RESET COMPLETE\n");

    trace_out() ;
}

/*----------------------------------------------------------------------------*/
//Description : Setting measurement to AKECS
//WHO : AKEK GWLEE
//DATE : 2008 12 08
/*----------------------------------------------------------------------------*/
int AKECS_SetMeasure (void)
{
    char buffer[2];

    trace_in() ;

    gprintk("MEASURE MODE\n");
    /* Set measure mode */
    buffer[0] = AKECS_REG_MS1;
    buffer[1] = AKECS_MODE_MEASURE;

    trace_out() ;

    /* Set data */
    return AKI2C_TxData(buffer, 2);
}

/*----------------------------------------------------------------------------*/
//Description : Setting EEPROM to AKECS
//WHO : AKEK GWLEE
//DATE : 2008 12 08
/*----------------------------------------------------------------------------*/
int AKECS_SetE2PRead ( void )
{
    char buffer[2];

    trace_in() ;

    /* Set measure mode */
    buffer[0] = AKECS_REG_MS1;
    buffer[1] = AKECS_MODE_E2P_READ;

	trace_out() ;

    /* Set data */
    return AKI2C_TxData(buffer, 2);
}


/*----------------------------------------------------------------------------*/
//Description : Power down to AKECS
//WHO : AKEK GWLEE
//DATE : 2008 12 08
/*----------------------------------------------------------------------------*/
int AKECS_PowerDown (void)
{
    char buffer[2];
    int ret;

	trace_in() ;

    /* Set powerdown mode */
    buffer[0] = AKECS_REG_MS1;
    buffer[1] = AKECS_MODE_POWERDOWN;
    /* Set data */
    ret = AKI2C_TxData(buffer, 2);
    if (ret < 0)
        return ret;

    /* Dummy read for
     * clearing INT pin */
    buffer[0] = AKECS_REG_TMPS;
    /* Read data */
    ret = AKI2C_RxData(buffer, 1);
    if (ret < 0)
    {
    	trace_out() ;
        return
            ret;
    }

	trace_out() ;
    return
        ret;
}

/*----------------------------------------------------------------------------*/
//Description : Get EEPROM Data to AKECS
//WHO : AKEK GWLEE
//DATE : 2008 12 08
/*----------------------------------------------------------------------------*/
int AKECS_GetEEPROMData (void)
{
    int ret;
    char buffer[RBUFF_SIZE + 1];

	trace_in() ;

    ret = AKECS_SetE2PRead();
    if (ret < 0) 
    	return ret;

    memset(buffer, 0, RBUFF_SIZE + 1);
    buffer[0] = AKECS_EEP_EHXGA;
    ret =  AKI2C_RxData(buffer, 3);

    if (ret < 0) 
    	return ret;

    ak_e2prom_data[0]= buffer[0];
    ak_e2prom_data[1]= buffer[1];
    ak_e2prom_data[2]= buffer[2];
    gprintk("AKE2PROM_Data-->%d , %d, %d----\n", ak_e2prom_data[0],ak_e2prom_data[1],ak_e2prom_data[2] ) ;

    trace_out() ;
    return ret;
}


int AKECS_SetMode(char mode)
{
    int ret = 0;
    trace_in() ;

    switch (mode) {
        case AKECS_MODE_MEASURE:
            ret = AKECS_SetMeasure();
            break;
        case AKECS_MODE_E2P_READ:
                ret = AKECS_SetE2PRead();
            break;
        case AKECS_MODE_POWERDOWN:
                ret = AKECS_PowerDown();
            break;
        default:
            return -EINVAL;
    }

    /* wait at least 300us after changing mode */
    msleep(1);

    trace_out() ;
    return
        ret;
}

int AKECS_TransRBuff(char *rbuf, int size)
{
	trace_in() ;

    if(size < RBUFF_SIZE + 1)
        return -EINVAL;

    // read C0 - C4
    rbuf[0] = AKECS_REG_ST;

    trace_out() ;
    return AKI2C_RxData(rbuf, RBUFF_SIZE + 1);
}



int AKECS_GetData (short *rbuf)
{
    int ret;
    char buffer[RBUFF_SIZE + 1];

	trace_in() ;

    memset(buffer, 0, RBUFF_SIZE + 1);
    buffer[0] = AKECS_REG_TMPS;

    ret =  AKI2C_RxData(buffer, 4);  //temp, x, y, z
    if(ret<0) {
        printk(KERN_ERR "AKECS_GetData failed--------------\n");
        return ret;
    }
    else    {
        rbuf[0] = 35 + (120 -buffer[0])*10/16;
        rbuf[1] = buffer[1]; 
        rbuf[2] = buffer[2];
        rbuf[3] = buffer[3]; 
        printk("AKECS_Get_MAG: temp = %d, x= %d, y= %d, z= %d\n", rbuf[0],rbuf[1],rbuf[2],rbuf[3]) ;
    } 

    trace_out() ;
    return
        ret;
}

void AKECS_Report_Value(short* rbuf)
{
	trace_in() ;

	debug( "ABS_RX= %d\t,ABS_RY= %d\t, ABS_RZ= %d", rbuf[0], rbuf[1], rbuf[2] );
	debug( "ABS_HATOX= %d\t,ABS_HATOY= %d\t, ABS_BRAKEZ= %d", rbuf[9],rbuf[10], rbuf[11] );
	debug( "ABS_RUDDER= %d\t,ABS_THROTTLE= %d", rbuf[4], rbuf[3] );

    debug( "m_flag= %d\t, t_flag= %d\t, mv_flag= %d", atomic_read(&m_flag), atomic_read(&t_flag), atomic_read(&mv_flag) ) ;

    /*if flag is set, execute report */
    /* Report magnetic sensor information */
    if (atomic_read(&m_flag)) {
        input_report_abs(input_dev, ABS_RX, rbuf[0]);
        input_report_abs(input_dev, ABS_RY, rbuf[1]);
        input_report_abs(input_dev, ABS_RZ, rbuf[2]);
        input_report_abs(input_dev, ABS_RUDDER, rbuf[4]); // HDOE
        debug( "input_report_abs() m_flag" );
    }

    /* Report * temperature * information * */
    if (atomic_read(&t_flag))
        {
            input_report_abs(input_dev, ABS_THROTTLE, rbuf[3]);
        debug( "input_report_abs() t_flag" );
        }

    if (atomic_read(&mv_flag))
        {
            input_report_abs(input_dev, ABS_HAT0X, rbuf[9]);
            input_report_abs(input_dev, ABS_HAT0Y, rbuf[10]);
            input_report_abs(input_dev, ABS_BRAKE, rbuf[11]);
            input_report_abs(input_dev, ABS_RUDDER, rbuf[4]); // HDOE
            debug( "input_report_abs() mv_flag" );
        }

    input_sync(input_dev);

	trace_out() ;
}

void AKECS_DATA_Measure(void)
{
    short  value[12];
    short mag_sensor[4] ={0, 0, 0, 0};

	trace_in() ;

    AKECS_GetData(mag_sensor);
    value[0]=0;
    value[1]=0;
    value[2]=0;
    value[3]=mag_sensor[0];     /* temparature
                                 */
    value[4]=0;
    value[5]=0;
    value[6]=0;
    value[7]=0;
    value[8]=0;
    value[9]=mag_sensor[1];
    /* mag_x */
    value[10]=mag_sensor[2];
    /* mag_y */
    value[11]=mag_sensor[3];
    /* mag_z */

    AKECS_Report_Value( value );

    trace_out() ;
}


