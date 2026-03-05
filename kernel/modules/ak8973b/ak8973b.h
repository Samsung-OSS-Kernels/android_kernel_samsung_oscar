/*
 * Definitions for ak8973 compass chip.
 */
#ifndef AK8973B_H
#define AK8973B_H


#include <linux/ioctl.h>
#include <linux/earlysuspend.h>
#include <linux/input.h> 
#include <mach/mux.h>

#define GPIO_LEVEL_LOW              0
#define GPIO_LEVEL_HIGH             1  


/*
#define OMAP3430_GPIO_COMPASS_INT   114

#if (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU00 || CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU01)
#define OMAP3430_GPIO_COMPASS_RST   181
#else
#define OMAP3430_GPIO_COMPASS_RST   164
#endif
*/

// for dummy rst and int pin, but these are not used because init function
// returns -1
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV < HALO_REV04)
#define OMAP3430_GPIO_COMPASS_INT   34
#define OMAP3430_GPIO_COMPASS_RST   35
#else
#define OMAP3430_GPIO_COMPASS_INT   OMAP_GPIO_COMPASS_INT  
#define OMAP3430_GPIO_COMPASS_RST   OMAP_GPIO_COMPASS_RST
#endif

#define AK8973_IRQ                  OMAP_GPIO_IRQ(OMAP_GPIO_COMPASS_INT)
#define AK8973_RST                  OMAP_GPIO_IRQ(OMAP_GPIO_COMPASS_RST)


typedef struct
{
    int x ;
    int y ;
    int z ;
} ak8973b_mag_axis_t ;

typedef struct 
{
//	unsigned char*  name ;
//	float           divide_unit ;
	float           mag_divide_unit ;
	float           ori_divide_unit ;
	int hlayout_11 ;
	int hlayout_12 ;
	int hlayout_13 ;
	int hlayout_21 ;
	int hlayout_22 ;
	int hlayout_23 ;
	int hlayout_31 ;
	int hlayout_32 ;
	int hlayout_33 ;
	ak8973b_mag_axis_t   mag_axis ;
	ak8973b_mag_axis_t   ori_axis ;
} ak8973b_convert_t ;

#if defined(CONFIG_SENSORS_SUPPORT_OMS)

#define POWER_ON		1
#define POWER_OFF		0

#define AK8973B_ON		0
#define AK8973B_THREAD		1
#define AK8973B_NEWDATA		2
#define AK8973B_FIRST_TIME	3
#define AK8973B_ESTIMATING	4
typedef struct
{
	int power_state;
	int polling_interval;
	int threshold;
	volatile unsigned long state;
} AK8973B_internal_state_t;

#endif

/* Compass device dependent definition */
#define AKECS_MODE_MEASURE  0x00    /* Starts measurement. Please use AKECS_MODE_MEASURE_SNG */

/* or AKECS_MODE_MEASURE_SEQ instead of this. */
#define AKECS_MODE_PFFD     0x01    /* Start pedometer and free fall detect. */
#define AKECS_MODE_E2P_READ 0x02    /* E2P access mode (read). */
#define AKECS_MODE_POWERDOWN    0x03    /* Power down mode */
#define AKECS_MODE_MEASURE_SNG  0x10    /* Starts single measurement */
#define AKECS_MODE_MEASURE_SEQ  0x11    /* Starts sequential measurement */

/* Default register settings */
#define CSPEC_AINT      0x01    /* Amplification for acceleration sensor */
#define CSPEC_SNG_NUM       0x01    /* Single measurement mode */
#define CSPEC_SEQ_NUM       0x02    /* Sequential measurement mode */
#define CSPEC_SFRQ_32       0x00    /* Measurement frequency: 32Hz */
#define CSPEC_SFRQ_64       0x01    /* Measurement frequency: 64Hz */
#define CSPEC_MCS       0x07    /* Clock frequency */
#define CSPEC_MKS       0x01    /* Clock type: CMOS level */
#define CSPEC_INTEN     0x01    /* Interruption pin enable: Enable */

#define RBUFF_SIZE		31	/* Rx buffer size */
#define MAX_CALI_SIZE	0x1000U	/* calibration buffer size */
#define AKECS_REG_ST		0xC0
#define AKECS_REG_TMPS		0xC1
#define AKECS_REG_H1X		0xC2
#define AKECS_REG_H1Y		0xC3
#define AKECS_REG_H1Z		0xC4
#define AKECS_REG_MS1		0xE0

#define AKECS_REG_HXDA		0xE1
#define AKECS_REG_HYDA		0xE2
#define AKECS_REG_HZDA		0xE3
#define AKECS_REG_HXGA		0xE4
#define AKECS_REG_HYGA		0xE5
#define AKECS_REG_HZGA		0xE6

