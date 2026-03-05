/*
 * drivers/media/video/ce147.h
 *
 * Register definitions for the NEC CE147 CameraChip.
 *
 * Author: Sameer Venkatraman, Mohit Jalori (ti.com)
 *
 * Copyright (C) 2008 Texas Instruments.
 *
 * This file is licensed under the terms of the GNU General Public License
 * version 2. This program is licensed "as is" without any warranty of any
 * kind, whether express or implied.
 *****************************************************
 *****************************************************
 * /drivers/media/video/isx006.h
 *
 * ISX006 sensor driver header file
 *
 * Modified by quartz.jang in Samsung Electronics
 */

#include <mach/oscar.h>

#ifndef ISX006_H
#define ISX006_H
#define ZEUS_CAM
#define ISX006_DRIVER_NAME       "isx006"
#define ISX006_MOD_NAME          "ISX006: "

#define ISX006_I2C_ADDR    0x1A
#define ISX006_I2C_RETRY   3
#define ISX006_XCLK        24000000      //have to be fixed

#define SENSOR_DETECTED     1
#define SENSOR_NOT_DETECTED 0

//#define OMAP3430_GPIO_CAMERA_LEVEL_CTRL   167 // TP 
#define OMAP3430_GPIO_CAMERA_EN           152
#define OMAP3430_GPIO_CAMERA_RST          98
#define OMAP3430_GPIO_CAMERA_ISP_INT      100
#define OMAP3430_GPIO_CAMERA_STBY         153  

#define OMAP3430_GPIO_VGA_RST             64 
#define OMAP3430_GPIO_VGA_STBY            101 

#define CONFIG_NOWPLUS_HW_REV CONFIG_NOWPLUS_REV08 // think so!

#define CONFIG_NOWPLUS_REV01                    10      /* REV01 */
#define CONFIG_NOWPLUS_REV01_N01                11      /* REV01 */
#define CONFIG_NOWPLUS_REV01_N02                12      /* REV01 ONEDRAM*/
#define CONFIG_NOWPLUS_REV01_N03                13      /* REV01 REAL*/
#define CONFIG_NOWPLUS_REV01_N04                14      /* REV01 ONEDRAM1G*/
#define CONFIG_NOWPLUS_REV02                    20      /* REV02 UNIVERSAL*/
#define CONFIG_NOWPLUS_REV02_N01                21      /* REV02 REAL*/
#define CONFIG_NOWPLUS_REV03                    30      /* REV03 REAL*/
#define CONFIG_NOWPLUS_REV03_N01                31      /* REV03 DV*/
#define CONFIG_NOWPLUS_REV03_N02                32      /* REV03 AR*/
#define CONFIG_NOWPLUS_REV04                    40      /* REV04 */
#define CONFIG_NOWPLUS_REV05                    50      /* REV05 */
#define CONFIG_NOWPLUS_REV06                    60      /* REV06 */
#define CONFIG_NOWPLUS_REV07                    70      /* REV07 */
#define CONFIG_NOWPLUS_REV08                    80      /* REV08 */
#define CONFIG_NOWPLUS_REV09                    90      /* REV09 */
#define CONFIG_NOWPLUS_REV10                    100     /* REV10 */

#define CONFIG_NOWPLUS_REV                      CONFIG_NOWPLUS_HW_REV

enum isx006_op_mode {
  ISX006_MODE_VIDEO = 0,
  ISX006_MODE_IMAGE = 1,
};

typedef enum {
  AF_LENS_UNFOCUSED_STOP     = 0x00, // 0x00(&0x0F) 
  AF_LENS_UNFOCUSED_MOVING   = 0x00, // 0x01(&0x0F)   
  AF_LENZ_FOCUSED_STOP       = 0x02, // 0x02(&0x0F)
  AF_LENZ_INVALID_STOP       = 0x04, // 0x04(&0x0F)
  AF_LENS_INVALID_MOVING     = 0x05, // 0x05(&0x0F)     
} AFZOOM_Status;

