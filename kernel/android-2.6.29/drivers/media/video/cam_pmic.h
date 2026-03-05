/*
 * modules/camera/cam_pmic.h
 *
 * Camera PMIC driver header file
 *
 * Written by paladin in Samsung Electronics
 */

#if CONFIG_MACH_ARCHER
#include <mach/archer.h>
#elif CONFIG_MACH_HALO
#include <mach/halo.h>
#elif CONFIG_MACH_OSCAR
#include <mach/oscar.h>
#elif CONFIG_MACH_TICKERTAPE
#include <mach/tickertape.h>
#endif


#ifndef CAM_PMIC_H
#define CAM_PMIC_H

#define CAM_PMIC_DBG          0
#define CAM_PMIC_DRIVER_NAME  "cam_pmic"
#define CAM_PMIC_MOD_NAME     "CAM_PMIC: "
#define CAM_PMIC_I2C_RETRY    10

#define ZEUS_CAM
#ifdef ZEUS_CAM
#if defined(CONFIG_MACH_ARCHER) || defined(CONFIG_MACH_OSCAR) || defined(CONFIG_MACH_HALO) 
#define CAM_PMIC_I2C_ADDR  0x7D
#elif CONFIG_MACH_TICKERTAPE ///// PR
#define CAM_PMIC_I2C_ADDR  0xA8>>1
#else
#define CAM_PMIC_I2C_ADDR  0x7D
#endif
#endif

struct cam_pmic {
  struct i2c_client *i2c_client;
};

#define CAM_PMIC_UNINIT_VALUE   0xFF

int cam_pmic_read_reg(u8 reg, u8* val);
int cam_pmic_write_reg(u8 reg, u8 val);
#endif /* ifndef CAM_PMIC_H */
