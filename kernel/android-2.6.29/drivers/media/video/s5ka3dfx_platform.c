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
 * modules/camera/s5ka3dfx_platform.c
 *
 * S5KA3DFX sensor driver file related to platform
 *
 * Modified by paladin in Samsung Electronics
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
#include "s5ka3dfx.h"
#include "cam_pmic.h"

#if (CAM_S5KA3DFX_DBG_MSG)
#include "dprintk.h"
#else
#define dprintk(x, y...)
#endif

#ifdef CONFIG_MACH_HALO
#include <mach/control.h>
static u16 control_pbias_offset;
#endif

static struct v4l2_ifparm ifparm_s5ka3dfx = {
  .if_type = V4L2_IF_TYPE_BT656, // fix me
  .u = {
    .bt656 = {
      .frame_start_on_rising_vs = 0,
      .latch_clk_inv = 0,
      .mode = V4L2_IF_TYPE_BT656_MODE_NOBT_8BIT, 
      .clock_min = S5KA3DFX_XCLK,
      .clock_max = S5KA3DFX_XCLK,
      .clock_curr = S5KA3DFX_XCLK,
    },
  },
};

static struct omap34xxcam_sensor_config s5ka3dfx_hwc = {
  .sensor_isp = 1,
  .xclk = OMAP34XXCAM_XCLK_A,
};

struct isp_interface_config s5ka3dfx_if_config = {
  .ccdc_par_ser = ISP_PARLL,
  .dataline_shift = 0x2,
  .hsvs_syncdetect = ISPCTRL_SYNC_DETECT_VSRISE,
  .wait_hs_vs = 0x03,
  .strobe = 0x0,
  .prestrobe = 0x0,
  .shutter = 0x0,
  .u.par.par_bridge = 0x3,
#ifdef CONFIG_MACH_OSCAR 
  .u.par.par_clk_pol = 0x1,
#else
  .u.par.par_clk_pol = 0x0,
#endif
};

#if defined (CONFIG_MACH_ARCHER) || defined (CONFIG_MACH_HALO) // PROJECT DIVISTION START ///////////

static int s5ka3dfx_stadby_gpio(void)
{
  dprintk(CAM_INF, S5KA3DFX_MOD_NAME "s5ka3dfx_stadby_gpio is called...\n");
  
  /* Reset the GPIO pins */        
  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 0);
  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P8V_EN, 0);  
  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P2V_EN, 0);  
  gpio_direction_output(OMAP3430_GPIO_CAMERA_STBY, 0);
  gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 0);    
  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 0);        
  gpio_direction_output(OMAP3430_GPIO_VGA_RST, 0); 

  /* XCLK init */
  isp_set_xclk(0,0);

  /* VGA switch off */
  gpio_direction_output(OMAP3430_GPIO_VGA_SEL, 1);

  /* Enable sensor module power */     
  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 1);
  mdelay(2);  

  /* PMIC init (need to cam_en high) */
  if(cam_pmic_write_reg(0x01, 0x79) != 0)
  {//LDO1 2.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO1 2.8V");
    return -EIO;      
  } 
  
  if(cam_pmic_write_reg(0x02, 0x79) != 0)
  {//LDO2 2.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO2 2.8V");
    return -EIO;       
  }
  
  if(cam_pmic_write_reg(0x03, 0x79) != 0)
  {//LDO3 2.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO3 2.8V");
    return -EIO;       
  }
  
  if(cam_pmic_write_reg(0x04, 0xF1) != 0)
  {//LDO4 1.8V  
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO4 1.8V");
    return -EIO;       
  }
  
  if(cam_pmic_write_reg(0x05, 0xEC) != 0)
  {//LDO5 1.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO5 1.8V");
    return -EIO;       
  }
  
  if(cam_pmic_write_reg(0x06, 0x09) != 0)
  {//BUCK 1.2V  
    printk(S5KA3DFX_MOD_NAME "Could not request voltage BUCK 1.2V");
    return -EIO;       
  }

  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P2V_EN, 1);
  mdelay(2);

  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P8V_EN, 1);
  mdelay(2);

