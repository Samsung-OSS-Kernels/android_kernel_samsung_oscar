/*
 * drivers/media/video/mt9p012.c
 *
 * mt9p012 sensor driver
 *
 *
 * Copyright (C) 2008 Texas Instruments.
 *
 * Leverage OV9640.c
 *
 * This file is licensed under the terms of the GNU General Public License
 * version 2. This program is licensed "as is" without any warranty of any
 * kind, whether express or implied.
 *****************************************************
 *****************************************************
 * /drivers/media/video/isx006.c
 *
 * ISX006 sensor driver source file
 *
 * Modified by quartz.jang in Samsung Electronics
 */

#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/interrupt.h>
#include <linux/irq.h>
#include <linux/firmware.h>
#include <mach/gpio.h>
#include <mach/hardware.h>
#include <media/v4l2-int-device.h>

#include "isx006.h"
#include "omap34xxcam.h"

#include "dprintk.h"

#if 1
#define	dprintk(x, y...)	printk("["#x"] "y);
#else
#define	dprintk(x, y...)	
#endif

static u8 curr_state = INVALID_MODE;

static struct isx006_sensor isx006 = {
  .timeperframe = {
    .numerator    = 1,
    .denominator  = 30,
  },
  .fps            = ISX006_FPS_30,
  .preview_size   = ISX006_SIZE_640_480,
  .capture_size   = ISX006_SIZE_2560_1920,
  .state          = SENSOR_NOT_DETECTED,
  .effect         = ISX006_EFFECT_OFF,
  .iso            = ISX006_ISO_AUTO,
  .photometry     = ISX006_PHOTOMETRY_CENTER,
  .ev             = ISX006_EV_DEFAULT,
  .wdr            = ISX006_WDR_OFF,
  .contrast       = ISX006_CONTRAST_DEFAULT,
  .saturation     = ISX006_SATURATION_DEFAULT,
  .sharpness      = ISX006_SHARPNESS_DEFAULT,
  .wb             = ISX006_WB_AUTO,
  .isc            = ISX006_ISC_STILL_OFF,
  .scene          = ISX006_SCENE_OFF,
  .aewb           = ISX006_AE_UNLOCK_AWB_UNLOCK,
  .antishake      = ISX006_ANTI_SHAKE_OFF,
  .flash_capture  = ISX006_FLASH_CAPTURE_OFF,
  .flash_af       = ISX006_FLASH_AF_OFF,
  .face_detection = ISX006_FACE_DETECTION_OFF,
  .jpeg_quality   = ISX006_JPEG_SUPERFINE, 
  .zoom           = ISX006_ZOOM_1P00X,
};

struct v4l2_queryctrl isx006_ctrl_list[] = {
  {
    .id            = V4L2_CID_AF,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Auto Focus",
    .minimum       = ISX006_AF_STOP,
    .maximum       = ISX006_AF_START,
    .step          = 1,
    .default_value = ISX006_AF_STOP,
  },
  {
    .id            = V4L2_CID_ZOOM,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Digital Zoom",
    .minimum       = ISX006_ZOOM_1P00X,
    .maximum       = ISX006_ZOOM_4P00X,
    .step          = 1,
    .default_value = ISX006_ZOOM_1P00X,
  },
  {
    .id            = V4L2_CID_JPEG_TRANSFER,
    .name          = "Request JPEG Transfer",
  },
  {
    .id            = V4L2_CID_JPEG_QUALITY,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "JPEG Quality",
    .minimum       = ISX006_JPEG_SUPERFINE,
    .maximum       = ISX006_JPEG_ECONOMY,
    .step          = 1,
    .default_value = ISX006_JPEG_SUPERFINE,
  },
  {
    .id            = V4L2_CID_ISO,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "ISO",
    .minimum       = ISX006_ISO_AUTO,
    .maximum       = ISX006_ISO_800,
    .step          = 1,
    .default_value = ISX006_ISO_AUTO,
  },
  {
    .id            = V4L2_CID_BRIGHTNESS,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Brightness",
    .minimum       = ISX006_EV_MINUS_2P0,
    .maximum       = ISX006_EV_PLUS_2P0,
    .step          = 1,
    .default_value = ISX006_EV_DEFAULT,
  },
  {
    .id            = V4L2_CID_WB,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "White Balance",
    .minimum       = ISX006_WB_AUTO,
    .maximum       = ISX006_WB_FLUORESCENT,
    .step          = 1,
    .default_value = ISX006_WB_AUTO,
  },
  {
    .id            = V4L2_CID_CONTRAST,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Contrast",
    .minimum       = ISX006_CONTRAST_MINUS_3,
    .maximum       = ISX006_CONTRAST_PLUS_3,
    .step          = 1,
    .default_value = ISX006_CONTRAST_DEFAULT,
  },  
  {
    .id            = V4L2_CID_SATURATION,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Saturation",
    .minimum       = ISX006_SATURATION_MINUS_3,
    .maximum       = ISX006_SATURATION_PLUS_3,
    .step          = 1,
    .default_value = ISX006_SATURATION_DEFAULT,
  },
  {
    .id            = V4L2_CID_EFFECT,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Effect",
    .minimum       = ISX006_EFFECT_OFF,
    .maximum       = ISX006_EFFECT_PURPLE,
    .step          = 1,
    .default_value = ISX006_EFFECT_OFF,
  },
  {
    .id            = V4L2_CID_SCENE,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Scene",
    .minimum       = ISX006_SCENE_OFF,
    .maximum       = ISX006_SCENE_FIREWORKS,
    .step          = 1,
    .default_value = ISX006_SCENE_OFF,
  },
  {
    .id            = V4L2_CID_PHOTOMETRY,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Photometry",
    .minimum       = ISX006_PHOTOMETRY_CENTER,
    .maximum       = ISX006_PHOTOMETRY_MATRIX,
    .step          = 1,
    .default_value = ISX006_PHOTOMETRY_MATRIX,
  },
  {
    .id            = V4L2_CID_WDR,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Wide Dynamic Range",
    .minimum       = ISX006_WDR_OFF,
    .maximum       = ISX006_WDR_AUTO,
    .step          = 1,
    .default_value = ISX006_WDR_OFF,
  },
  {
    .id            = V4L2_CID_SHARPNESS,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Sharpness",
    .minimum       = ISX006_SHARPNESS_MINUS_3,
    .maximum       = ISX006_SHARPNESS_PLUS_3,
    .step          = 1,
    .default_value = ISX006_SHARPNESS_DEFAULT,
  },
  {
    .id            = V4L2_CID_ISC,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Image Stabilization",
    .minimum       = ISX006_ISC_STILL_OFF,
    .maximum       = ISX006_ISC_MOVIE_ON,
    .step          = 1,
    .default_value = ISX006_ISC_STILL_OFF,
  },
  {
    .id            = V4L2_CID_AEWB,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Auto Exposure/Auto White Balance",
    .minimum       = ISX006_AE_LOCK_AWB_LOCK,
    .maximum       = ISX006_AE_UNLOCK_AWB_UNLOCK,
    .step          = 1,
    .default_value = ISX006_AE_UNLOCK_AWB_UNLOCK,
  },
  {
    .id            = V4L2_CID_ANTISHAKE,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Anti Shake Setting",
    .minimum       = ISX006_ANTI_SHAKE_OFF,
    .maximum       = ISX006_ANTI_SHAKE_ON,
    .step          = 1,
    .default_value = ISX006_ANTI_SHAKE_OFF,
  },  
  {
    .id            = V4L2_CID_FW_UPDATE,
    .name          = "Firmware Update",
  },
  {
    .id            = V4L2_CID_FLASH_CAPTURE,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Capture Flash Setting",
    .minimum       = ISX006_FLASH_CAPTURE_OFF,
    .maximum       = ISX006_FLASH_CAPTURE_AUTO,
    .step          = 1,
    .default_value = ISX006_FLASH_CAPTURE_OFF,
  },
  {
    .id            = V4L2_CID_FLASH_MOVIE,
    .type          = V4L2_CTRL_TYPE_INTEGER,
    .name          = "Movie Flash Setting",
    .minimum       = ISX006_FLASH_AF_OFF,
    .maximum       = ISX006_FLASH_AF_AUTO,
    .step          = 1,
    .default_value = ISX006_FLASH_AF_OFF,
  },
  {
    .id            = V4L2_CID_FACE_DETECTION,
    .type          = V4L2_CTRL_TYPE_BOOLEAN,
    .name          = "Face Detection Setting",
    .minimum       = ISX006_FACE_DETECTION_OFF,
    .maximum       = ISX006_FACE_DETECTION_ON,
    .step          = 1,
    .default_value = ISX006_FACE_DETECTION_OFF,
  },
  {
    .id            = V4L2_CID_JPEG_SIZE,
    .name          = "JPEG Image Size",
    .flags         = V4L2_CTRL_FLAG_READ_ONLY,
  },
  {
    .id            = V4L2_CID_THUMBNAIL_SIZE,
    .name          = "Thumbnail Image Size",
    .flags         = V4L2_CTRL_FLAG_READ_ONLY,
  },
};
#define NUM_ISX006_CONTROL ARRAY_SIZE(isx006_ctrl_list)