// AKECS EEPROM address
#define AKECS_EEP_ETS		  0x62
#define AKECS_EEP_EVIR		0x63
#define AKECS_EEP_EIHE		0x64
#define AKECS_EEP_ETST		0x65
#define AKECS_EEP_EHXGA	  0x66
#define AKECS_EEP_EHYGA	  0x67
#define AKECS_EEP_EHZGA	  0x68
#define AKMIO				0xA1

/* IOCTLs for AKM library */
#define ECS_IOCTL_INIT                  _IO(AKMIO, 0x01)
#define ECS_IOCTL_WRITE                 _IOW(AKMIO, 0x02, char[5])
#define ECS_IOCTL_READ                  _IOWR(AKMIO, 0x03, char[5])
#define ECS_IOCTL_RESET      	          _IO(AKMIO, 0x04)
#define ECS_IOCTL_INT_STATUS            _IO(AKMIO, 0x05)
#define ECS_IOCTL_FFD_STATUS            _IO(AKMIO, 0x06)
#define ECS_IOCTL_SET_MODE              _IOW(AKMIO, 0x07, short)
#define ECS_IOCTL_GETDATA               _IOR(AKMIO, 0x08, char[RBUFF_SIZE+1])
#define ECS_IOCTL_GET_NUMFRQ            _IOR(AKMIO, 0x09, char[2])
#define ECS_IOCTL_SET_PERST             _IO(AKMIO, 0x0A)
#define ECS_IOCTL_SET_G0RST             _IO(AKMIO, 0x0B)
#define ECS_IOCTL_SET_YPR               _IOW(AKMIO, 0x0C, short[12])
#define ECS_IOCTL_GET_OPEN_STATUS       _IOR(AKMIO, 0x0D, int)
#define ECS_IOCTL_GET_CLOSE_STATUS      _IOR(AKMIO, 0x0E, int)
#define ECS_IOCTL_GET_CALI_DATA         _IOR(AKMIO, 0x0F, char[MAX_CALI_SIZE])
#define ECS_IOCTL_GET_DELAY             _IOR(AKMIO, 0x30, short)
#define ECS_IOCTL_GET_INITIAL_VALUE     _IOR(AKMIO, 0x31, ak8973b_convert_t ) 
#define ECS_IOCTL_GET_HDOE              _IOR(AKMIO, 0x32, int ) 
#define ECS_IOCTL_SET_HDOE              _IOR(AKMIO, 0x33, int ) 

/* IOCTLs for APPs */
#define ECS_IOCTL_APP_SET_MODE		_IOW(AKMIO, 0x10, short)
#define ECS_IOCTL_APP_SET_MFLAG		_IOW(AKMIO, 0x11, short)
#define ECS_IOCTL_APP_GET_MFLAG		_IOW(AKMIO, 0x12, short)
#define ECS_IOCTL_APP_SET_AFLAG		_IOW(AKMIO, 0x13, short)
#define ECS_IOCTL_APP_GET_AFLAG		_IOR(AKMIO, 0x14, short)
#define ECS_IOCTL_APP_SET_TFLAG		_IOR(AKMIO, 0x15, short)
#define ECS_IOCTL_APP_GET_TFLAG		_IOR(AKMIO, 0x16, short)
#define ECS_IOCTL_APP_RESET_PEDOMETER   _IO(AKMIO, 0x17)
#define ECS_IOCTL_APP_SET_DELAY		_IOW(AKMIO, 0x18, short)
#define ECS_IOCTL_APP_GET_DELAY		ECS_IOCTL_GET_DELAY
#define ECS_IOCTL_APP_SET_MVFLAG	_IOW(AKMIO, 0x19, short)	/* Set raw magnetic vector flag */
#define ECS_IOCTL_APP_GET_MVFLAG	_IOR(AKMIO, 0x1A, short)	/* Get raw magnetic vector flag */
#define ECS_IOCTL_APP_SET_PFLAG		_IOW(AKMIO, 0x1B, short)
#define ECS_IOCTL_APP_GET_PFLAG		_IOR(AKMIO, 0x1C, short)

#define AK8973B_PERIOD 500000000 //0.5 sec

struct akm8976_platform_data {
	int reset;
	int clk_on;
	int intr;
};

extern struct input_dev* input_dev ;
extern ak8973b_convert_t ak8973b_convert ;

extern atomic_t open_count ;
extern atomic_t open_flag ;
extern atomic_t reserve_open_flag ;
extern atomic_t m_flag ;    // for ORIENTATION sensor
extern atomic_t t_flag ;    // for TEMPERATURE sensor
extern atomic_t mv_flag ;   // for MAGNETIC_FIELD sensor

#endif