#if defined (CONFIG_MACH_HALO)
  /* Activate STBY */
//  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 1);     
//  mdelay(2);     
#endif
  
  /* Clock Enable */
  isp_set_xclk(S5KA3DFX_XCLK, 0);
  mdelay(2); 

  /* Activate STBY */
  gpio_direction_output(OMAP3430_GPIO_CAMERA_STBY, 1);
  mdelay(2);

  /* Activate Reset */
  gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 1);
  mdelay(10);

  gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 0);
  mdelay(2);

  gpio_direction_output(OMAP3430_GPIO_CAMERA_STBY, 0);
  mdelay(2);     

  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P2V_EN, 0);
  mdelay(2);  

 //remove 2010.05.10 GreatOne
  /* VGA switch on */
//  gpio_direction_output(OMAP3430_GPIO_VGA_SEL, 0);

  /* PMIC init (need to cam_en high)*/
  if(cam_pmic_write_reg(0x08, 0x8A) != 0)
  {//Disable BUCK, LDO1, LDO3, LDO5
    printk(S5KA3DFX_MOD_NAME "Could not request enable voltage");
    return -EIO;       
  }  

  return 0;
}

#endif

static int s5ka3dfx_enable_gpio(void)
{
  dprintk(CAM_INF, S5KA3DFX_MOD_NAME "s5ka3dfx_enable_gpio is called...\n");

#if defined (CONFIG_MACH_ARCHER) || defined (CONFIG_MACH_HALO) // PROJECT DIVISTION START ///////////
  
  /* Request and configure gpio pins */
  if (gpio_request(OMAP3430_GPIO_CAMERA_EN,"CAM EN") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_CAMERA_EN);
    return -EIO;
  } 

  if (gpio_request(OMAP3430_GPIO_CAMERA_1P2V_EN,"CAMERA_1P2V_EN EN") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_CAMERA_1P2V_EN);
    return -EIO;
  }   

  if (gpio_request(OMAP3430_GPIO_CAMERA_1P8V_EN,"CAMERA 1P8V EN") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_CAMERA_1P8V_EN);
    return -EIO;
  }   

  if (gpio_request(OMAP3430_GPIO_CAMERA_STBY,"CAMERA_STBY EN") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_CAMERA_STBY);
    return -EIO;
  }   

  if (gpio_request(OMAP3430_GPIO_CAMERA_RST,"CAMERA_RST EN") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_CAMERA_RST);
    return -EIO;
  }   

  if (gpio_request(OMAP3430_GPIO_VGA_STBY,"CAM VGA STBY") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_VGA_STBY);
    return -EIO;
  }        

  if (gpio_request(OMAP3430_GPIO_VGA_RST,"CAM VGA RST") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_VGA_RST);
    return -EIO;
  }  

  if (gpio_request(OMAP3430_GPIO_VGA_SEL,"CAMERA VGA SELECT") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d\n", OMAP3430_GPIO_VGA_SEL);
    return -EIO;
  }    

  /* Set standby mode */
  s5ka3dfx_stadby_gpio();

  /* Activate STBY */
  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 1);     
  //remove delay for sequence spec
  //mdelay(2);     

  /* Clock Enable */
  isp_set_xclk(S5KA3DFX_XCLK, 0); //24MHz
  //remove delay for sequence spec
  //mdelay(2);   

 // change order 2010.05.10 GreatOne
  /* VGA switch on */ 
  gpio_direction_output(OMAP3430_GPIO_VGA_SEL, 0);
  mdelay(2);     
  
  /* Activate Reset */
  gpio_direction_output(OMAP3430_GPIO_VGA_RST, 1);
  mdelay(10);