/* list of image formats supported by isx006 sensor */
const static struct v4l2_fmtdesc isx006_formats[] = {
  {
    .description = "YUV422 (UYVY)",
    .pixelformat = V4L2_PIX_FMT_UYVY,
  },
  {
    .description = "YUV422 (YUYV)",
    .pixelformat = V4L2_PIX_FMT_YUYV,
  },
  {
    .description = "JPEG(without header)+ JPEG",
    .pixelformat = V4L2_PIX_FMT_JPEG,
  },
  {
    .description = "JPEG(without header)+ YUV",
    .pixelformat = V4L2_PIX_FMT_MJPEG,
  },
};
#define NUM_ISX006_FORMATS ARRAY_SIZE(isx006_formats)

extern struct isx006_platform_data nowplus_isx006_platform_data;

static int isx006_read_reg(struct i2c_client *client, unsigned char length, const u8* readdata)
{
  unsigned char buf[length], i;
  struct i2c_msg msg = {client->addr, I2C_M_RD, length, buf};  
  int err;

  for (i = 0; i < 10; i++)
  {
    err =  i2c_transfer(client->adapter, &msg, 1) == 1 ? 0 : -EIO;
    if (err >= 0) 
    {
      memcpy(readdata, buf, length);  
      break;
    }
    mdelay(1);
  }

  return err;
}

static int isx006_write_reg(struct i2c_client *client, u16 addr, u16 value)
{ 	
	struct i2c_msg msg[1];
	unsigned char data[4];	
	int retry = 0, err;
	if (!client->adapter)
	{
		return -ENODEV;
		}	
again:
//	dprintk(CAM_DBG, ISX006_MOD_NAME "write value from [category:0x%x], [Byte:0x%x] is value:0x%x\n",category, byte, val);*/
	//print_currenttime();
	
	msg->addr = client->addr;
	msg->flags = 0;
	msg->len = 4;
	msg->buf = data;

	/* high byte goes out first */
	data[0] = (u8) (addr >> 8);
	data[1] = (u8) (addr & 0xff);
	data[2] = (u8) (value >> 8);
	data[3] = (u8) (value & 0xff);
	
	err = i2c_transfer(client->adapter, msg, 1);
//  dprintk(CAM_DBG, M4MO_MOD_NAME "I2C%d", err);	

	if (err >= 0)
		return 0;

//	dprintk(CAM_DBG, ISX006_MOD_NAME "wrote 0x%x to offset [category:0x%x], [Byte:0x%x] error %d",val, category, byte, err);
	if (retry <= ISX006_I2C_RETRY) {
		dprintk(CAM_ERR, ISX006_MOD_NAME "retry ... %d\n", retry);
		retry++;
		set_current_state(TASK_UNINTERRUPTIBLE);
		schedule_timeout(msecs_to_jiffies(20));
		goto again;
	}
	return err;
}

static int isx006_write_reg_list(const struct isx006_reg aReg[])
{
	int ret;
	extern struct isx006_sensor isx006;
	struct isx006_sensor *sensor = &isx006;	
	struct i2c_client *client = sensor->i2c_client;	
//	struct device *dev = &isx006.i2c_client->adapter->dev;	
	const struct isx006_reg *regP = aReg ;
	for(; regP->addr!=0xFEFE; regP++)
	{
		ret = isx006_write_reg(client, regP->addr, regP->value);
//		printk("addr:0x%x,value:0x%x\n",regP->addr,regP->value);
		if(ret)
		{
			dprintk(CAM_ERR, ISX006_MOD_NAME "Can not Set Sensor Mode\n");
			return ret;
		}	
	}
	return ret;
}

static int isx006_detect(struct i2c_client *client)
{
  int ret;
  dprintk(CAM_INF, "isx006_detect is called...\n");

  /* Start Camera Program */
  ret = isx006_write_reg_list(init_cam);

  if(ret)
  {
	  dprintk(CAM_ERR, ISX006_MOD_NAME "isx006 sensor not detected..\n");
  }

  return 0;
}

static int isx006_get_lenz_status(int wait_time, int try_cnt, AFZOOM_Status afzoom_Status)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_effect is called...time : [%d], Cnt : [%d]\n", wait_time, try_cnt);

  return 0;
}