typedef enum
{
  PREVIEW_MODE,
  CAPTURE_MODE,
  INVALID_MODE
} state_type;


/**
 * struct isx006_platform_data - platform data values and access functions
 * @power_set: Power state access function, zero is off, non-zero is on.
 * @ifparm: Interface parameters access function
 * @priv_data_set: device private data (pointer) access function
 */
struct isx006_platform_data {
  int (*power_set)(enum v4l2_power power);
  int (*ifparm)(struct v4l2_ifparm *p);
  int (*priv_data_set)(void *);
};

/**   
 * struct isx006_sensor - main structure for storage of sensor information
 * @pdata: access functions and data for platform level information
 * @v4l2_int_device: V4L2 device structure structure
 * @i2c_client: iic client device structure
 * @pix: V4L2 pixel format information structure
 * @timeperframe: time per frame expressed as V4L fraction
 * @scaler:
 * @ver: isx006 chip version
 * @fps: frames per second value   
 */
struct isx006_sensor {
  const struct isx006_platform_data *pdata;
  struct v4l2_int_device *v4l2_int_device;
  struct i2c_client *i2c_client;
  struct v4l2_pix_format pix;
  struct v4l2_fract timeperframe;
  u32 capture_mode;
  int scaler;
  int ver;
  u8 fps;
  u8 preview_size;
  u8 capture_size;
  u8 state;
  u8 effect;
  u8 iso;
  u8 photometry;
  u8 ev;
  u8 wdr;
  u8 contrast;
  u8 saturation;
  u8 sharpness;
  u8 wb;
  u8 isc;
  u8 scene;
  u8 aewb;
  u8 antishake;
  u8 flash_af;
  u8 flash_capture;
  u8 flash_movie;
  u8 face_detection;
  u8 jpeg_quality;
  s32 zoom;
};

/* delay define */
#define WAIT_CAM_AEAWB        100


/* FPS */
#define ISX006_FPS_15          1
#define ISX006_FPS_30          2
#define ISX006_FPS_60          3
#define ISX006_FPS_120         4

/* Image Size */
#define ISX006_SIZE_176_144    1
#define ISX006_SIZE_320_240    2
#define ISX006_SIZE_640_480    3
#define ISX006_SIZE_720_480    4
#define ISX006_SIZE_800_480    5
#define ISX006_SIZE_1280_720   6
#define ISX006_SIZE_1280_768   7
#define ISX006_SIZE_1280_960   8
#define ISX006_SIZE_1600_960   9
#define ISX006_SIZE_1600_1200  10
#define ISX006_SIZE_2048_1232  11
#define ISX006_SIZE_2048_1536  12
#define ISX006_SIZE_2560_1536  13
#define ISX006_SIZE_2560_1920  14
#define ISX006_SIZE_720P       15

/* Image Effect */
#define ISX006_EFFECT_OFF      1
#define ISX006_EFFECT_BW       2
#define ISX006_EFFECT_GREY     3
#define ISX006_EFFECT_SEPIA    4
#define ISX006_EFFECT_SHARPEN  5
#define ISX006_EFFECT_NEGATIVE 6
#define ISX006_EFFECT_ANTIQUE  7
#define ISX006_EFFECT_AQUA     8
#define ISX006_EFFECT_RED      9
#define ISX006_EFFECT_PINK     10
#define ISX006_EFFECT_YELLOW   11
#define ISX006_EFFECT_GREEN    12
#define ISX006_EFFECT_BLUE     13
#define ISX006_EFFECT_PURPLE   14

/* ISO */
#define ISX006_ISO_AUTO        1
#define ISX006_ISO_50          2
#define ISX006_ISO_100         3
#define ISX006_ISO_200         4
#define ISX006_ISO_400         5
#define ISX006_ISO_800         6

/* Photometry */
#define ISX006_PHOTOMETRY_CENTER   1
#define ISX006_PHOTOMETRY_SPOT     2
#define ISX006_PHOTOMETRY_MATRIX   3

