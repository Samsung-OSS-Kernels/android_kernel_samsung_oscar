#ifndef __bma023_I2C_HEADER__
#define __bma023_I2C_HEADER__

char  i2c_acc_bma023_read (u8, u8 *, unsigned int);
char  i2c_acc_bma023_write(u8 reg, u8 *val);

extern int  bma023_i2c_drv_init(void);
extern void bma023_i2c_drv_exit(void);

#endif