static int isx006_set_effect(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_effect is called...[%d]\n",value);

  sensor->effect = value;
  switch(sensor->effect)
  {
    case ISX006_EFFECT_OFF:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EFFECT_BW:
      isx006_write_reg_list(dummy_data);
      break;    

    case ISX006_EFFECT_GREY:
      isx006_write_reg_list(dummy_data);
      break;      
      
    case ISX006_EFFECT_SEPIA:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EFFECT_SHARPEN:
      isx006_write_reg_list(dummy_data);
      break;      
      
    case ISX006_EFFECT_NEGATIVE:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_EFFECT_ANTIQUE:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_EFFECT_AQUA:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EFFECT_RED:
      isx006_write_reg_list(dummy_data);
      break; 

    case ISX006_EFFECT_PINK:
      isx006_write_reg_list(dummy_data);
      break; 

    case ISX006_EFFECT_YELLOW:
      isx006_write_reg_list(dummy_data);
      break;       

    case ISX006_EFFECT_GREEN:
      isx006_write_reg_list(dummy_data);
      break; 

    case ISX006_EFFECT_BLUE:
      isx006_write_reg_list(dummy_data);
      break; 

    case ISX006_EFFECT_PURPLE:
      isx006_write_reg_list(dummy_data);
      break;       
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[Effect]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  
  return err;
}

static int isx006_set_iso(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_iso is called...[%d]\n",value);

  sensor->iso = value;
  switch(sensor->iso)
  {
    case ISX006_ISO_AUTO:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ISO_50:
      isx006_write_reg_list(dummy_data);
      break;      
            
    case ISX006_ISO_100:
      isx006_write_reg_list(dummy_data);
      break;      

    case ISX006_ISO_200:
      isx006_write_reg_list(dummy_data);
      break;      
      
    case ISX006_ISO_400:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ISO_800:
      isx006_write_reg_list(dummy_data);
      break;      
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[ISO]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  
  return err;
}

static int isx006_set_photometry(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_photometry is called...[%d]\n",value);

  sensor->photometry = value;
  switch(sensor->photometry)
  {
    case ISX006_PHOTOMETRY_CENTER:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_PHOTOMETRY_SPOT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_PHOTOMETRY_MATRIX:
      isx006_write_reg_list(dummy_data);
      break;
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[Photometry]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  return err;
}

static int isx006_set_ev(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_ev is called...[%d]\n",value);

  sensor->ev = value;
  switch(sensor->ev)
  {
    case ISX006_EV_MINUS_2P0:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_EV_MINUS_1P5:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EV_MINUS_1P0:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EV_MINUS_0P5:
      isx006_write_reg_list(dummy_data);
      break;      
      
    case ISX006_EV_DEFAULT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_EV_PLUS_0P5:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_EV_PLUS_1P0:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EV_PLUS_1P5:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_EV_PLUS_2P0:
      isx006_write_reg_list(dummy_data);
      break;      
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[EV]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  return err;
}

static int isx006_set_wdr(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_wdr is called...[%d]\n",value);

  sensor->wdr = value;
  switch(sensor->wdr)
  {
    case ISX006_WDR_OFF:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_WDR_ON:
      isx006_write_reg_list(dummy_data);
      break;
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[WDR]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  return 0;
}

static int isx006_set_saturation(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_saturation is called...[%d]\n",value);

  sensor->saturation = value;
  switch(sensor->saturation)
  {
    case ISX006_SATURATION_MINUS_3:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SATURATION_MINUS_2:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SATURATION_MINUS_1:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SATURATION_DEFAULT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SATURATION_PLUS_1:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SATURATION_PLUS_2:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_SATURATION_PLUS_3:
      isx006_write_reg_list(dummy_data);
      break;      
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[Saturation]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  
  return err;
}

static int isx006_set_sharpness(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_sharpness is called...[%d]\n",value);

  sensor->sharpness = value;
  switch(sensor->sharpness)
  {
    case ISX006_SHARPNESS_MINUS_3:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SHARPNESS_MINUS_2:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SHARPNESS_MINUS_1:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SHARPNESS_DEFAULT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SHARPNESS_PLUS_1:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SHARPNESS_PLUS_2:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_SHARPNESS_PLUS_3:
      isx006_write_reg_list(dummy_data);
      break;      
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[Sharpness]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  return err;
}

static int isx006_set_contrast(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_contrast is called...[%d]\n",value);

  sensor->contrast = value;
  switch(sensor->contrast)
  {
    case ISX006_CONTRAST_MINUS_3:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_CONTRAST_MINUS_2:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_CONTRAST_MINUS_1:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_CONTRAST_DEFAULT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_CONTRAST_PLUS_1:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_CONTRAST_PLUS_2:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_CONTRAST_PLUS_3:
      isx006_write_reg_list(dummy_data);
      break;      
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[Contrast]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  return err;
}


static int isx006_set_wb(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_wb is called...[%d]\n",value);

  sensor->wb = value;
  switch(sensor->wb)
  {
    case ISX006_WB_AUTO:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_WB_DAYLIGHT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_WB_INCANDESCENT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_WB_FLUORESCENT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_WB_CLOUDY:
      isx006_write_reg_list(dummy_data);
      break;
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[WB]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  return err;
}

static int isx006_set_isc(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_isc is called...[%d]\n",value);

  sensor->isc = value;
  switch(sensor->isc)
  {
    case ISX006_ISC_STILL_OFF:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_ISC_STILL_ON:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_ISC_STILL_AUTO:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_ISC_MOVIE_ON:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[ISC]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  return 0;
}

static int isx006_set_scene(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_scene is called...[%d]\n",value);

  sensor->scene = value;  
  switch(sensor->scene)
  {
    case ISX006_SCENE_OFF:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_SCENE_PORTRAIT:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_SCENE_LANDSCAPE:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_SCENE_SUNSET:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_DAWN:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_NIGHTSHOT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_TEXT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_SPORTS:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_AGAINST_LIGHT:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_INDOORS:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_BEACH:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_SNOW:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_FALLCOLOR:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SCENE_FIREWORKS:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[ISC]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  return err;
}

static int isx006_set_aewb(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_aewb is called...[%d]\n",value);

  sensor->aewb = value;
  switch(sensor->aewb)
  {
    case ISX006_AE_LOCK_AWB_LOCK:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_AE_LOCK_AWB_UNLOCK:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_AE_UNLOCK_AWB_LOCK:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_AE_UNLOCK_AWB_UNLOCK:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[AEWB]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  return 0;
}

static int isx006_set_antishake(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_antishake is called...[%d]\n",value);

  sensor->antishake = value;
  switch(sensor->antishake)
  {
    case ISX006_ANTI_SHAKE_OFF:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_ANTI_SHAKE_ON:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[AEWB]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  return 0;
}

static int isx006_set_flash_af(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_flash_af is called...[%d]\n",value);

  isx006_write_reg_list(dummy_data);

  sensor->flash_af = value;
  switch(sensor->flash_af)
  {
    case ISX006_FLASH_AF_OFF:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_FLASH_AF_ON:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_FLASH_AF_AUTO:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[FLASH]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  
  return 0;
}

static int isx006_set_flash_capture(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_flash_capture is called...[%d]\n",value);

  isx006_write_reg_list(dummy_data);

  sensor->flash_capture = value;
  switch(sensor->flash_capture)
  {
    case ISX006_FLASH_CAPTURE_OFF:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_FLASH_CAPTURE_ON:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_FLASH_CAPTURE_AUTO:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[FLASH]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  return 0;
}

static int isx006_set_flash_movie(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_flash_movie is called...%d\n", value);

  isx006_write_reg_list(dummy_data);

  sensor->flash_movie = value;
  switch(sensor->flash_af)
  {
    case ISX006_FLASH_MOVIE_OFF:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_FLASH_MOVIE_ON:
      isx006_write_reg_list(dummy_data);
      break;

    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[FLASH]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  
  return 0;
}

static int isx006_set_flash_ctrl(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_flash_af is called...\n");

  if(value)
  {
    isx006_write_reg_list(dummy_data);
  }
  else
  {
    isx006_write_reg_list(dummy_data);
  }

  switch(sensor->flash_capture)
  {
    case ISX006_FLASH_CAPTURE_OFF:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_FLASH_CAPTURE_ON:
      if(value)
      {
        isx006_write_reg_list(dummy_data);
      }
      else
      {
        isx006_write_reg_list(dummy_data);
      }
      break;
      
    case ISX006_FLASH_CAPTURE_AUTO:
      if(value)
      {
        isx006_write_reg_list(dummy_data);
      }
      else
      {
        isx006_write_reg_list(dummy_data);
      }
      break;
      
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[FLASH]Invalid value is ordered!!!\n");
      return -EINVAL;
  }

  
  return 0;
}

static int isx006_set_face_detection(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_face_detection is called...\n");

  sensor->face_detection= value;
  switch(sensor->face_detection)
  {
    case ISX006_FACE_DETECTION_OFF:
      isx006_write_reg_list(dummy_data);
      break;
    case ISX006_FACE_DETECTION_ON:
      isx006_write_reg_list(dummy_data);
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "[FACE DETECTION]Invalid value is ordered!!!\n");
      return -EINVAL;
  }
  
  return 0;
}

static int isx006_set_jpeg_transfer(void)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  struct v4l2_pix_format* pix = &sensor->pix;
  u32 value;
  u8 readdata[3] = {0x0,};
  int err;

  dprintk(CAM_INF, "isx006_set_jpeg_transfer is called...\n");  
  dprintk(CAM_DBG, ISX006_MOD_NAME "KKL::isx006_set_jpeg_transfer \n");
  
  /* Data Output Setting */
  if(pix->pixelformat == V4L2_PIX_FMT_UYVY || pix->pixelformat == V4L2_PIX_FMT_YUYV)
  {

  }
  else
  {

  }
  value = (readdata[2]<<16) + (readdata[1]<<8) + readdata[0];
  dprintk(CAM_DBG, ISX006_MOD_NAME "Main Image Output Size reading... 0x%x \n", value);

  /* Data Output Request */
  value = (readdata[2]<<16) + (readdata[1]<<8) + readdata[0];
  dprintk(CAM_DBG, ISX006_MOD_NAME "Main Image Transmit Size reading... 0x%x \n", value);

  return err;
}

static int isx006_set_jpeg_quality(s32 value)
{
  struct isx006_sensor *sensor = &isx006;

  dprintk(CAM_INF, "isx006_set_jpeg_quality is called... value : %d\n", value);

  switch(value) 
  {
    case ISX006_JPEG_SUPERFINE:
      sensor->jpeg_quality = ISX006_JPEG_SUPERFINE;
      break;
    case ISX006_JPEG_FINE:
      sensor->jpeg_quality = ISX006_JPEG_FINE;
      break;
    case ISX006_JPEG_NORMAL:
      sensor->jpeg_quality = ISX006_JPEG_NORMAL;
      break;
    case ISX006_JPEG_ECONOMY:
      sensor->jpeg_quality = ISX006_JPEG_ECONOMY;
      break;
    default:
      dprintk(CAM_ERR, ISX006_MOD_NAME "JPEG quality value is not supported!\n");
      return -EINVAL;
  }

  return 0;
}

static int isx006_start_preview(int opt)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  int err = 0;
  
  if(opt)
  {  
    isx006_write_reg_list(dummy_data);
  }
  else
  {
    isx006_write_reg_list(dummy_data);
  }

  mdelay(100);

  return err;
}

static int isx006_set_preview(void)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  int err;

  dprintk(CAM_INF, "isx006_set_preview is called...\n");

  if(curr_state == PREVIEW_MODE)
    return 0;
  else
    curr_state = PREVIEW_MODE;  

  /* Preview Stop */
  isx006_write_reg_list(dummy_data);
  if(err) return err;

  /* Set Preview Size */
  switch(sensor->preview_size)
  {
    case ISX006_SIZE_176_144:
      if(sensor->fps == ISX006_FPS_15)
      {
        isx006_write_reg_list(dummy_data);
      }
      else //ISX006_FPS_30
      {
        isx006_write_reg_list(dummy_data);
      }
      break;
      
    case ISX006_SIZE_320_240:
      if(sensor->fps == ISX006_FPS_15)
      {
        isx006_write_reg_list(dummy_data);
      }
      else//ISX006_FPS_30
      {
        isx006_write_reg_list(dummy_data);
      }
      break;
      
    case ISX006_SIZE_640_480:
      if(sensor->fps == ISX006_FPS_15)
      {
        isx006_write_reg_list(dummy_data);
      }
      else //ISX006_FPS
      {
        printk("Inside the ISX006 VGA setting...............\n");
        isx006_write_reg_list(dummy_data);
      }
      break;
      
    case ISX006_SIZE_800_480:
      if(sensor->fps == ISX006_FPS_15)
      {
        isx006_write_reg_list(dummy_data);
      }
      else //ISX006_FPS_30
      {
        isx006_write_reg_list(dummy_data);
      }
      break;
      
    case ISX006_SIZE_720P:
      if(sensor->fps == ISX006_FPS_15)
      {
        isx006_write_reg_list(dummy_data);
      }
      else //ISX006_FPS_30
      {
        isx006_write_reg_list(dummy_data);
      }
      break;

    default:
      return -EINVAL;
  }

  /* Set FPS */
  isx006_write_reg_list(dummy_data);

  /* AE/AWB Enable */
  isx006_write_reg_list(dummy_data);

  /* Flash off */ 
  isx006_set_flash_ctrl(0);

  return 0;
}

static int isx006_start_capture(void)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  struct v4l2_pix_format* pix = &sensor->pix;
  int err;

  /* AE/AWB lock */
  dprintk(CAM_DBG, ISX006_MOD_NAME "AE/AWB lock.\n");
  isx006_write_reg_list(dummy_data);

  /* Buffering Capture Start! */
  dprintk(CAM_DBG, ISX006_MOD_NAME "Buffering Capture Start.\n");
 isx006_write_reg_list(dummy_data);
  if(err) return err;  

  isx006_set_flash_ctrl(0);

  /* Set JPEG quality */
  switch(sensor->jpeg_quality)
  {
    case ISX006_JPEG_SUPERFINE:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_JPEG_FINE:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_JPEG_NORMAL:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_JPEG_ECONOMY:
      isx006_write_reg_list(dummy_data);
      break;

    default:
      return -EINVAL;
  }

  /* Start JPEG compression */
  switch(sensor->capture_size)
  {
    case ISX006_SIZE_640_480: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_800_480: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_1280_768: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_1600_1200: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_2048_1232: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_2048_1536: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_2560_1536: 
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_2560_1920: 
      isx006_write_reg_list(dummy_data);
      break;

    default:
      return -EINVAL;
  }
  
  return err;
}


static int isx006_set_capture(void)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  dprintk(CAM_INF, "isx006_set_capture is called... \n");

  if(curr_state == CAPTURE_MODE)
    return 0;
  else
    curr_state = CAPTURE_MODE;
  
  isx006_get_lenz_status(10, 100, (AFZOOM_Status)(AF_LENS_UNFOCUSED_STOP | AF_LENZ_INVALID_STOP | AF_LENZ_FOCUSED_STOP));

  /* Set Capture Size */
  switch(sensor->capture_size)
  {
    case ISX006_SIZE_640_480:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_800_480:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_1280_768:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_1600_1200:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_2048_1232:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_SIZE_2048_1536:
      isx006_write_reg_list(dummy_data);
      break;  
      
    case ISX006_SIZE_2560_1536:
      isx006_write_reg_list(dummy_data);
      break; 
      
    case ISX006_SIZE_2560_1920:
      isx006_write_reg_list(dummy_data);
      break; 

    default:
      return -EINVAL;
  }

  isx006_set_flash_ctrl(1);

  isx006_start_capture();

  return 0;
}

static int isx006_get_auto_focus(struct v4l2_control *vc)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  u8 readdata;

  dprintk(CAM_INF, "isx006_get_auto_focus is called...\n"); 
  

  if(readdata & 5)
  {
    vc->value = ISX006_AF_STATUS_PROGRESS;
  }
  else
  {
    isx006_write_reg_list(dummy_data);
    dprintk(CAM_DBG, ISX006_MOD_NAME "AF release. AE/AWB unlock.\n");
    vc->value = (readdata & 2) ? ISX006_AF_STATUS_SUCCESS : ISX006_AF_STATUS_FAIL;
  }

  dprintk(CAM_DBG, ISX006_MOD_NAME "AF result = %d (0.progress, 1.success, 2.fail)\n", vc->value);

  vc->value = ISX006_AF_STATUS_SUCCESS;

  return 0;
}

static int isx006_set_auto_focus(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  static int af_mode = ISX006_AF_STOP;

  dprintk(CAM_INF, ISX006_MOD_NAME "AF set value = %d\n", value);

  switch(value) 
  {
    case ISX006_AF_INIT_NORMAL :
      isx006_write_reg_list(dummy_data);
      af_mode = ISX006_AF_INIT_NORMAL;
      break;
      
    case ISX006_AF_INIT_MACRO  :
      isx006_write_reg_list(dummy_data);
      af_mode = ISX006_AF_INIT_MACRO;
      break;
      
    case ISX006_AF_START :
      isx006_write_reg_list(dummy_data);
      if(sensor->face_detection == ISX006_FACE_DETECTION_ON)
      {
        isx006_write_reg_list(dummy_data);
      }

      isx006_write_reg_list(dummy_data);
      dprintk(CAM_DBG, ISX006_MOD_NAME "AF start.. mode = %d (1.normal, 2.macro)\n", af_mode);
      dprintk(CAM_DBG, ISX006_MOD_NAME "AE/AWB lock.\n");
      break;
      
    case ISX006_AF_STOP :
      isx006_write_reg_list(dummy_data);

      if(af_mode == ISX006_AF_INIT_MACRO) // Macro off
      {
        isx006_write_reg_list(dummy_data);
      }
      else
      {
        isx006_write_reg_list(dummy_data);
      }

      isx006_write_reg_list(dummy_data);
	  
      if(sensor->face_detection == ISX006_FACE_DETECTION_ON)
      {
        isx006_write_reg_list(dummy_data);
      }

      af_mode = ISX006_AF_STOP;

      dprintk(CAM_DBG, ISX006_MOD_NAME "AF release. AE/AWB unlock.\n");
      dprintk(CAM_DBG, ISX006_MOD_NAME "AF stop.\n");
      break;
  }

  return 0;
}

static int isx006_get_zoom(struct v4l2_control *vc)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  u8 readdata[2] = {0x0,};

  dprintk(CAM_INF, "isx006_get_zoom is called...\n"); 

  vc->value = (u8)(2560/(readdata[0] +1));
  dprintk(CAM_DBG, ISX006_MOD_NAME "Zoom value... %d \n", vc->value);

  return 0;
}


static int isx006_set_zoom(s32 value)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;

  int err;

  dprintk(CAM_INF, "isx006_set_zoom is called...\n"); 
  
  if(value < ISX006_ZOOM_1P00X)
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "[Zoom] Input value is too small!\n");
    return -EINVAL;
  }
  if(value > ISX006_ZOOM_4P00X)
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "[Zoom] Input value is too large!\n");
    return -EINVAL;
  }

  sensor->zoom = value;
  switch(value)
  {
    case ISX006_ZOOM_1P00X:
      isx006_write_reg_list(dummy_data);
      break;
      
    case ISX006_ZOOM_1P25X:
      isx006_write_reg_list(dummy_data);
      break;    
      
    case ISX006_ZOOM_1P50X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_1P75X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_2P00X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_2P25X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_2P50X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_2P75X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_3P00X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_3P25X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_3P50X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_3P75X:
      isx006_write_reg_list(dummy_data);
      break;

    case ISX006_ZOOM_4P00X:
      isx006_write_reg_list(dummy_data);
      break;

    default:
      break;
  }

  return err;
}


static int isx006_get_jpeg_size(struct v4l2_control *vc)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  u8 readdata[8];

  dprintk(CAM_INF, "isx006_get_jpeg_size is called...\n"); 


  vc->value = (readdata[3]<<16) + (readdata[2]<<8) + readdata[1];
  dprintk(CAM_DBG, ISX006_MOD_NAME "isx006_get_jpeg_size::Main JPEG Size reading... 0x%x      Q value...0x%x\n", vc->value, readdata[0]);

  return 0;
}

static int isx006_get_thumbnail_size(struct v4l2_control *vc)
{
  struct isx006_sensor *sensor = &isx006;
  struct i2c_client *client = sensor->i2c_client;
  u8 readdata[8];

  dprintk(CAM_INF, "isx006_get_thumbnail_size is called...\n");  


  vc->value = (readdata[3]<<16) + (readdata[2]<<8) + readdata[1];
  dprintk(CAM_DBG, ISX006_MOD_NAME "Thumb JPEG Size reading... 0x%x      Q value...0x%x\n", vc->value, readdata[4]);
  
  return 0;
}

static int ioctl_streamoff(struct v4l2_int_device *s)
{
  struct isx006_sensor *sensor = s->priv;
  struct i2c_client *client = sensor->i2c_client;
  int err = 0;

  dprintk(CAM_INF, "ioctl_streamoff is called...\n");

  if(sensor->capture_mode != V4L2_MODE_HIGHQUALITY)
  {
    err = isx006_start_preview(0);
  }

  return err;
}

static int ioctl_streamon(struct v4l2_int_device *s)
{
  struct isx006_sensor *sensor = s->priv;
  
  dprintk(CAM_INF, "ioctl_streamon is called...%x\n",sensor->capture_mode);
  
  int err = 0;

  if(sensor->capture_mode != V4L2_MODE_HIGHQUALITY)
  {
    err = isx006_start_preview(1);
  }
  else
  {
    err = isx006_set_jpeg_transfer();
  }

  return err;
}

/**
 * ioctl_queryctrl - V4L2 sensor interface handler for VIDIOC_QUERYCTRL ioctl
 * @s: pointer to standard V4L2 device structure
 * @qc: standard V4L2 VIDIOC_QUERYCTRL ioctl structure
 *
 * If the requested control is supported, returns the control information
 * from the isx006_ctrl_list[] array.
 * Otherwise, returns -EINVAL if the control is not supported.
 */
static int ioctl_queryctrl(struct v4l2_int_device *s,
  struct v4l2_queryctrl *qc)
{
  int i;

  dprintk(CAM_INF, "ioctl_queryctrl is called...\n");

  for (i = 0; i < NUM_ISX006_CONTROL; i++) 
  {
    if (qc->id == isx006_ctrl_list[i].id)
    {
      break;
    }
  }
  if (i == NUM_ISX006_CONTROL)
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "Control ID is not supported!!\n");
    qc->flags = V4L2_CTRL_FLAG_DISABLED;

    return -EINVAL;
  }

  *qc = isx006_ctrl_list[i];

  return 0;
}