#elif defined CONFIG_MACH_OSCAR /////////////////////////////////////////////////////////////////
  
  /* Request and configure gpio pins */
  if (gpio_request(OMAP3430_GPIO_CAMERA_EN,"CAM EN") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d", OMAP3430_GPIO_CAMERA_EN);
    return -EIO;
  } 

  if (gpio_request(OMAP3430_GPIO_VGA_STBY,"VGA STDBY") != 0)
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d", OMAP3430_GPIO_VGA_STBY);
    return -EIO;
  }

  if (gpio_request(OMAP3430_GPIO_VGA_RST,"CAM VGA RST") != 0) 
  {
    printk(S5KA3DFX_MOD_NAME "Could not request GPIO %d", OMAP3430_GPIO_VGA_RST);
    return -EIO;
  }        

  /* PMIC init */
  if(cam_pmic_write_reg(0x01, 0x79) != 0)
  {//LDO1 2.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO1 2.8V");
    return -EIO;      
  }  
  
  if(cam_pmic_write_reg(0x02, 0x79) != 0)
  {//LDO2 2.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO2 2.8V");
    return -EIO;       
  }
  
#if(CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV00)       
  if(cam_pmic_write_reg(0x03, 0x79) != 0)
  {//LDO3 2.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO3 2.8V");
    return -EIO;       
  }
#else
  if(cam_pmic_write_reg(0x03, 0x6C) != 0)
  {//LDO3 1.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO3 1.8V");
    return -EIO;       
  }
#endif

  if(cam_pmic_write_reg(0x04, 0xF1) != 0)
  {//LDO4 1.8V  
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO4 1.8V");
    return -EIO;       
  }
  
  if(cam_pmic_write_reg(0x05, 0xEC) != 0)
  {//LDO5 1.8V
    printk(S5KA3DFX_MOD_NAME "Could not request voltage LDO5 1.8V");
    return -EIO;       
  }
  
  if(cam_pmic_write_reg(0x06, 0x09) != 0)
  {//BUCK 1.2V  
    printk(S5KA3DFX_MOD_NAME "Could not request voltage BUCK 1.2V");
    return -EIO;       
  }

  /* Reset the GPIO pins */
  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 0);
  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 0);        
  gpio_direction_output(OMAP3430_GPIO_VGA_RST, 0);    

  isp_set_xclk(0,0);
  
  /* Enable sensor module power */     
  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 1);
  mdelay(2);  

  /* Activate STBY */
  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 1);     
  mdelay(2);        

  /* Clock Enable */
  isp_set_xclk(S5KA3DFX_XCLK, 0);
  mdelay(2); 

  /* Activate Reset */
  gpio_direction_output(OMAP3430_GPIO_VGA_RST, 1);
  mdelay(10);

#endif ////////////////////// PROJECT DIVISTION END /////////////////////////////////////

  return 0; 
}

static int s5ka3dfx_disable_gpio(void)
{
  dprintk(CAM_INF, S5KA3DFX_MOD_NAME "s5ka3dfx_disable_gpio is called...\n");

#if defined (CONFIG_MACH_ARCHER) || defined (CONFIG_MACH_HALO) // PROJECT DIVISTION START ///////////

  gpio_direction_output(OMAP3430_GPIO_CAMERA_RST, 0);
  mdelay(2);

  gpio_direction_output(OMAP3430_GPIO_CAMERA_STBY, 0);
  mdelay(2); 

  gpio_direction_output(OMAP3430_GPIO_VGA_RST, 0);
  mdelay(2);

 //change order 2010.05.10 GreatOne
  gpio_direction_output(OMAP3430_GPIO_VGA_SEL, 1);
  mdelay(2); 
  
  isp_set_xclk(0, 0);
  mdelay(2);

  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 0);
  mdelay(2);         

  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P8V_EN, 0);
  mdelay(2);      

  gpio_direction_output(OMAP3430_GPIO_CAMERA_1P2V_EN, 0);
  mdelay(2);  

  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 0);
  mdelay(2);

  //remove 2010.05.10 GreatOne
/*
  gpio_direction_output(OMAP3430_GPIO_VGA_SEL, 1);
  mdelay(2);    
*/

  gpio_free(OMAP3430_GPIO_VGA_RST);
  gpio_free(OMAP3430_GPIO_VGA_STBY);
  gpio_free(OMAP3430_GPIO_CAMERA_1P8V_EN);
  gpio_free(OMAP3430_GPIO_CAMERA_EN); 
  gpio_free(OMAP3430_GPIO_VGA_SEL);
  /*For camera stanby mode [[*/
  gpio_free(OMAP3430_GPIO_CAMERA_RST);
  gpio_free(OMAP3430_GPIO_CAMERA_STBY);
  gpio_free(OMAP3430_GPIO_CAMERA_1P2V_EN);
  /*For camera stanby mode ]]*/

