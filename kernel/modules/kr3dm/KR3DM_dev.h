#ifndef _KR3DM_DEV_H
#define _KR3DM_DEV_H

#include <linux/i2c.h>
#include <linux/workqueue.h>
#include <mach/hardware.h>

#include "KR3DM_main.h"

/*dev_state and mwup*/
#define ENABLED    1
#define DISABLED   0

/*operation mode, Add for AKMD2, joon.c.baek*/
#define ACCEL       0
#define COMPASS     1

#define STANDBY     0
#define NORMAL      1

#define STANDBY         0
#define ONLYACCEL       1
#define ONLYCOMPASS     2
#define ACCELCOMPASS    3

/*Function prototypes*/
extern int KR3DM_dev_init(struct i2c_client *);
extern int KR3DM_dev_exit(void);	

extern void KR3DM_dev_mutex_init(void); 

extern void KR3DM_dev_work_func(struct work_struct *);	

extern int KR3DM_dev_get_acc(KR3DM_acc_t *); 

extern int KR3DM_dev_set_operation_mode( int, int ) ;

extern int KR3DM_dev_set_status( int, int ) ;
extern int KR3DM_dev_get_status( void ) ;

extern int KR3DM_dev_enable(void);	
extern int KR3DM_dev_disable(void);

extern unsigned short KR3DM_dev_get_threshold(void);
extern void KR3DM_dev_set_threshold(unsigned short);

#endif