/**
 * ioctl_g_ctrl - V4L2 sensor interface handler for VIDIOC_G_CTRL ioctl
 * @s: pointer to standard V4L2 device structure
 * @vc: standard V4L2 VIDIOC_G_CTRL ioctl structure
 *
 * If the requested control is supported, returns the control's current
 * value from the ce13 sensor struct.
 * Otherwise, returns -EINVAL if the control is not supported.
 */
static int ioctl_g_ctrl(struct v4l2_int_device *s,
  struct v4l2_control *vc)
{
  struct isx006_sensor *sensor = s->priv;

  int retval = 0;

  dprintk(CAM_INF, "ioctl_g_ctrl is called...(%d)\n", vc->id);

  switch (vc->id) 
  {
    case V4L2_CID_AF:
      retval = isx006_get_auto_focus(vc);
      break;
    case V4L2_CID_ZOOM:
      retval = isx006_get_zoom(vc);
      break;
    case V4L2_CID_JPEG_SIZE:
      retval = isx006_get_jpeg_size(vc);
      break;
    case V4L2_CID_THUMBNAIL_SIZE:
      retval = isx006_get_thumbnail_size(vc);
      break;
    case V4L2_CID_JPEG_QUALITY:
      vc->value = sensor->jpeg_quality;
      break;
    case V4L2_CID_ISO:
      vc->value = sensor->iso;
      break;
    case V4L2_CID_BRIGHTNESS:
      vc->value = sensor->ev;
      break;
    case V4L2_CID_CONTRAST:
      vc->value = sensor->contrast;
      break; 
    case V4L2_CID_WB:
      vc->value = sensor->wb;
      break;      
    case V4L2_CID_SATURATION:
      vc->value = sensor->saturation;
      break;
    case V4L2_CID_EFFECT:
      vc->value = sensor->effect;
      break;
    case V4L2_CID_SCENE:
      vc->value = sensor->scene;
      break;
    case V4L2_CID_PHOTOMETRY:
      vc->value = sensor->photometry;
      break;
    case V4L2_CID_WDR:
      vc->value = sensor->wdr;
      break;
    case V4L2_CID_SHARPNESS:
      vc->value = sensor->sharpness;
      break;
    case V4L2_CID_ISC:
      vc->value = sensor->isc;
      break;
    case V4L2_CID_AEWB:
      vc->value = sensor->aewb;
      break;
    case V4L2_CID_ANTISHAKE:
      vc->value = sensor->antishake;  
      break;
    case V4L2_CID_FLASH_CAPTURE:
      vc->value = sensor->flash_capture;
      break;
    case V4L2_CID_FLASH_MOVIE:
      vc->value = sensor->flash_af;
      break;
    case V4L2_CID_FACE_DETECTION:
      vc->value = sensor->face_detection;
      break;
    default:
      retval = -EINVAL;
      break;
  }

