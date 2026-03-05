#ifndef _ts06_DEV_H
#define _ts06_DEV_H

#include <linux/i2c.h>

#include "ts06.h"

/*Function prototypes*/
extern int ts06_dev_init(struct i2c_client *); // dev.c
extern int ts06_dev_exit(void);	// dev.c

extern void ts06_dev_mutex_init(void); // dev.c

extern int ts06_dev_set_status( int, int ) ;
extern int ts06_dev_get_status( void ) ;

#endif

