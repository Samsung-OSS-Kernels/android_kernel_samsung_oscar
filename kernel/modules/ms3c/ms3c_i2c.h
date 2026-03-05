#ifndef _AK_I2C_DRV_H
#define _AK_I2C_DRV_H

extern int ms3c_i2c_drv_init(void);
extern int ms3c_i2c_drv_exit(void);

extern int AKI2C_RxData( char*, int ) ;
extern int AKI2C_TxData( char*, int ) ;

#endif

