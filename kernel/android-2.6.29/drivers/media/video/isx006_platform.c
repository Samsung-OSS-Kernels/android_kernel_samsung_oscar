/*
 * linux/arch/arm/mach-omap2/board-3430ldp.c
 *
 * Copyright (C) 2008 Texas Instruments Inc.
 *
 * Modified from mach-omap2/board-3430sdp.c
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *****************************************************
 *****************************************************
 * /drivers/media/video/isx006_platform.c
 *
 * ISX006 sensor driver file related to platform
 *
 * Modified by quartz.jang in Samsung Electronics
 */
 
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/input.h>
#include <mach/gpio.h>
#include <mach/hardware.h>
#include <mach/mux.h>
#include <media/v4l2-int-device.h>
#include "omap34xxcam.h"
#include <../drivers/media/video/isp/ispreg.h>
#include "isx006.h"
#include "cam_pmic.h"

#include "dprintk.h"
int isx006_enable_gpio(void);

static struct v4l2_ifparm ifparm_isx006 = {

  //.capability = V4L2_IF_CAP_SOC,
  .if_type = V4L2_IF_TYPE_BT656, // fix me
  .u = {
    .bt656 = {
      .frame_start_on_rising_vs = 0,
      .latch_clk_inv = 0,
      .mode = V4L2_IF_TYPE_BT656_MODE_NOBT_8BIT, 
      .clock_min = ISX006_XCLK,
      .clock_max = ISX006_XCLK,
      .clock_curr = ISX006_XCLK,
    },
  },
};

static struct omap34xxcam_sensor_config isx006_hwc = {
  //.sensor_isp = V4L2_IF_CAP_SOC,
  .sensor_isp = 1,
  .xclk = OMAP34XXCAM_XCLK_A,
};

struct isp_interface_config isx006_if_config = {
  .ccdc_par_ser = ISP_PARLL,
  .dataline_shift = 0x2,
  .hsvs_syncdetect = ISPCTRL_SYNC_DETECT_VSFALL,
  /*
  .vdint0_timing = 0,
  .vdint1_timing = 0,
  */
  .strobe = 0x0,
  .prestrobe = 0x0,
  .shutter = 0x0,
  .u.par.par_bridge = 0x3,
  .u.par.par_clk_pol = 0x0,
};

int isx006_enable_gpio()
{
#if TI_DEFAULT_MUX_CONFIG  
  int i;

  dprintk(CAM_INF, "isx006_enable_gpio is called...\n");

  omap_cfg_reg(B23_34XX_GPIO167);     //CAM_LEVEL_CTRL      
  omap_cfg_reg(AE1_34XX_GPIO152_OUT); //CAM_EN gpio
  omap_cfg_reg(C23_34XX_CAM_FLD);     //CAM_RST
  omap_cfg_reg(B23_34XX_CAM_WEN);     //VGA_SEL

  omap_cfg_reg(A24_34XX_CAM_HS);      //HS
  omap_cfg_reg(A23_34XX_CAM_VS);      //VS
  omap_cfg_reg(C25_34XX_CAM_XCLKA);   //MCLK
  omap_cfg_reg(C27_34XX_CAM_PCLK);    //PCLK
  
  omap_cfg_reg(AG17_34XX_CAM_D0);     
  omap_cfg_reg(B24_34XX_CAM_D2);     
  omap_cfg_reg(C24_34XX_CAM_D3);     
  omap_cfg_reg(D24_34XX_CAM_D4);      //D0
  omap_cfg_reg(A25_34XX_CAM_D5);      //D1
  omap_cfg_reg(K28_34XX_CAM_D6);      //D2
  omap_cfg_reg(L28_34XX_CAM_D7);      //D3
  omap_cfg_reg(K27_34XX_CAM_D8);      //D4
  omap_cfg_reg(L27_34XX_CAM_D9);      //D5
  omap_cfg_reg(B25_34XX_CAM_D10);     //D6
  omap_cfg_reg(C26_34XX_CAM_D11);     //D7
  

  for (i=A24_34XX_CAM_HS;i<K8_34XX_GPMC_WAIT2+1;i++)
  {
    omap_cfg_reg(i);
  }
#endif // TI_DEFAULT_MUX_CONFIG 

  return 0; 
}

static int isx006_sensor_power_set(enum v4l2_power power)
{
  static enum v4l2_power previous_pwr = V4L2_POWER_OFF;

  int val;

  dprintk(CAM_INF, "isx006_sensor_power_set is called...\n");
  
  switch (power) 
  {
    case V4L2_POWER_OFF:
      dprintk(CAM_DBG, ISX006_MOD_NAME "isx006_sensor_power_set(off) called!!\n");

	  gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 0);
	  mdelay(2);

	  isp_set_xclk(0, 0);
	  mdelay(2);

//	  gpio_direction_output(OMAP3430_GPIO_CAMERA_LEVEL_CTRL, 1);
//	  mdelay(2);
	  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 0);
	  mdelay(10);

	  /* Power Down Sequence */