  return retval;
}

/**
 * ioctl_s_ctrl - V4L2 sensor interface handler for VIDIOC_S_CTRL ioctl
 * @s: pointer to standard V4L2 device structure
 * @vc: standard V4L2 VIDIOC_S_CTRL ioctl structure
 *
 * If the requested control is supported, sets the control's current
 * value in HW (and updates the isx006 sensor struct).
 * Otherwise, * returns -EINVAL if the control is not supported.
 */
static int ioctl_s_ctrl(struct v4l2_int_device *s, struct v4l2_control *vc)
{
  int retval = -EINVAL;

  dprintk(CAM_INF, "ioctl_s_ctrl is called...(%d)\n", vc->id);

  switch (vc->id) 
  {
    case V4L2_CID_AF:
      retval = isx006_set_auto_focus(vc->value);
      break;
    case V4L2_CID_ZOOM:
      retval = isx006_set_zoom(vc->value);
      break;
    case V4L2_CID_JPEG_TRANSFER:
      retval = isx006_set_jpeg_transfer();
      break;
    case V4L2_CID_JPEG_QUALITY:
      retval = isx006_set_jpeg_quality(vc->value);
      break;
    case V4L2_CID_ISO:
      retval = isx006_set_iso(vc->value);
      break;
    case V4L2_CID_BRIGHTNESS:
      retval = isx006_set_ev(vc->value);
      break;
    case V4L2_CID_CONTRAST:
      retval = isx006_set_contrast(vc->value);
      break;      
    case V4L2_CID_WB:
      retval = isx006_set_wb(vc->value);
      break;
    case V4L2_CID_SATURATION:
      retval = isx006_set_saturation(vc->value);
      break;
    case V4L2_CID_EFFECT:
      retval = isx006_set_effect(vc->value);
      break;
    case V4L2_CID_SCENE:
      retval = isx006_set_scene(vc->value);
      break;
    case V4L2_CID_PHOTOMETRY:
      retval = isx006_set_photometry(vc->value);
      break;
    case V4L2_CID_WDR:
      retval = isx006_set_wdr(vc->value);
      break;
    case V4L2_CID_SHARPNESS:
      retval = isx006_set_sharpness(vc->value);
      break;
    case V4L2_CID_ISC:
      retval = isx006_set_isc(vc->value);
      break;
    case V4L2_CID_AEWB:
      retval = isx006_set_aewb(vc->value);
      break;
    case V4L2_CID_ANTISHAKE:
      retval = isx006_set_antishake(vc->value);
      break;      
    case V4L2_CID_FLASH_CAPTURE:
      retval = isx006_set_flash_capture(vc->value);
      break;
    case V4L2_CID_FLASH_MOVIE:
      retval = isx006_set_flash_af(vc->value);
      break;
    case V4L2_CID_FACE_DETECTION:
      retval = isx006_set_face_detection(vc->value);
      break;
    default:
      break;
  }

  return retval;
}


/**
 * ioctl_enum_fmt_cap - Implement the CAPTURE buffer VIDIOC_ENUM_FMT ioctl
 * @s: pointer to standard V4L2 device structure
 * @fmt: standard V4L2 VIDIOC_ENUM_FMT ioctl structure
 *
 * Implement the VIDIOC_ENUM_FMT ioctl for the CAPTURE buffer type.
 */