#elif defined CONFIG_MACH_OSCAR /////////////////////////////////////////////////////////////////

  gpio_direction_output(OMAP3430_GPIO_VGA_RST, 0);
  mdelay(10);

  isp_set_xclk(0, 0);

  gpio_direction_output(OMAP3430_GPIO_VGA_STBY, 0);
  mdelay(2);         

  gpio_direction_output(OMAP3430_GPIO_CAMERA_EN, 0);
  mdelay(2);

  gpio_free(OMAP3430_GPIO_VGA_RST);
  gpio_free(OMAP3430_GPIO_VGA_STBY);
  gpio_free(OMAP3430_GPIO_CAMERA_EN);     

#endif ////////////////////// PROJECT DIVISTION END /////////////////////////////////////

  return 0;
}

static int s5ka3dfx_sensor_power_set(enum v4l2_power power)
{
  static enum v4l2_power s_previous_pwr = V4L2_POWER_OFF;

  dprintk(CAM_INF, S5KA3DFX_MOD_NAME "s5ka3dfx_sensor_power_set is called...\n");


#ifdef CONFIG_MACH_HALO
  u32 reg;
  u32 reg_origin;
  control_pbias_offset = OMAP343X_CONTROL_PBIAS_LITE;

  printk(KERN_ALERT "reg = 0x%x \n",reg);
  reg = omap_ctrl_readl(control_pbias_offset);
  reg_origin = reg;
  reg |=  OMAP343X_PBIASLITEPWRDNZ1;
  reg &= ~OMAP343X_PBIASLITEVMODE1;

  printk(KERN_ALERT  "reg = 0x%x \n",reg);
  
  omap_ctrl_writel(reg, control_pbias_offset);
  mdelay(10);
#endif

  switch (power) 
  {
    case V4L2_POWER_OFF:
    {
      s5ka3dfx_disable_gpio();
    }      
    break;

    case V4L2_POWER_ON:
    {
      isp_configure_interface(&s5ka3dfx_if_config);

#if defined (CONFIG_MACH_ARCHER) || defined (CONFIG_MACH_HALO) // PROJECT DIVISTION START ///////////
      if (s_previous_pwr != V4L2_POWER_OFF) 
      {
        s5ka3dfx_disable_gpio();
      }
#endif   

      s5ka3dfx_enable_gpio();       
    }
    break;

    case V4L2_POWER_STANDBY:
      break;

    case V4L2_POWER_RESUME:
      break;
  }
  
  s_previous_pwr = power;

  return 0;
}


static int s5ka3dfx_ifparm(struct v4l2_ifparm *p)
{
  dprintk(CAM_INF, S5KA3DFX_MOD_NAME "s5ka3dfx_ifparm is called...\n");
  
  *p = ifparm_s5ka3dfx;
  
  return 0;
}


static int s5ka3dfx_sensor_set_prv_data(void *priv)
{
  struct omap34xxcam_hw_config *hwc = priv;

  dprintk(CAM_INF, S5KA3DFX_MOD_NAME "s5ka3dfx_sensor_set_prv_data is called...\n");

  hwc->u.sensor.xclk = s5ka3dfx_hwc.xclk;
  hwc->u.sensor.sensor_isp = s5ka3dfx_hwc.sensor_isp;
  hwc->dev_index = 1;
  hwc->dev_minor = 5;
  hwc->dev_type = OMAP34XXCAM_SLAVE_SENSOR;

  return 0;
}


struct s5ka3dfx_platform_data nowplus_s5ka3dfx_platform_data = {
  .power_set      = s5ka3dfx_sensor_power_set,
  .priv_data_set  = s5ka3dfx_sensor_set_prv_data,
  .ifparm         = s5ka3dfx_ifparm,
};
