#ifndef _AK_I2C_DRV_H
#define _AK_I2C_DRV_H

extern int ak8973b_i2c_drv_init(void);
extern int ak8973b_i2c_drv_exit(void);

extern int AKI2C_RxData( char*, int ) ;
extern int AKI2C_TxData( char*, int ) ;

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	extern int AKI2C_blkread(u8, u8 *, u8) ;
#endif

#endif