static int ioctl_enum_fmt_cap(struct v4l2_int_device *s, struct v4l2_fmtdesc *fmt)
{
  int index = fmt->index;
  enum v4l2_buf_type type = fmt->type;

  dprintk(CAM_INF, "ioctl_enum_fmt_cap is called...index : %d, type : %d\n", index, type);

  memset(fmt, 0, sizeof(*fmt));
  fmt->index = index;
  fmt->type = type;

  switch (fmt->type) 
  {
    case V4L2_BUF_TYPE_VIDEO_CAPTURE:
      if (index >= NUM_ISX006_FORMATS)
      {
        return -EINVAL;
      }
      break;
      
    default:
      return -EINVAL;
  }

  fmt->flags = isx006_formats[index].flags;
  strlcpy(fmt->description, isx006_formats[index].description, sizeof(fmt->description));
  fmt->pixelformat = isx006_formats[index].pixelformat;

  dprintk(CAM_DBG, "ioctl_enum_fmt_cap flag : %d\n", fmt->flags);
  dprintk(CAM_DBG, "ioctl_enum_fmt_cap description : %s\n", fmt->description);

  return 0;
}

/**
 * ioctl_try_fmt_cap - Implement the CAPTURE buffer VIDIOC_TRY_FMT ioctl
 * @s: pointer to standard V4L2 device structure
 * @f: pointer to standard V4L2 VIDIOC_TRY_FMT ioctl structure
 *
 * Implement the VIDIOC_TRY_FMT ioctl for the CAPTURE buffer type.  This
 * ioctl is used to negotiate the image capture size and pixel format
 * without actually making it take effect.
 */
static int ioctl_try_fmt_cap(struct v4l2_int_device *s, struct v4l2_format *f)
{
  int ifmt; 
  struct v4l2_pix_format *pix = &f->fmt.pix;
  struct isx006_sensor *sensor = s->priv;
  struct v4l2_pix_format *pix2 = &sensor->pix;

  dprintk(CAM_INF, "ioctl_try_fmt_cap is called...\n");

  for (ifmt = 0; ifmt < NUM_ISX006_FORMATS; ifmt++) 
  {
    if (pix->pixelformat == isx006_formats[ifmt].pixelformat)
    {
      break;
    }
  }
  if (ifmt == NUM_ISX006_FORMATS)
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "Pixel Format is not supported!\n");
    return -EINVAL;
  }

  dprintk(CAM_DBG, "ioctl_try_fmt_cap. cap mode : %d\n", sensor->capture_mode);
  dprintk(CAM_DBG, "ioctl_try_fmt_cap. pix width : %d\n", pix->width);
  dprintk(CAM_DBG, "ioctl_try_fmt_cap. pix height : %d\n", pix->height);  

  if(sensor->capture_mode == V4L2_MODE_HIGHQUALITY)
  {
    if((pix->width == 176)&&(pix->height == 144))
    {
      sensor->capture_size = ISX006_SIZE_176_144;
    }  
    else if((pix->width == 320)&&(pix->height == 240))
    {
      sensor->capture_size = ISX006_SIZE_320_240;
    }
    else if((pix->width == 640)&&(pix->height == 480))
    {
      sensor->capture_size = ISX006_SIZE_640_480;
    }
    else if((pix->width == 800)&&(pix->height == 480))
    {
      sensor->capture_size = ISX006_SIZE_800_480;
    }
    else if((pix->width == 1280)&&(pix->height == 768))
    {
      sensor->capture_size = ISX006_SIZE_1280_768;
    }
    else if((pix->width == 1600)&&(pix->height == 1200))
    {
      sensor->capture_size = ISX006_SIZE_1600_1200;
    }
    else if((pix->width == 2048)&&(pix->height == 1232))
    {
      sensor->capture_size = ISX006_SIZE_2048_1232;
    }
    else if((pix->width == 2048)&&(pix->height == 1536))
    {
      sensor->capture_size = ISX006_SIZE_2048_1536;
    }
    else if((pix->width == 2560)&&(pix->height == 1536))
    {
      sensor->capture_size = ISX006_SIZE_2560_1536;
    }  
    else if((pix->width == 2560)&&(pix->height == 1920))
    {
      sensor->capture_size= ISX006_SIZE_2560_1920;
    }     
    else
    {
      dprintk(CAM_ERR, ISX006_MOD_NAME "Capture Image Size is not supported!\n");
      return -EINVAL;
    }

    dprintk(CAM_ERR, "ISX006--capture size=%d\n", sensor->capture_size);  
    
    pix->field = V4L2_FIELD_NONE;
    if(pix->pixelformat == V4L2_PIX_FMT_UYVY || pix->pixelformat == V4L2_PIX_FMT_YUYV)
    {
      pix->bytesperline = pix->width * 2;
      pix->sizeimage = pix->bytesperline * pix->height;
      dprintk(CAM_ERR, ISX006_MOD_NAME "V4L2_PIX_FMT_YUYV\n");
    }
    else
    {
      /* paladin[08.10.14]: For JPEG Capture, use fixed buffer size @LDK@ */
      pix->bytesperline = JPEG_CAPTURE_WIDTH * 2; /***** !!!fixme mingyu diffent sensor!!!**********/
      pix->sizeimage = pix->bytesperline * JPEG_CAPTURE_HEIGHT;
      dprintk(CAM_ERR, ISX006_MOD_NAME "V4L2_PIX_FMT_JPEG\n");
    }
  }  
  else
  {
    if(pix->pixelformat != V4L2_PIX_FMT_UYVY && pix->pixelformat != V4L2_PIX_FMT_YUYV)
    {
      dprintk(CAM_ERR, ISX006_MOD_NAME "Pixel Format is not supported in Preview mode!\n");
      return -EINVAL;
    }

    if((pix->width == 176)&&(pix->height == 144))
    {
      sensor->preview_size= ISX006_SIZE_176_144;
    }
    else if((pix->width == 320)&&(pix->height == 240))
    {
      sensor->preview_size= ISX006_SIZE_320_240;
    }
    else if((pix->width == 640)&&(pix->height == 480))
    {
      sensor->preview_size= ISX006_SIZE_640_480;
    }
    else if((pix->width == 800)&&(pix->height == 480))
    {
      sensor->preview_size= ISX006_SIZE_800_480;
    }
    else if((pix->width == 1280)&&(pix->height == 720))
    {
      sensor->preview_size= ISX006_SIZE_720P;
    }
    else
    {
      dprintk(CAM_ERR, ISX006_MOD_NAME "Preview Image Size is not supported!\n");
      return -EINVAL;
    }

    dprintk(CAM_ERR, "ISX006--preview size=%d\n", sensor->preview_size);
    dprintk(CAM_ERR, "ISX006--preview FPS=%d\n", sensor->fps);  
    
    pix->field = V4L2_FIELD_NONE;
    pix->bytesperline = pix->width * 2;
    pix->sizeimage = pix->bytesperline * pix->height;  
  }      

  switch (pix->pixelformat) 
  {
    case V4L2_PIX_FMT_YUYV:
    case V4L2_PIX_FMT_UYVY:
    case V4L2_PIX_FMT_JPEG:
    case V4L2_PIX_FMT_MJPEG:
      pix->colorspace = V4L2_COLORSPACE_JPEG;
      break;
    case V4L2_PIX_FMT_RGB565:
    case V4L2_PIX_FMT_RGB565X:
    case V4L2_PIX_FMT_RGB555:
    case V4L2_PIX_FMT_SGRBG10:
    case V4L2_PIX_FMT_RGB555X:
    default:
      pix->colorspace = V4L2_COLORSPACE_SRGB;
      break;
  }

  *pix2 = *pix;

  return 0;
}

/**
 * ioctl_s_fmt_cap - V4L2 sensor interface handler for VIDIOC_S_FMT ioctl
 * @s: pointer to standard V4L2 device structure
 * @f: pointer to standard V4L2 VIDIOC_S_FMT ioctl structure
 *
 * If the requested format is supported, configures the HW to use that
 * format, returns error code if format not supported or HW can't be
 * correctly configured.
 */
static int ioctl_s_fmt_cap(struct v4l2_int_device *s, struct v4l2_format *f)
{
  struct isx006_sensor *sensor = s->priv;
  struct i2c_client *client = sensor->i2c_client;
  struct v4l2_pix_format *pix = &f->fmt.pix;
  int err;

  dprintk(CAM_INF, "ioctl_s_fmt_cap (capture mode=%x) (pixel format=0x%x) \n",sensor->capture_mode,pix->pixelformat);
  
  err = ioctl_try_fmt_cap(s, f);
  if(err) return err;

  if(sensor->capture_mode != V4L2_MODE_HIGHQUALITY)
  {
    dprintk(CAM_DBG, "set preview....................\n");
    err = isx006_set_preview();
  }
  else
  {
    dprintk(CAM_DBG, "set capture....................\n");
    err = isx006_set_capture();
  }    

  return err;
}

/**
 * ioctl_g_fmt_cap - V4L2 sensor interface handler for ioctl_g_fmt_cap
 * @s: pointer to standard V4L2 device structure
 * @f: pointer to standard V4L2 v4l2_format structure
 *
 * Returns the sensor's current pixel format in the v4l2_format
 * parameter.
 */