//	  gpio_free(OMAP3430_GPIO_CAMERA_LEVEL_CTRL);
	  gpio_free(OMAP3430_GPIO_CAMERA_EN);
	  gpio_free(OMAP3430_GPIO_CAMERA_RST);
	  gpio_free(OMAP3430_GPIO_CAMERA_ISP_INT);
	  gpio_free(OMAP3430_GPIO_CAMERA_STBY);
	  gpio_free(OMAP3430_GPIO_VGA_STBY);
	  gpio_free(OMAP3430_GPIO_VGA_RST);
      break;

    case V4L2_POWER_ON:
      /* Power Up Sequence */
      /* Request and configure gpio pins */
      dprintk(CAM_DBG, ISX006_MOD_NAME "isx006_sensor_power_set(on) called!!\n");
      
      isp_configure_interface(&isx006_if_config);

      if (previous_pwr == V4L2_POWER_OFF) 
      {                
        /* config all camera gpio mux settings */
        isx006_enable_gpio();       

//		if (gpio_request(OMAP3430_GPIO_CAMERA_LEVEL_CTRL,"CAM LEVEL CTRL") != 0)
//		{
//			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_CAMERA_LEVEL_CTRL);
//			return -EIO;
//		}

		if (gpio_request(OMAP3430_GPIO_CAMERA_EN,"CAM EN") != 0)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_CAMERA_EN);
			return -EIO;
		}

		if (gpio_request(OMAP3430_GPIO_CAMERA_RST,"CAM RST") != 0)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_CAMERA_RST);
			return -EIO;
		}

		if (gpio_request(OMAP3430_GPIO_CAMERA_STBY,"CAM STBY") != 0)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_CAMERA_STBY);
			return -EIO;
		}

		if (gpio_request(OMAP3430_GPIO_CAMERA_ISP_INT,"CAM INT") != 0)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_CAMERA_ISP_INT);
			return -EIO;
		}

		if (gpio_request(OMAP3430_GPIO_VGA_STBY,"VGA STDBY") != 0)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_VGA_STBY);
			return -EIO;
		}

		if (gpio_request(OMAP3430_GPIO_VGA_RST,"VGA CAM RST") != 0)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Could not request GPIO %d",OMAP3430_GPIO_VGA_RST);
				
			return -EIO;
		}

                /* PMIC init */
                cam_pmic_write_reg(0x01, 0x79); //LDO1 2.8V
                cam_pmic_write_reg(0x02, 0x79); //LDO2 2.8V
                cam_pmic_write_reg(0x03, 0x6C); //LDO3 1.8V
                cam_pmic_write_reg(0x04, 0xF1); //LDO4 1.8V  
                cam_pmic_write_reg(0x05, 0xEC); //LDO5 1.8V
                cam_pmic_write_reg(0x06, 0x09); //BUCK 1.2V  

		/* Reset the GPIO pins */
		gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 0);
//		gpio_direction_output(OMAP3430_GPIO_CAMERA_LEVEL_CTRL, 1);
		gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 0);
		
		isp_set_xclk(0,0);

		gpio_direction_output(OMAP3430_GPIO_VGA_RST, 0);
		gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 0);
		mdelay(10);

//		gpio_direction_output(OMAP3430_GPIO_CAMERA_LEVEL_CTRL, 0);
//		mdelay(2);
		
		/* Enable sensor module power */
		gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 1);
		mdelay(10);

		/* Clock Enable */
		isp_set_xclk(ISX006_XCLK, 0);
		mdelay(10);

		gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 1);
		mdelay(20);

//		sony_cmdlist(init_cam);
//		mdelay(100);

//		gpio_direction_output(OMAP3430_GPIO_CAMERA_LEVEL_CTRL, 1);
//		mdelay(2);
	  }
      break;

    case V4L2_POWER_STANDBY:
      dprintk(CAM_DBG, ISX006_MOD_NAME "isx006_sensor_power_set(standby) called!!\n");
      mdelay(10);
      break;

    case V4L2_POWER_RESUME:
      dprintk(CAM_DBG, ISX006_MOD_NAME "isx006_sensor_power_set(resume) called!!\n");
      mdelay(10);
      break;
  }
  
  previous_pwr = power;

  return 0;
}


static int isx006_ifparm(struct v4l2_ifparm *p)
{
  dprintk(CAM_INF, "isx006_ifparm is called...\n");
  
  *p = ifparm_isx006;
  
  return 0;
}


static int isx006_sensor_set_prv_data(void *priv)
{
  struct omap34xxcam_hw_config *hwc = priv;

  dprintk(CAM_INF, "isx006_sensor_set_prv_data is called...\n");

  hwc->u.sensor.xclk = isx006_hwc.xclk;
  hwc->u.sensor.sensor_isp = isx006_hwc.sensor_isp;
  hwc->dev_index = 0;
  hwc->dev_minor = 0;
  hwc->dev_type = OMAP34XXCAM_SLAVE_SENSOR;
  //hwc->interface_type = ISP_PARLL;

  return 0;
}


struct isx006_platform_data nowplus_isx006_platform_data = {
  .power_set      = isx006_sensor_power_set,
  .priv_data_set  = isx006_sensor_set_prv_data,
  .ifparm         = isx006_ifparm,
};