/* EV */
#define ISX006_EV_MINUS_2P0    1
#define ISX006_EV_MINUS_1P5    2
#define ISX006_EV_MINUS_1P0    3
#define ISX006_EV_MINUS_0P5    4
#define ISX006_EV_DEFAULT      5
#define ISX006_EV_PLUS_0P5     6
#define ISX006_EV_PLUS_1P0     7
#define ISX006_EV_PLUS_1P5     8
#define ISX006_EV_PLUS_2P0     9

/* WDR */
#define ISX006_WDR_OFF         1
#define ISX006_WDR_ON          2
#define ISX006_WDR_AUTO        3

/* Contrast */
#define ISX006_CONTRAST_MINUS_3      1
#define ISX006_CONTRAST_MINUS_2      2
#define ISX006_CONTRAST_MINUS_1      3
#define ISX006_CONTRAST_DEFAULT      4
#define ISX006_CONTRAST_PLUS_1       5
#define ISX006_CONTRAST_PLUS_2       6
#define ISX006_CONTRAST_PLUS_3       7

/* Saturation */
#define ISX006_SATURATION_MINUS_3    1
#define ISX006_SATURATION_MINUS_2    2
#define ISX006_SATURATION_MINUS_1    3
#define ISX006_SATURATION_DEFAULT    4
#define ISX006_SATURATION_PLUS_1     5
#define ISX006_SATURATION_PLUS_2     6
#define ISX006_SATURATION_PLUS_3     7

/* Sharpness */
#define ISX006_SHARPNESS_MINUS_3     1
#define ISX006_SHARPNESS_MINUS_2     2
#define ISX006_SHARPNESS_MINUS_1     3
#define ISX006_SHARPNESS_DEFAULT     4
#define ISX006_SHARPNESS_PLUS_1      5
#define ISX006_SHARPNESS_PLUS_2      6
#define ISX006_SHARPNESS_PLUS_3      7

/* White Balance */
#define ISX006_WB_AUTO               1
#define ISX006_WB_DAYLIGHT           2
#define ISX006_WB_INCANDESCENT       3
#define ISX006_WB_FLUORESCENT        4
#define ISX006_WB_CLOUDY             5

/* Image Stabilization */
#define ISX006_ISC_STILL_OFF         1
#define ISX006_ISC_STILL_ON          2
#define ISX006_ISC_STILL_AUTO        3
#define ISX006_ISC_MOVIE_ON          4

/* Scene Mode */
#define ISX006_SCENE_OFF             1
#define ISX006_SCENE_PORTRAIT        2
#define ISX006_SCENE_LANDSCAPE       3
#define ISX006_SCENE_SUNSET          4
#define ISX006_SCENE_DAWN            5
#define ISX006_SCENE_NIGHTSHOT       6
#define ISX006_SCENE_TEXT            7
#define ISX006_SCENE_SPORTS          8
#define ISX006_SCENE_AGAINST_LIGHT   9
#define ISX006_SCENE_INDOORS         10
#define ISX006_SCENE_BEACH           11
#define ISX006_SCENE_SNOW            12
#define ISX006_SCENE_FALLCOLOR       13
#define ISX006_SCENE_FIREWORKS       14

/* Auto Exposure & Auto White Balance */
#define ISX006_AE_LOCK_AWB_LOCK      1
#define ISX006_AE_LOCK_AWB_UNLOCK    2
#define ISX006_AE_UNLOCK_AWB_LOCK    3
#define ISX006_AE_UNLOCK_AWB_UNLOCK  4

/* Anti-Shake */
#define ISX006_ANTI_SHAKE_OFF        1
#define ISX006_ANTI_SHAKE_ON         2

/* Flash Setting */
#define ISX006_FLASH_AF_OFF          1
#define ISX006_FLASH_AF_ON           2
#define ISX006_FLASH_AF_AUTO         3

#define ISX006_FLASH_CAPTURE_OFF     1
#define ISX006_FLASH_CAPTURE_ON      2
#define ISX006_FLASH_CAPTURE_AUTO    3