static int ioctl_g_fmt_cap(struct v4l2_int_device *s, struct v4l2_format *f)
{
  struct isx006_sensor *sensor = s->priv;
  f->fmt.pix = sensor->pix;

  dprintk(CAM_INF, "ioctl_g_fmt_cap is called...\n");

  return 0;
}

/**
 * ioctl_g_parm - V4L2 sensor interface handler for VIDIOC_G_PARM ioctl
 * @s: pointer to standard V4L2 device structure
 * @a: pointer to standard V4L2 VIDIOC_G_PARM ioctl structure
 *
 * Returns the sensor's video CAPTURE parameters.
 */
static int ioctl_g_parm(struct v4l2_int_device *s, struct v4l2_streamparm *a)
{
  struct isx006_sensor *sensor = s->priv;
  struct v4l2_captureparm *cparm = &a->parm.capture;

  dprintk(CAM_INF, "ioctl_g_parm is called...\n");

  if (a->type != V4L2_BUF_TYPE_VIDEO_CAPTURE)
  {
    return -EINVAL;
  }

  memset(a, 0, sizeof(*a));
  a->type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

  cparm->capability = V4L2_CAP_TIMEPERFRAME;
  cparm->timeperframe = sensor->timeperframe;

  return 0;
}

/**
 * ioctl_s_parm - V4L2 sensor interface handler for VIDIOC_S_PARM ioctl
 * @s: pointer to standard V4L2 device structure
 * @a: pointer to standard V4L2 VIDIOC_S_PARM ioctl structure
 *
 * Configures the sensor to use the input parameters, if possible.  If
 * not possible, reverts to the old parameters and returns the
 * appropriate error code.
 */
static int ioctl_s_parm(struct v4l2_int_device *s, struct v4l2_streamparm *a)
{
  struct isx006_sensor *sensor = s->priv;
  struct v4l2_fract *timeperframe = &a->parm.capture.timeperframe;

  __u32 calc_fps = 30;

  dprintk(CAM_INF, "ioctl_s_parm is called... numerator : %d, denominator: %d\n", timeperframe->numerator, timeperframe->denominator);

  if (a->parm.capture.capturemode <= 1) //copying only valid values
  {
    sensor->capture_mode = a->parm.capture.capturemode;
  }

  if((timeperframe->numerator == 0)&&(timeperframe->denominator == 0))
  {
    sensor->fps = ISX006_FPS_30;
  }
  else
  {
    calc_fps = timeperframe->denominator / timeperframe->numerator;

    switch(calc_fps)
    {
      case 120:
        sensor->fps = ISX006_FPS_120;
        break;

      case 60:
        sensor->fps = ISX006_FPS_60;
        break;  

      case 30:
        sensor->fps = ISX006_FPS_30;
        break;        

      case 15:
        sensor->fps = ISX006_FPS_15;
        break;  

      default:
        dprintk(CAM_ERR, ISX006_MOD_NAME "FPS is not supported!\n");
        return -EINVAL;        
    }
  }

  sensor->timeperframe = *timeperframe;

  return 0;
}

/**
 * ioctl_g_ifparm - V4L2 sensor interface handler for vidioc_int_g_ifparm_num
 * @s: pointer to standard V4L2 device structure
 * @p: pointer to standard V4L2 vidioc_int_g_ifparm_num ioctl structure
 *
 * Gets slave interface parameters.
 * Calculates the required xclk value to support the requested
 * clock parameters in p.  This value is returned in the p
 * parameter.
 */
static int ioctl_g_ifparm(struct v4l2_int_device *s, struct v4l2_ifparm *p)
{
  struct isx006_sensor *sensor = s->priv;
  int rval;

  dprintk(CAM_INF, "ioctl_g_ifparm is called...\n");

  rval = sensor->pdata->ifparm(p);
  if (rval)
  {
    return rval;
  }

  p->u.bt656.clock_curr = ISX006_XCLK;

  return 0;
}

/**
 * ioctl_g_priv - V4L2 sensor interface handler for vidioc_int_g_priv_num
 * @s: pointer to standard V4L2 device structure
 * @p: void pointer to hold sensor's private data address
 *
 * Returns device's (sensor's) private data area address in p parameter
 */
static int ioctl_g_priv(struct v4l2_int_device *s, void *p)
{
  struct isx006_sensor *sensor = s->priv;

  dprintk(CAM_INF, "ioctl_g_priv is called...\n");
  
  return sensor->pdata->priv_data_set(p);
}


/* added following functins for v4l2 compatibility with omap34xxcam */

/**
 * ioctl_enum_framesizes - V4L2 sensor if handler for vidioc_int_enum_framesizes
 * @s: pointer to standard V4L2 device structure
 * @frms: pointer to standard V4L2 framesizes enumeration structure
 *
 * Returns possible framesizes depending on choosen pixel format
 **/
static int ioctl_enum_framesizes(struct v4l2_int_device *s, struct v4l2_frmsizeenum *frms)
{
  struct isx006_sensor* sensor = s->priv;

  int ifmt; 

  dprintk(CAM_INF, "ioctl_enum_framesizes fmt\n");   

  for (ifmt = 0; ifmt < NUM_ISX006_FORMATS; ifmt++) 
  {
    if (frms->pixel_format == isx006_formats[ifmt].pixelformat)
    {
      break;
    }
  }
  
  /* Is requested pixelformat not found on sensor? */
  if (ifmt == NUM_ISX006_FORMATS)
  {
    return -EINVAL;
  }

  if (sensor->capture_mode == V4L2_MODE_HIGHQUALITY)
  {
    printk("RS: Size enumeration for image capture\n");
  
    /* Check that the index we are being asked for is not out of bounds. */
    if (frms->index >= ARRAY_SIZE(isx006_image_sizes))
    {
      return -EINVAL;
    }
    
    frms->type = V4L2_FRMSIZE_TYPE_DISCRETE;
    frms->discrete.width = isx006_image_sizes[frms->index].width;
    frms->discrete.height = isx006_image_sizes[frms->index].height;

    return 0;
  }
    
  printk("RS: Size enumeration for preview\n");
  
  /* Check that the index we are being asked for is not out of bounds. */
  if (frms->index >= ARRAY_SIZE(isx006_preview_sizes))
  {
    return -EINVAL;
  }

  frms->type = V4L2_FRMSIZE_TYPE_DISCRETE;
  frms->discrete.width = isx006_preview_sizes[frms->index].width;
  frms->discrete.height = isx006_preview_sizes[frms->index].height;      

  dprintk(CAM_DBG, "framesizes width : %d\n", frms->discrete.width); 
  dprintk(CAM_DBG, "framesizes height : %d\n", frms->discrete.height); 

  return 0;
}

const struct v4l2_fract isx006_frameintervals[] = {
  { .numerator = 1, .denominator = 30 }, //30 fps
  { .numerator = 2, .denominator = 30 }, //15fps
};

static int ioctl_enum_frameintervals(struct v4l2_int_device *s, struct v4l2_frmivalenum *frmi)
{
  int ifmt;

  dprintk(CAM_INF, "ioctl_enum_frameintervals \n"); 

  /* Check that the requested format is one we support */
  for (ifmt = 0; ifmt < NUM_ISX006_FORMATS; ifmt++) 
  {
    if (frmi->pixel_format == isx006_formats[ifmt].pixelformat)
    {  
      break;
    }
  }

  if (ifmt == NUM_ISX006_FORMATS)
  {
    return -EINVAL;
  }

  /* Check that the index we are being asked for is not out of bounds. */
  if (frmi->index >= ARRAY_SIZE(isx006_frameintervals))
  {
    return -EINVAL;
  }

  /* Make sure that the 8MP size reports a max of 10fps */
  if (frmi->width == 3280 && frmi->height == 2464)
  {
    if (frmi->index != 0)
    {
      return -EINVAL;
    }
  }

  frmi->type = V4L2_FRMIVAL_TYPE_DISCRETE;
  frmi->discrete.numerator = isx006_frameintervals[frmi->index].numerator;
  frmi->discrete.denominator = isx006_frameintervals[frmi->index].denominator;

  dprintk(CAM_DBG, "ioctl_enum_frameintervals numerator : %d\n", frmi->discrete.numerator); 
  dprintk(CAM_DBG, "ioctl_enum_frameintervals denominator : %d\n", frmi->discrete.denominator); 

  return 0;
}


