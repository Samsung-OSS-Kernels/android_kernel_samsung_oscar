#ifndef __bma023_ACC_HEADER__
#define __bma023_ACC_HEADER__

#include "bma023_dev.h"
#include "bma023_i2c.h"
#include "bma023.h"

#define ACC_DEV_NAME "accel"
#define ACC_DEV_MAJOR 241

//#define DEFAULT_POLLING_INTERVAL    (3*HZ)
#define DEFAULT_POLLING_INTERVAL    	50

#define TIMER_ON                        1
#define TIMER_OFF                       0

#define bma023_POWER_OFF               0
#define bma023_POWER_ON                1

#define STANDBY                         0
#define NORMAL                          1

#define ACCEL                           0
#define COMPASS                         1

typedef struct
{
	struct timer_list*  polling_timer ;
	unsigned long       polling_time ;
	unsigned int        current_timer_state ;
	unsigned int        saved_timer_state ;
} bma023_timer_t ;

typedef struct 
{
	int x ;
	int y ;
	int z ;
} bma023_axis_t ;

typedef struct
{
//	unsigned char*  name ;
	int    zero_g_offset ;
	int    divide_unit ;
    bma023_axis_t       axis ;
    int     x_y_axis_changed ;
} bma023_convert_t ;

extern int bma023_status ;
extern void (*bma023_report_func)(bma023acc_t*) ;
extern bma023_timer_t   bma023_timer ;
extern bma023_convert_t bma023_convert ;

extern int bma023_timer_init( void ) ;
extern int bma023_timer_exit( void ) ;
extern int bma023_timer_enable( unsigned long timeout ) ;
extern int bma023_timer_disable( void ) ;
extern void bma023_timer_timeout( unsigned long dataAddr ) ;
extern unsigned long bma023_timer_get_polling_time( void ) ;
extern void bma023_timer_set_polling_time( unsigned long timeout ) ;

extern void bma023_report_sensorhal( bma023acc_t* ) ;
extern void bma023_report_akmd2( bma023acc_t* ) ;
extern void bma023_report_sensorhal_akmd2( bma023acc_t* ) ;
extern void bma023_report_calibration( bma023acc_t* ) ;


#endif