#define ISX006_FLASH_MOVIE_OFF       0
#define ISX006_FLASH_MOVIE_ON        1

/* Face Detection */
#define ISX006_FACE_DETECTION_OFF    1
#define ISX006_FACE_DETECTION_ON     2

/* Auto Focus Mode */
#define ISX006_AF_INIT_NORMAL        1
#define ISX006_AF_INIT_MACRO         2
#define ISX006_AF_START              3
#define ISX006_AF_STOP               4


/* Auto Focus Status */
#define ISX006_AF_STATUS_PROGRESS    1
#define ISX006_AF_STATUS_SUCCESS     2
#define ISX006_AF_STATUS_FAIL        3

/* Digital Zoom */
#define ISX006_ZOOM_1P00X            1
#define ISX006_ZOOM_1P25X            2
#define ISX006_ZOOM_1P50X            3
#define ISX006_ZOOM_1P75X            4
#define ISX006_ZOOM_2P00X            5
#define ISX006_ZOOM_2P25X            6
#define ISX006_ZOOM_2P50X            7
#define ISX006_ZOOM_2P75X            8
#define ISX006_ZOOM_3P00X            9
#define ISX006_ZOOM_3P25X            10
#define ISX006_ZOOM_3P50X            11
#define ISX006_ZOOM_3P75X            12
#define ISX006_ZOOM_4P00X            13

/* JPEG Quality */
#define ISX006_JPEG_SUPERFINE        1
#define ISX006_JPEG_FINE             2
#define ISX006_JPEG_NORMAL           3
#define ISX006_JPEG_ECONOMY          4

struct isx006_reg
{
	u16 addr;
	u16 value;
};