/**
 * ioctl_s_power - V4L2 sensor interface handler for vidioc_int_s_power_num
 * @s: pointer to standard V4L2 device structure
 * @on: power state to which device is to be set
 *
 * Sets devices power state to requrested state, if possible.
 */
static int ioctl_s_power(struct v4l2_int_device *s, enum v4l2_power on)
{
  struct isx006_sensor *sensor = s->priv;
  struct i2c_client *client = sensor->i2c_client;
  int err = 0;

  dprintk(CAM_INF, "ioctl_s_power is called......ON=%x,capture_mode= %x\n", on, sensor->capture_mode);

  sensor->pdata->power_set(on);

  switch(on)
  {
    case V4L2_POWER_ON:
    {
      dprintk(CAM_DBG, "pwr on-----!\n");
      
      err = isx006_detect(client);

      if (err) 
      {
        dprintk(CAM_ERR, ISX006_MOD_NAME "Unable to detect " ISX006_DRIVER_NAME " sensor\n");
        sensor->state = SENSOR_NOT_DETECTED;
        return err;
      }

      sensor->state = SENSOR_DETECTED;
    }
    break;

    case V4L2_POWER_RESUME:
    {
      dprintk(CAM_DBG, "pwr resume-----!\n");
    }  
    break;

    case V4L2_POWER_STANDBY:
    {
      dprintk(CAM_DBG, "pwr stanby-----!\n");
    }
    break;

    default:
    {
      dprintk(CAM_DBG, "pwr off-----!\n");
      sensor->state = SENSOR_NOT_DETECTED;
    }
    break;
  }

  return 0;
}


/**
 * ioctl_deinit - V4L2 sensor interface handler for VIDIOC_INT_DEINIT
 * @s: pointer to standard V4L2 device structure
 *
 * Deinitialize the sensor device
 */
static int ioctl_deinit(struct v4l2_int_device *s)
{
  dprintk(CAM_INF, "ioctl_deinit is called...\n");
  return 0;
}


/**
 * ioctl_init - V4L2 sensor interface handler for VIDIOC_INT_INIT
 * @s: pointer to standard V4L2 device structure
 *
 * Initialize the sensor device (call isx006_configure())
 */
static int ioctl_init(struct v4l2_int_device *s)
{
  dprintk(CAM_INF, "ioctl_init is called...\n");
  return 0;
}

static struct v4l2_int_ioctl_desc isx006_ioctl_desc[] = {
  { .num = vidioc_int_enum_framesizes_num,
    .func = (v4l2_int_ioctl_func *)ioctl_enum_framesizes},
  { .num = vidioc_int_enum_frameintervals_num,
    .func = (v4l2_int_ioctl_func *)ioctl_enum_frameintervals},
  { .num = vidioc_int_s_power_num,
    .func = (v4l2_int_ioctl_func *)ioctl_s_power },
  { .num = vidioc_int_g_priv_num,
    .func = (v4l2_int_ioctl_func *)ioctl_g_priv },
  { .num = vidioc_int_g_ifparm_num,
    .func = (v4l2_int_ioctl_func *)ioctl_g_ifparm },
  { .num = vidioc_int_init_num,
    .func = (v4l2_int_ioctl_func *)ioctl_init },
  { .num = vidioc_int_deinit_num,
    .func = (v4l2_int_ioctl_func *)ioctl_deinit },
  { .num = vidioc_int_enum_fmt_cap_num,
    .func = (v4l2_int_ioctl_func *)ioctl_enum_fmt_cap },
  { .num = vidioc_int_try_fmt_cap_num,
    .func = (v4l2_int_ioctl_func *)ioctl_try_fmt_cap },
  { .num = vidioc_int_g_fmt_cap_num,
    .func = (v4l2_int_ioctl_func *)ioctl_g_fmt_cap },
  { .num = vidioc_int_s_fmt_cap_num,
    .func = (v4l2_int_ioctl_func *)ioctl_s_fmt_cap },
  { .num = vidioc_int_g_parm_num,
    .func = (v4l2_int_ioctl_func *)ioctl_g_parm },
  { .num = vidioc_int_s_parm_num,
    .func = (v4l2_int_ioctl_func *)ioctl_s_parm },
  { .num = vidioc_int_queryctrl_num,
    .func = (v4l2_int_ioctl_func *)ioctl_queryctrl },
  { .num = vidioc_int_g_ctrl_num,
    .func = (v4l2_int_ioctl_func *)ioctl_g_ctrl },
  { .num = vidioc_int_s_ctrl_num,
    .func = (v4l2_int_ioctl_func *)ioctl_s_ctrl },
  { .num = vidioc_int_streamon_num,
    .func = (v4l2_int_ioctl_func *)ioctl_streamon },
  { .num = vidioc_int_streamoff_num,
    .func = (v4l2_int_ioctl_func *)ioctl_streamoff },
};

static struct v4l2_int_slave isx006_slave = {
  .ioctls = isx006_ioctl_desc,
  .num_ioctls = ARRAY_SIZE(isx006_ioctl_desc),
};

static struct v4l2_int_device isx006_int_device = {
  .module = THIS_MODULE,
  .name = ISX006_DRIVER_NAME,
  .priv = &isx006,
  .type = v4l2_int_type_slave,
  .u = {
    .slave = &isx006_slave,
  },
};


/**
 * isx006_probe - sensor driver i2c probe handler
 * @client: i2c driver client device structure
 *
 * Register sensor as an i2c client device and V4L2
 * device.
 */
static int isx006_probe(struct i2c_client *client)
{
  struct isx006_sensor *sensor = &isx006;

  dprintk(CAM_INF, "isx006_probe is called...\n");

  if (i2c_get_clientdata(client))
  {
    dprintk(CAM_ERR, "can't get i2c client data!!");
    return -EBUSY;
  }

  sensor->pdata = &nowplus_isx006_platform_data;

  if (!sensor->pdata) 
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "no platform data?\n");
    return -ENODEV;
  }

  sensor->v4l2_int_device = &isx006_int_device;
  sensor->i2c_client = client;

  /* Make the default capture format VGA, V4L2_PIX_FMT_UYVY */
  sensor->pix.width = 640;
  sensor->pix.height = 480;
  sensor->pix.pixelformat = V4L2_PIX_FMT_UYVY;

  i2c_set_clientdata(client, sensor);

  if (v4l2_int_device_register(sensor->v4l2_int_device))
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "fail to init device register \n");
    i2c_set_clientdata(client, NULL);
  }

  return 0;
}

/**
 * isx006_remove - sensor driver i2c remove handler
 * @client: i2c driver client device structure
 *
 * Unregister sensor as an i2c client device and V4L2
 * device.  Complement of isx006_probe().
 */
static int __exit isx006_remove(struct i2c_client *client)
{
  struct isx006_sensor *sensor = i2c_get_clientdata(client);

  dprintk(CAM_INF, "isx006_remove is called...\n");

  if (!client->adapter)
  {
    printk(CAM_ERR, "no i2c client adapter!!");
    return -ENODEV; /* our client isn't attached */
  }

  v4l2_int_device_unregister(sensor->v4l2_int_device);
  i2c_set_clientdata(client, NULL);

  return 0;
}

static const struct i2c_device_id isx006_id[] = {
  { ISX006_DRIVER_NAME, 0 },
  { },
};

MODULE_DEVICE_TABLE(i2c, isx006_id);


static struct i2c_driver isx006sensor_i2c_driver = {
  .driver = {
    .name = ISX006_DRIVER_NAME,
  },
  .probe = isx006_probe,
  .remove = __exit_p(isx006_remove),
  .id_table = isx006_id,
};

/**
 * isx006_sensor_init - sensor driver module_init handler
 *
 * Registers driver as an i2c client driver.  Returns 0 on success,
 * error code otherwise.
 */
static int __init isx006_sensor_init(void)
{
  int err;

  dprintk(CAM_INF, "isx006_sensor_init is called...\n");

  curr_state = INVALID_MODE;

  err = i2c_add_driver(&isx006sensor_i2c_driver);
  if (err) 
  {
    dprintk(CAM_ERR, ISX006_MOD_NAME "Failed to register" ISX006_DRIVER_NAME ".\n");
    return err;
  }
  
  return 0;
}

module_init(isx006_sensor_init);

/**
 * isx006sensor_cleanup - sensor driver module_exit handler
 *
 * Unregisters/deletes driver as an i2c client driver.
 * Complement of isx006_sensor_init.
 */
static void __exit isx006sensor_cleanup(void)
{
  i2c_del_driver(&isx006sensor_i2c_driver);
}
module_exit(isx006sensor_cleanup);

MODULE_LICENSE("GPL");
MODULE_DESCRIPTION("ISX006 camera sensor driver");