const static struct isx006_reg init_cam[] = 
{
	{0x000B,0x0000},	// PLL_CKSEL         
	{0x02C7,0x0000},	// SRCCK_DIV         
	{0x02B8,0x1000},	// VIF_CLKCONFIG1    
	{0x02B9,0x1000},	// VIF_CLKCONFIG2    
	{0x02BA,0x5000},	// VIF_CLKCONFIG3    
	{0x02BB,0x5000},	// VIF_CLKCONFIG4    
	{0x02BC,0x1000},	// VIF_CLKCONFIG5    
	{0x02BD,0x5000},	// VIF_CLKCONFIG6    
	{0x02BE,0x5000},	// VIF_CLKCONFIG7    
	{0x02C0,0x4000},	// VIF_CLKCONFIG9    
	{0x02C1,0x4000},	// VIF_CLKCONFIG10   
	{0x4C10,0x4000},	// VIF_CLKCONFIG13   
	{0x033E,0x0100},	// HD_PLL_CKSEL      
	{0x0348,0x0000},	// VIF_CLKCONFIG_HD1 
	{0x0349,0x0000},	// VIF_CLKCONFIG_HD2 
	{0x034A,0x0100},	// VIF_CLKCONFIG_HD3 
	{0x034B,0x0100},	// VIF_CLKCONFIG_HD4 
	{0x4044,0xC021},	// 1SECCLK_ALL       
	{0x4046,0x302A},	// 1SECCLK_HD_1_1    
	{0x4048,0xA032},	// 1SECCLK_HD_1_2                                               
	{0x402B,0x9900},	// FPS_SENSALL                                                  
	{0x402C,0x2F01},	// FPS_SENS_HD_1_1                                              
	{0x4050,0x5D02},	// FPS_SENS_HD_1_2                                              
	{0x4060,0xC021},	// PIXEL_CLK                                                    
	{0x4062,0x302A},	// PIXEL_CLK_HD_1_1                                             
	{0x4064,0xA032},	// PIXEL_CLK_HD_1_2                                             
	{0x403E,0xE322},	// FLSHT50                                                      
	{0x4074,0x2D24},	// FLSHT50_HD_1_1                                               
	{0x4078,0x3A25},	// FLSHT50_HD_1_2                                               
	{0x4040,0xD621},	// FLSHT60                                                      
	{0x4076,0x2023},	// FLSHT60_HD_1_1                                               
	{0x407A,0x2D24},	// FLSHT60_HD_1_2                                               
	{0x02A2,0x0000},	// VADJ_SENS_1_1                                                
	{0x0364,0x2700},	// VADJ_SENS_HD_1_1                                             
	{0x02A4,0x0000},	// VADJ_SENS_1_2                                                
	{0x0366,0x0000},	// VADJ_SENS_HD_1_2                                             
	{0x02A6,0x0000},	// VADJ_SENS_1_4                                                
	{0x02A8,0x0000},	// VADJ_SENS_1_8                                                
	{0x4C14,0x4004},	// FLC_OPD_HEIGHT_NORMAL_1_1                                    
	{0x4C1C,0x2004},	// FLC_OPD_HEIGHT_HD_1_1                                        
	{0x4C16,0xC003},	// FLC_OPD_HEIGHT_NORMAL_1_2                                    
	{0x4C1E,0xC002},	// FLC_OPD_HEIGHT_HD_1_2                                        
	{0x4C18,0xE001},	// FLC_OPD_HEIGHT_NORMAL_1_4                                    
	{0x4C1A,0xE000},	// FLC_OPD_HEIGHT_NORMAL_1_8                                    
	{0x02C4,0x0A01},	// GPIO_FUNCSEL      : AF PWM & UART enable                     
	{0x4C86,0x0100},	// VIF_DATA_MODE     : USESRAM=1, ASYNCHS=0, RGBCCENTOR=0       


	// AF Driver 8bit

	{0xC000,0xF7B5}, 
	{0xC002,0x0E4D},   
	{0xC004,0x0E4C}, 
	{0xC006,0x0F4A},   
	{0xC008,0x0F4F}, 
	{0xC00A,0x104B},   
	{0xC00C,0x0021}, 
	{0xC00E,0x002A},   
	{0xC010,0x04D9}, 
	{0xC012,0x6E5C},   
	{0xC014,0x6654}, 
	{0xC016,0x0131},   
	{0xC018,0x9142}, 
	{0xC01A,0xFAD3},   
	{0xC01C,0x0021}, 
	{0xC01E,0x002B},   
	{0xC020,0x04D9}, 
	{0xC022,0x0022},   
	{0xC024,0x7A54}, 
	{0xC026,0x0131},   
	{0xC028,0x9942}, 
	{0xC02A,0xFBD3},   
	{0xC02C,0x0849}, 
	{0xC02E,0x8860},   
	{0xC030,0x0199}, 
	{0xC032,0x0848},   
	{0xC034,0x0860}, 
	{0xC036,0x03B0},   
	{0xC038,0x0120}, 
	{0xC03A,0xF0BD},   
	{0xC03C,0x200D}, 
	{0xC03E,0x1800},   
	{0xC040,0x200D}, 
	{0xC042,0x1800},   
	{0xC044,0x0400}, 
	{0xC046,0x0000},   
	{0xC048,0x240D}, 
	{0xC04A,0x1800},   
	{0xC04C,0x0C00}, 
	{0xC04E,0x0000},   
	{0xC050,0x240D}, 
	{0xC052,0x1800},   
	{0xC054,0x200D}, 
	{0xC056,0x1800},   
	{0xC058,0x80B5}, 
	{0xC05A,0x1F78},   
	{0xC05C,0x002F}, 
	{0xC05E,0x02D1},   
	{0xC060,0x00F0}, 
	{0xC062,0xB8F8},   
	{0xC064,0x80BD}, 
	{0xC066,0x00F0},   
	{0xC068,0x01F8}, 
	{0xC06A,0xFBE7},   
	{0xC06C,0xFFB5}, 
	{0xC06E,0x83B0},   
	{0xC070,0x0C1C}, 
	{0xC072,0x1F1C},   
	{0xC074,0x0025}, 
	{0xC076,0x0823},   
	{0xC078,0xF85E}, 
	{0xC07A,0xEB43},   
	{0xC07C,0x544E}, 
	{0xC07E,0x9842},   
	{0xC080,0x28D1}, 
	{0xC082,0xF280},   
	{0xC084,0xA01A}, 
	{0xC086,0x02D5},   
	{0xC088,0x4042}, 
	{0xC08A,0x0121},   
	{0xC08C,0x00E0}, 
	{0xC08E,0x0021},   
	{0xC090,0x3170}, 
	{0xC092,0x0004},   
	{0xC094,0x000C}, 
	{0xC096,0x7080},   
	{0xC098,0xB080}, 
	{0xC09A,0x1BD1},   
	{0xC09C,0xA001}, 
	{0xC09E,0x0004},   
	{0xC0A0,0x000C}, 
	{0xC0A2,0x00AB},   
	{0xC0A4,0x1880}, 
	{0xC0A6,0x00F0},   
	{0xC0A8,0xEEF8}, 
	{0xC0AA,0x00AB},   
	{0xC0AC,0x1880}, 
	{0xC0AE,0xB068},   
	{0xC0B0,0x6A46}, 
	{0xC0B2,0x0221},   
	{0xC0B4,0x0368}, 
	{0xC0B6,0x0C20},   
	{0xC0B8,0x7FF6}, 
	{0xC0BA,0xAFFB},   
	{0xC0BC,0x0128}, 
	{0xC0BE,0x04D0},   
	{0xC0C0,0x0020}, 
	{0xC0C2,0xC043},   
	{0xC0C4,0x3881}, 
	{0xC0C6,0x0020},   
	{0xC0C8,0x7FE0}, 
	{0xC0CA,0x0398},   
	{0xC0CC,0x0480}, 
	{0xC0CE,0x0120},   
	{0xC0D0,0x3881}, 
	{0xC0D2,0x7AE0},   
	{0xC0D4,0x7878}, 
	{0xC0D6,0x3E4E},   
	{0xC0D8,0x0290}, 
	{0xC0DA,0xB978},   
	{0xC0DC,0x4000}, 
	{0xC0DE,0x401A},   
	{0xC0E0,0xF978}, 
	{0xC0E2,0x401A},   
	{0xC0E4,0xB188}, 
	{0xC0E6,0x4900},   
	{0xC0E8,0x7FF6}, 
	{0xC0EA,0x9CFB},   
	{0xC0EC,0x0404}, 
	{0xC0EE,0x240C},   
	{0xC0F0,0x388A}, 
	{0xC0F2,0xA042},   
	{0xC0F4,0x02DA}, 
	{0xC0F6,0x0121},   
	{0xC0F8,0x041C}, 
	{0xC0FA,0x00E0},   
	{0xC0FC,0x0021}, 
	{0xC0FE,0x0191},   
	{0xC100,0x0298}, 
	{0xC102,0x0026},   
	{0xC104,0x0028}, 
	{0xC106,0x0BDD},   
	{0xC108,0x301C}, 
	{0xC10A,0x211C},   
	{0xC10C,0x3A1C}, 
	{0xC10E,0x00F0},   
	{0xC110,0x9FF8}, 
	{0xC112,0x4019},   
	{0xC114,0x0504}, 
	{0xC116,0x2D0C},   
	{0xC118,0x7878}, 
	{0xC11A,0x0136},   
	{0xC11C,0xB042}, 
	{0xC11E,0xF3DC},   
	{0xC120,0x2B4E}, 
	{0xC122,0xB088},   
	{0xC124,0x401B}, 
	{0xC126,0xB080},   
	{0xC128,0x0823}, 
	{0xC12A,0xF85E},   
	{0xC12C,0x0123}, 
	{0xC12E,0xD842},   
	{0xC130,0x13D1}, 
	{0xC132,0x0199},   
	{0xC134,0x0029}, 
	{0xC136,0x02D1},   
	{0xC138,0x0121}, 
	{0xC13A,0x3981},   
	{0xC13C,0x0DE0}, 
	{0xC13E,0x7188},   
	{0xC140,0x281C}, 
	{0xC142,0x7FF6},   
	{0xC144,0xB9FA}, 
	{0xC146,0x3881},   
	{0xC148,0x7188}, 
	{0xC14A,0x281C},   
	{0xC14C,0x7FF6}, 
	{0xC14E,0xB4FA},   
	{0xC150,0x0029}, 
	{0xC152,0x02D0},   
	{0xC154,0x3889},
	{0xC156,0x0130},   
	{0xC158,0x3881}, 
	{0xC15A,0x7878},   
	{0xC15C,0x0025}, 
	{0xC15E,0x0028},   
	{0xC160,0x32DD}, 
	{0xC162,0x281C},   
	{0xC164,0x211C}, 
	{0xC166,0x3A1C},   
	{0xC168,0x00F0}, 
	{0xC16A,0x72F8},   
	{0xC16C,0x0199},
	{0xC16E,0x0029},   
	{0xC170,0x07D1}, 
	{0xC172,0xB188},   
	{0xC174,0x0029}, 
	{0xC176,0x04DD},   
	{0xC178,0x0130}, 
	{0xC17A,0x0004},   
	{0xC17C,0x000C}, 
	{0xC17E,0x0139},   
	{0xC180,0xB180}, 
	{0xC182,0x3178},   
	{0xC184,0x0029}, 
	{0xC186,0x02D1},   
	{0xC188,0xF188}, 
	{0xC18A,0x0818},   
	{0xC18C,0x01E0}, 
	{0xC18E,0xF188},   
	{0xC190,0x081A}, 
	{0xC192,0xF080},   
	{0xC194,0xF088}, 
	{0xC196,0x00AB},   
	{0xC198,0x8001}, 
	{0xC19A,0x0004},   
	{0xC19C,0x000C}, 
	{0xC19E,0x1880},   
	{0xC1A0,0x00F0}, 
	{0xC1A2,0x71F8},   
	{0xC1A4,0x00AB}, 
	{0xC1A6,0x1880},   
	{0xC1A8,0xB068}, 
	{0xC1AA,0x6A46},   
	{0xC1AC,0x0221}, 
	{0xC1AE,0x0368},   
	{0xC1B0,0x0C20}, 
	{0xC1B2,0x7FF6},   
	{0xC1B4,0x32FB}, 
	{0xC1B6,0x0128},   
	{0xC1B8,0x82D1}, 
	{0xC1BA,0xF088},   
	{0xC1BC,0x0399}, 
	{0xC1BE,0x0880},   
	{0xC1C0,0x7878}, 
	{0xC1C2,0x0135},   
	{0xC1C4,0xA842},
	{0xC1C6,0xCCDC},   
	{0xC1C8,0x0120}, 
	{0xC1CA,0x07B0},   
	{0xC1CC,0xF0BD}, 
	{0xC1CE,0x0000},   
	{0xC1D0,0x240D}, 
	{0xC1D2,0x1800},   
	{0xC1D4,0xF8B5}, 
	{0xC1D6,0x1C1C},   
	{0xC1D8,0x151C}, 
	{0xC1DA,0x061C},   
	{0xC1DC,0x0F1C}, 
	{0xC1DE,0xB801},   
	{0xC1E0,0x0004}, 
	{0xC1E2,0x000C},   
	{0xC1E4,0x00AB}, 
	{0xC1E6,0x1880},   
	{0xC1E8,0x00F0}, 
	{0xC1EA,0x4DF8},   
	{0xC1EC,0x00AB}, 
	{0xC1EE,0x1880},   
	{0xC1F0,0x0948}, 
	{0xC1F2,0x6A46},   
	{0xC1F4,0x8068}, 
	{0xC1F6,0x0221},   
	{0xC1F8,0x0368}, 
	{0xC1FA,0x0C20},   
	{0xC1FC,0x7FF6}, 
	{0xC1FE,0x0DFB},   
	{0xC200,0x0128}, 
	{0xC202,0x01D0},   
	{0xC204,0x0020}, 
	{0xC206,0x06E0},   
	{0xC208,0x381C}, 
	{0xC20A,0x291C},   
	{0xC20C,0x221C}, 
	{0xC20E,0x3780},   
	{0xC210,0x00F0}, 
	{0xC212,0x04F8},   
	{0xC214,0x0120}, 
	{0xC216,0xF8BD},   
	{0xC218,0x240D}, 
	{0xC21A,0x1800},   
	{0xC21C,0x80B5}, 
	{0xC21E,0x171C},   
	{0xC220,0x401A}, 
	{0xC222,0x00D5},   
	{0xC224,0x4042}, 
	{0xC226,0xBA89},   
	{0xC228,0x0109},
	{0xC22A,0x5143},   
	{0xC22C,0x0007}, 
	{0xC22E,0x000F},   
	{0xC230,0x00D0},
	{0xC232,0x5118},   
	{0xC234,0xF889}, 
	{0xC236,0x4118},   
	{0xC238,0x7869}, 
	{0xC23A,0x0918},   
	{0xC23C,0x7FF6}, 
	{0xC23E,0x3CFA},   
	{0xC240,0x024B}, 
	{0xC242,0x9842},   
	{0xC244,0x00D9}, 
	{0xC246,0x181C},   
	{0xC248,0x3881}, 
	{0xC24A,0x80BD},   
	{0xC24C,0xFF7F}, 
	{0xC24E,0x0000},   
	{0xC250,0x80B5}, 
	{0xC252,0x9378},   
	{0xC254,0x8342}, 
	{0xC256,0x05DD},   
	{0xC258,0x0130}, 
	{0xC25A,0x4843},   
	{0xC25C,0x0A1C}, 
	{0xC25E,0x011C},   
	{0xC260,0x581C}, 
	{0xC262,0x09E0},   
	{0xC264,0x5378}, 
	{0xC266,0xD278},   
	{0xC268,0x9F1A}, 
	{0xC26A,0x8742},   
	{0xC26C,0x09DC}, 
	{0xC26E,0x181A},   
	{0xC270,0x4843}, 
	{0xC272,0x0B1C},   
	{0xC274,0x011C}, 
	{0xC276,0x501C},   
	{0xC278,0x7FF6}, 
	{0xC27A,0xD4FA},   
	{0xC27C,0x0004}, 
	{0xC27E,0x000C},   
	{0xC280,0x80BD}, 
	{0xC282,0x081C},   
	{0xC284,0xFCE7}, 
	{0xC286,0x0102},   
	{0xC288,0x0012}, 
	{0xC28A,0x0843},   
	{0xC28C,0x0004}, 
	{0xC28E,0x000C},   
	{0xC290,0xF746}, 
	{0xC292,0x0000},   
	{0xC294,0xE50A}, 
	{0xC296,0x1800},   

	{0x485C,0x9802}, 	//AF_DRV_SIZE                                                 
	{0x485E,0x6556}, 	//AF_DRV_CHKSUM_CODE 
		
	// AF Driver END

	{0x0022,0x8002},	 // HSIZE_MONI 640 (Preview 640 (Horizontal Size) )
	{0x0028,0xE001},	 // VSIZE_MONI 480 (Preview 480 (Vertical Size) )  

	{0x0009,0x1600},	// INCK_SET          : INCK 24MHz 
	{0xFEFE,0xFEFE}
};

const static struct isx006_reg dummy_data[] = 
{
	{0xFEFE,0xFEFE}
};

struct isx006_preview_size {
  unsigned long width;
  unsigned long height;
};

const static struct isx006_preview_size isx006_preview_sizes[] = {
  {176,144},
  {320,240},
  {640,480},     
  {800,480},
};

struct isx006_capture_size {
  unsigned long width;
  unsigned long height;
};

/* Image sizes */
const static struct isx006_capture_size isx006_image_sizes[] = {
  {176,144},
  {320,240},
  {640,480},
  {800,480},  
  {1280,768},
  {1600,1200},
  {2048,1232},
  {2048,1536},
  {2560,1920},
};

#endif /* ifndef ISX006_H */
