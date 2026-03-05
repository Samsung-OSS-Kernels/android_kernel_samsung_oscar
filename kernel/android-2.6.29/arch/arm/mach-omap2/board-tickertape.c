/*
 * linux/arch/arm/mach-omap2/board-tickertape.c
 *
 * Copyright (C) 2008 Texas Instruments Inc.
 * Vikram Pandita <vikram.pandita@ti.com>
 *
 * Modified from mach-omap2/board-zeus.c
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 */

#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/platform_device.h>
#include <linux/delay.h>
#include <linux/input.h>
#include <linux/gpio_keys.h>
#include <linux/workqueue.h>
#include <linux/err.h>
#include <linux/clk.h>
#include <linux/synaptics_i2c_rmi.h>
#include <linux/spi/spi.h>
#include <linux/i2c/twl4030.h>
#include <linux/interrupt.h>
#include <linux/regulator/machine.h>
#include <linux/switch.h>    
#include <linux/io.h>

#include <mach/hardware.h>
#include <asm/mach-types.h>
#include <asm/mach/arch.h>
#include <asm/mach/map.h>

#include <mach/mcspi.h>
#include <mach/gpio.h>
#include <mach/mux.h>
#include <mach/board.h>
#include <mach/usb.h>
#include <mach/common.h>
#include <mach/dma.h>
#include <mach/gpmc.h>
#include <mach/usb.h>
#include <mach/mux.h>

#include <asm/io.h>
#include <asm/delay.h>
#include <mach/control.h>

#include <mach/display.h>
#include <mach/board-tickertape.h>
#include <mach/tickertape.h>
#include <mach/omap-pm.h>
#include <linux/interrupt.h>
#include <mach/control.h>
#include <mach/clock.h>

#include "sdram-qimonda-hyb18m512160af-6.h"
#include "mmc-twl4030.h"
#include "pm.h"
#include "omap3-opp.h"

#include <media/v4l2-int-device.h>

#include <mach/prcm.h>
#include "cm.h"
#include "prcm-common.h"

#if defined(CONFIG_VIDEO_IMX046) || defined(CONFIG_VIDEO_IMX046_MODULE)
#include <media/imx046.h>
extern struct imx046_platform_data zoom2_imx046_platform_data;
#endif

//extern void zoom2_cam_init(void);

#ifdef CONFIG_PM
#include <../drivers/media/video/omap/omap_voutdef.h>
#endif

#define ZEUS_CAM
#ifdef ZEUS_CAM
/* include files for cam pmic (power) and cam sensor */
#include "../../../drivers/media/video/cam_pmic.h"
#include "../../../drivers/media/video/ce147.h"
struct ce147_platform_data zeus_ce147_platform_data;
#endif

u32 hw_revision;
EXPORT_SYMBOL(hw_revision);
//extern void zoom2_cam_init(void);

#ifdef CONFIG_VIDEO_LV8093
#include <media/lv8093.h>
//extern struct imx046_platform_data zoom2_lv8093_platform_data;
#define LV8093_PS_GPIO			7
/* GPIO7 is connected to lens PS pin through inverter */
#define LV8093_PWR_OFF			1
#define LV8093_PWR_ON			(!LV8093_PWR_OFF)
#endif

#ifndef CONFIG_TWL4030_CORE
#error "no power companion board defined!"
#endif

#ifdef CONFIG_WL127X_RFKILL
#include <linux/wl127x-rfkill.h>
#endif

#define OMAP_SYNAPTICS_GPIO		142
#define OMAP_ATMEL_GPIO		142	// ryun 20091125

#define ZEUS_TS_GPIO_IRQ_SDPV1	3
#define CONFIG_DISABLE_HFCLK 1
#define ENABLE_VAUX3_DEDICATED  0x03
#define ENABLE_VAUX3_DEV_GRP  	0x20
#define  ZEUS_ETHR_GPIO_IRQ_SDPV1 29
#define	 ZEUS_ETHR_GPIO_IRQ_SDPV2 6
#define ZEUS_SMC91X_CS		3	
#define ZEUS_TS_GPIO_IRQ_SDPV2	2

#define ZEUS_ETHR_START		DEBUG_BASE
#define WL127X_BTEN_GPIO            63  
#define WL127X_WLAN_EN_GPIO 160

#define WL127X_WLAN_IRQ_GPIO  21

extern int always_opp5;
#define TWL4030_USING_BROADCAST_MSG 
#define TWL4030_VPLL1_REMAP             0x31
#define TWL4030_VPLL2_REMAP             0x35
#define TWL4030_VINTANA1_REMAP          0x41
#define TWL4030_VDD1_REMAP              0x57
#define TWL4030_VDD2_REMAP              0x65
#define TWL4030_HFCLKOUT_REMAP          0x8D
#define CLEAR_REMAP                     0x0

#define TWL4030_MSECURE_GPIO 22
#define OMAP_MICROUSBSW_GPIO		10

#define OMAP_SYNAPTICS_GPIO		142
int usbsel = 1;	
EXPORT_SYMBOL(usbsel);
void (*usbsel_notify)(int) = NULL;
EXPORT_SYMBOL(usbsel_notify);

static char str_powerup_reason[15];

static struct resource zeus_smc91x_resources[] = {
	[0] = {
	//	.start	= OMAP34XX_ETHR_START,
	//	.end	= OMAP34XX_ETHR_START + SZ_4K,
		.flags	= IORESOURCE_MEM,
	},
	[1] = {
		.start	= 0,
		.end	= 0,
		.flags	= IORESOURCE_IRQ | IORESOURCE_IRQ_LOWLEVEL,
	},
};

static struct platform_device zeus_smc91x_device = {
	.name		= "smc91x",
	.id		= -1,
	.num_resources	= ARRAY_SIZE(zeus_smc91x_resources),
	.resource	= zeus_smc91x_resources,
};

#ifdef CONFIG_WL127X_RFKILL
static struct wl127x_rfkill_platform_data wl127x_plat_data = {
	.bt_nshutdown_gpio =WL127X_BTEN_GPIO , 	/* Bluetooth Enable GPIO */
	.fm_enable_gpio = -1,		/* FM Enable GPIO */
};

static struct platform_device zoom2_wl127x_device = {
	.name           = "wl127x-rfkill",
	.id             = -1,
	.dev.platform_data = &wl127x_plat_data,
};
#endif
static int zeus_twl4030_keymap[] = {
	KEY(0, 0, KEY_LEFT),
	KEY(0, 1, KEY_RIGHT),
	KEY(0, 2, KEY_A),
	KEY(0, 3, KEY_B),
	KEY(0, 4, KEY_C),
	KEY(1, 0, KEY_DOWN),
	KEY(1, 1, KEY_UP),
	KEY(1, 2, KEY_E),
	KEY(1, 3, KEY_F),
	KEY(1, 4, KEY_G),
	KEY(2, 0, KEY_ENTER),
	KEY(2, 1, KEY_I),
	KEY(2, 2, KEY_J),
	KEY(2, 3, KEY_K),
	KEY(2, 4, KEY_3),
	KEY(3, 0, KEY_M),
	KEY(3, 1, KEY_N),
	KEY(3, 2, KEY_O),
	KEY(3, 3, KEY_P),
	KEY(3, 4, KEY_Q),
	KEY(4, 0, KEY_R),
	KEY(4, 1, KEY_4),
	KEY(4, 2, KEY_T),
	KEY(4, 3, KEY_U),
	KEY(4, 4, KEY_D),
	KEY(5, 0, KEY_V),
	KEY(5, 1, KEY_W),
	KEY(5, 2, KEY_L),
	KEY(5, 3, KEY_S),
	KEY(5, 4, KEY_H),
	0
};

static struct twl4030_keypad_data zeus_kp_data = {
	.rows		= 5,
	.cols		= 6,
	.keymap		= zeus_twl4030_keymap,
	.keymapsize	= ARRAY_SIZE(zeus_twl4030_keymap),
	.rep		= 1,
};
static struct resource zeus_power_key_resource = {
                .start  = 0,
                .end    = 0,
                .flags  = IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL,
};
static struct platform_device zeus_power_key_device = {
        .name           = "power_key_device",
        .id             = -1,
        .num_resources  = 1,
        .resource       = &zeus_power_key_resource,
};
#ifdef CONFIG_INPUT_ZEUS_EAR_KEY
static struct resource zeus_ear_key_resource = {
                .start  = 0,
                .end    = 0,
                .flags  = IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL,
};
static struct platform_device zeus_ear_key_device = {
        .name           = "ear_key_device",
        .id             = -1,
        .num_resources  = 1,
        .resource       = &zeus_ear_key_resource,
};
#endif


static struct resource samsung_charger_resources[] = {
    [0] = {
        // USB IRQ
        .start = 0,
        .end   = 0,
        .flags = IORESOURCE_IRQ | IORESOURCE_IRQ_SHAREABLE,
    },
    
    [1] = {
        // TA IRQ
        .start = 0,
        .end   = 0,
        .flags = IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHEDGE | IORESOURCE_IRQ_LOWEDGE,
    },

    [2] = {
        // CHG_ING_N
        .start = 0,
        .end   = 0,
        .flags = IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHEDGE | IORESOURCE_IRQ_LOWEDGE,
    },

    [3] = {
        // CHG_EN
        .start = 0,
        .end   = 0,
        .flags = IORESOURCE_IRQ,
    },
};

static struct platform_device samsung_battery_device = {
    .name           = "secBattMonitor",
    .id             = -1,
    .num_resources  = 0, 
};
 
static struct platform_device samsung_charger_device = {
    .name           = "secChargerDev",
    .id             = -1,
    .num_resources  = ARRAY_SIZE(samsung_charger_resources), 
    .resource       = samsung_charger_resources,
};

static struct platform_device samsung_vibrator_device = {
    .name           = "secVibrator",
    .id             = -1,
    .num_resources  = 0, 
};

static struct platform_device samsung_pl_sensor_power_device = {
    .name           = "secPLSensorPower",
    .id             = -1,
    .num_resources  = 0, 
}; 

static int __init msecure_init(void)
{
	int ret = 0;

#ifdef CONFIG_RTC_DRV_TWL4030
	/* 3430ES2.0 doesn't have msecure/gpio-22 line connected to T2 */
	if (omap_type() == OMAP2_DEVICE_TYPE_GP &&
			omap_rev() < OMAP3430_REV_ES2_0) {
		void __iomem *msecure_pad_config_reg =
	omap_ctrl_base_get() + 0xA3C;
		int mux_mask = 0x04;
		u16 tmp;

		ret = gpio_request(TWL4030_MSECURE_GPIO, "msecure");
		if (ret < 0) {
			printk(KERN_ERR "msecure_init: can't"
				"reserve GPIO:%d !\n", TWL4030_MSECURE_GPIO);
			goto out;
		}
		/*
		 * TWL4030 will be in secure mode if msecure line from OMAP
		 * is low. Make msecure line high in order to change the
		 * TWL4030 RTC time and calender registers.
		 */
		tmp = __raw_readw(msecure_pad_config_reg);
		tmp &= 0xF8;	/* To enable mux mode 03/04 = GPIO_RTC */
		tmp |= mux_mask;/* To enable mux mode 03/04 = GPIO_RTC */
		__raw_writew(tmp, msecure_pad_config_reg);

		gpio_direction_output(TWL4030_MSECURE_GPIO, 1);
	}
out:
#endif
	return ret;
}

//ZEUS_LCD
static struct omap2_mcspi_device_config zeus_lcd_mcspi_config = {
	.turbo_mode		= 0,
	.single_channel		= 1,  /* 0: slave, 1: master */
};

static struct omap2_mcspi_device_config sideload_spi_config = {
	.turbo_mode = 0,
	.single_channel = 1,
};
//ZEUS_LCD
static struct spi_board_info zeus_spi_board_info[] __initdata = {
	//ZEUS LCD
		[0] = {
		.modalias		= "tl2796_disp_spi",
		.bus_num		= 1,
		.chip_select		= 0,
		.max_speed_hz		= 375000,
		.controller_data 	= &zeus_lcd_mcspi_config,
	},//ZEUS LCD
       {
		.modalias		= "usb2611_sideload_spi",
		.bus_num		= 1,
		.chip_select	= 3,
		.max_speed_hz	= 6000000,
		.controller_data = &sideload_spi_config,
	},
};

#define TV_PANEL_ENABLE_GPIO		95

static unsigned backlight_gpio;
static unsigned enable_gpio;
static int lcd_enabled;
static int dvi_enabled;

#define PM_RECEIVER			TWL4030_MODULE_PM_RECEIVER
#define ENABLE_VAUX2_DEDICATED		0x09
#define ENABLE_VAUX2_DEV_GRP		0x20
#define ENABLE_VAUX3_DEDICATED		0x03
#define ENABLE_VAUX3_DEV_GRP		0x20

#define ENABLE_VPLL2_DEDICATED          0x05
#define ENABLE_VPLL2_DEV_GRP            0xE0
#define TWL4030_VPLL2_DEV_GRP           0x33
#define TWL4030_VPLL2_DEDICATED         0x36

#define SIL9022_RESET_GPIO 		97

#define t2_out(c, r, v) twl4030_i2c_write_u8(c, r, v)
#if 0
static void zoom2_lcd_tv_panel_init(void)
{
	unsigned char lcd_panel_reset_gpio;

	omap_cfg_reg(AF21_34XX_GPIO8);
	omap_cfg_reg(B23_34XX_GPIO167);
	omap_cfg_reg(AB1_34XX_McSPI1_CS2);
	omap_cfg_reg(A24_34XX_GPIO94);

	if (omap_rev() > OMAP3430_REV_ES3_0) {
		/* Production Zoom2 Board:
		 * GPIO-96 is the LCD_RESET_GPIO
		 */
		omap_cfg_reg(C25_34XX_GPIO96);
		lcd_panel_reset_gpio = 96;
	} else {
		/* Pilot Zoom2 board
		 * GPIO-55 is the LCD_RESET_GPIO
		 */
		omap_cfg_reg(T8_34XX_GPIO55);
		lcd_panel_reset_gpio = 55;
	}

	gpio_request(lcd_panel_reset_gpio, "lcd reset");
	gpio_request(LCD_PANEL_QVGA_GPIO, "lcd qvga");
	gpio_request(LCD_PANEL_ENABLE_GPIO, "lcd panel");
	gpio_request(LCD_PANEL_BACKLIGHT_GPIO, "lcd backlight");
	
	gpio_request( TV_PANEL_ENABLE_GPIO, "tv panel");

	gpio_direction_output(LCD_PANEL_QVGA_GPIO, 0);
	gpio_direction_output(lcd_panel_reset_gpio, 0);
	gpio_direction_output(LCD_PANEL_ENABLE_GPIO, 0);
	gpio_direction_output(LCD_PANEL_BACKLIGHT_GPIO, 0);

	gpio_direction_output(TV_PANEL_ENABLE_GPIO, 0);

	gpio_direction_output(LCD_PANEL_QVGA_GPIO, 1);
	gpio_direction_output(lcd_panel_reset_gpio, 1);
}

static int zoom2_panel_power_enable(int enable)
{
	twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,
				(enable) ? ENABLE_VPLL2_DEDICATED : 0,
				TWL4030_VPLL2_DEDICATED);
	twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,
				(enable) ? ENABLE_VPLL2_DEV_GRP : 0,
				TWL4030_VPLL2_DEV_GRP);
	return 0;
}
#endif

//ZEUS_LCD

#if 0
static struct omap_dss_device zoom2_lcd_device = {
	.name = "lcd",
	.driver_name = "zoom2_panel",
	.type = OMAP_DISPLAY_TYPE_DPI,
	.phy.dpi.data_lines = 24,
	.platform_enable = zoom2_panel_enable_lcd,
	.platform_disable = zoom2_panel_disable_lcd,
 };
#endif

#ifdef CONFIG_SIL9022
static void zoom2_hdmi_reset_enable(int level)
{
	/* Set GPIO_97 to high to pull SiI9022 HDMI transmitter out of reset
	* and low to disable it.
	*/
	gpio_request(SIL9022_RESET_GPIO, "hdmi reset");
	gpio_direction_output(SIL9022_RESET_GPIO, level);
}

static int zoom2_panel_enable_hdmi(struct omap_dss_device *dssdev)
{
	zoom2_panel_power_enable(1);
	zoom2_hdmi_reset_enable(1);

	return 0;
}

static void zoom2_panel_disable_hdmi(struct omap_dss_device *dssdev)
{
	zoom2_hdmi_reset_enable(0);
	zoom2_panel_power_enable(0);
}
#endif
//ZEUS_LCD


static int zeus_panel_enable_dvi(struct omap_dss_device *dssdev)
{
	if (lcd_enabled) {
		printk(KERN_ERR "cannot enable DVI, LCD is enabled\n");
		return -EINVAL;
	}

	dvi_enabled = 1;

	return 0;
}

static void zeus_panel_disable_dvi(struct omap_dss_device *dssdev)
{
	dvi_enabled = 0;
}

static int zeus_panel_enable_tv(struct omap_dss_device *dssdev)
{
	return 0;
}

static void zeus_panel_disable_tv(struct omap_dss_device *dssdev)
{
}

//ZEUS LCD

#define PM_RECEIVER                     TWL4030_MODULE_PM_RECEIVER

#define ENABLE_VAUX3_DEDICATED          0x01
#define ENABLE_VAUX3_DEV_GRP            0x20
#define TWL4030_VAUX3_DEV_GRP           0x1f
#define TWL4030_VAUX3_DEDICATED         0x22

#define ENABLE_VAUX4_DEDICATED          0x0c
#define ENABLE_VAUX4_DEV_GRP            0x20
#define TWL4030_VAUX4_DEV_GRP           0x23
#define TWL4030_VAUX4_DEDICATED         0x26

#define ENABLE_VPLL2_DEDICATED          0x05
#define ENABLE_VPLL2_DEV_GRP            0x20
#define TWL4030_VPLL2_DEV_GRP           0x33
#define TWL4030_VPLL2_DEDICATED         0x36

static int zeus_panel_power_enable(int enable)
{

//VAUX3
        twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,
                                (enable) ? ENABLE_VAUX3_DEDICATED : 0,
                                TWL4030_VAUX3_DEDICATED);
        twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,0x20, TWL4030_VAUX3_DEV_GRP);

//VAUX4
	twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,
                                (enable) ? ENABLE_VAUX4_DEDICATED : 0,
                                TWL4030_VAUX4_DEDICATED);
        twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,0x20, TWL4030_VAUX4_DEV_GRP);

//VPLL2
        twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,
                                (enable) ? ENABLE_VPLL2_DEDICATED : 0,
                                TWL4030_VPLL2_DEDICATED);
        twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,0x20, TWL4030_VPLL2_DEV_GRP);
        return 0;
}

static int zeus_panel_enable_lcd(struct omap_dss_device *dssdev)
{

        zeus_panel_power_enable(1);

        return 0;
}

static void zeus_panel_disable_lcd(struct omap_dss_device *dssdev)
{
        zeus_panel_power_enable(0);
}
static struct omap_dss_device zeus_lcd_device = {
	.name = "lcd",
//	.driver_name		= "sharp_ls_panel",
	.driver_name		= "panel-taal",
	.type			= OMAP_DISPLAY_TYPE_DSI,
//	.phy.dpi.data_lines	= 24,
	.reset_gpio		= 170, //sehun_fix 78,
	.phy.dsi 	=	{
		.clk_lane 		= 3,//sehun_fix
		.clk_pol 		= 0,
		.data1_lane 	= 1,//sehun_fix
		.data1_pol 	= 0,
		.data2_lane 	= 2,//sehun_fix
		.data2_pol 	= 0,
		.lp_clk_hz	 = 10000000, //LDI 42P
		.ddr_clk_hz 	= 210000000, //LDI 42P

		.ext_te 		= false,
		.ext_te_gpio	 = 151, //sehun_fix 86,
		},
	.platform_enable = zeus_panel_enable_lcd,
        .platform_disable = zeus_panel_disable_lcd,
};

//ZEUS LCD

static struct omap_dss_device zeus_dvi_device = {
	.name = "dvi",
	.driver_name = "generic_panel",
	.type = OMAP_DISPLAY_TYPE_DPI,
	.phy.dpi.data_lines = 24,
	.platform_enable = zeus_panel_enable_dvi,
	.platform_disable = zeus_panel_disable_dvi,
};

static struct omap_dss_device zeus_tv_device = {
	.name = "tv",
	.driver_name = "venc",
	.type = OMAP_DISPLAY_TYPE_VENC,
	.phy.venc.type = OMAP_DSS_VENC_TYPE_SVIDEO,
	.platform_enable = zeus_panel_enable_tv,
	.platform_disable = zeus_panel_disable_tv,
};


static struct omap_dss_device *zeus_dss_devices[] = {
	&zeus_lcd_device,
	//&zeus_dvi_device,
	//&zeus_tv_device,
};

static struct omap_dss_board_info zeus_dss_data = {
	.get_last_off_on_transaction_id = get_last_off_on_transaction_id,
	.num_devices = ARRAY_SIZE(zeus_dss_devices),
	.devices = zeus_dss_devices,
	.default_device = &zeus_lcd_device,
};

static struct platform_device zeus_dss_device = {
	.name          = "omapdss",
	.id            = -1,
	.dev            = {
		.platform_data = &zeus_dss_data,
	},
};

static struct regulator_consumer_supply zeus_vdda_dac_supply = {
	.supply		= "vdda_dac",
	.dev		= &zeus_dss_device.dev,
};

#ifdef CONFIG_FB_OMAP2
static struct resource zeus_vout_resource[3 - CONFIG_FB_OMAP2_NUM_FBS] = {
};
#else
static struct resource zeus_vout_resource[2] = {
};
#endif


#ifdef CONFIG_PM
struct vout_platform_data zeus_vout_data = {
	.set_min_bus_tput = omap_pm_set_min_bus_tput,
	.set_max_mpu_wakeup_lat =  omap_pm_set_max_mpu_wakeup_lat,
	.set_cpu_freq = omap_pm_cpu_set_freq,
};
#endif
static struct platform_device zeus_vout_device = {
	.name		= "omap_vout",
	.num_resources	= ARRAY_SIZE(zeus_vout_resource),
	.resource	= &zeus_vout_resource[0],
	.id		= -1,
#ifdef CONFIG_PM
	.dev		= {
		.platform_data = &zeus_vout_data,
	}
#else
	.dev		= {
		.platform_data = NULL,
	}
#endif
};

static struct gpio_switch_platform_data headset_switch_data = {
       .name = "h2w",
       .gpio =  OMAP_GPIO_DET_3_5, /* Omap3430 GPIO_27 For samsung zeus */
};

static struct platform_device headset_switch_device = {
       .name = "switch-gpio",
       .dev = {
	       .platform_data = &headset_switch_data,
        }
};

static struct platform_device *zeus_devices[] __initdata = {
	&zeus_smc91x_device,
	&zeus_dss_device,
	&zeus_vout_device,
	&headset_switch_device,			
#ifdef CONFIG_WL127X_RFKILL 
	&zoom2_wl127x_device,
#endif
	&zeus_power_key_device,
#ifdef CONFIG_INPUT_ZEUS_EAR_KEY
	&zeus_ear_key_device,
#endif
	&samsung_battery_device,
	&samsung_charger_device,
	&samsung_vibrator_device,
	&samsung_pl_sensor_power_device,
};

static inline void __init zeus_init_smc91x(void)
{
	int eth_cs;
	unsigned long cs_mem_base;
	int eth_gpio = 0;

	eth_cs =ZEUS_SMC91X_CS;

	if (gpmc_cs_request(eth_cs, SZ_16M, &cs_mem_base) < 0) {
		printk(KERN_ERR "Failed to request GPMC mem for smc91x\n");
		return;
	}

	zeus_smc91x_resources[0].start = cs_mem_base + 0x300;
	zeus_smc91x_resources[0].end = cs_mem_base + 0x30f;
	udelay(100);

	if (omap_rev() > OMAP3430_REV_ES1_0)
		eth_gpio = ZEUS_ETHR_GPIO_IRQ_SDPV2;
	else
		eth_gpio = ZEUS_ETHR_GPIO_IRQ_SDPV1;

	zeus_smc91x_resources[1].start = gpio_to_irq(eth_gpio);

	if (gpio_request(eth_gpio, "SMC91x irq") < 0) {
		printk(KERN_ERR "Failed to request GPIO%d for smc91x IRQ\n",
		       eth_gpio);
		return;
	}
	gpio_direction_input(eth_gpio);
}
static inline void __init zeus_init_power_key(void)
{
  
  zeus_power_key_resource.start = gpio_to_irq(OMAP_GPIO_KEY_PWRON);
  if(gpio_request(OMAP_GPIO_KEY_PWRON, "power_key_irq") < 0 ){
    printk(KERN_ERR"\n FAILED TO REQUEST GPIO %d for POWER KEY IRQ \n",OMAP_GPIO_KEY_PWRON);
    return;
  }
  gpio_direction_input(OMAP_GPIO_KEY_PWRON);

}

#ifdef CONFIG_INPUT_ZEUS_EAR_KEY
static inline void __init zeus_init_ear_key(void)
{
  zeus_ear_key_resource.start = gpio_to_irq(OMAP_GPIO_OPEN_EAR_KEY_INT);
  if(gpio_request(OMAP_GPIO_OPEN_EAR_KEY_INT, "ear_key_irq") < 0 ){
    printk(KERN_ERR"\n FAILED TO REQUEST GPIO %d for POWER KEY IRQ \n",OMAP_GPIO_OPEN_EAR_KEY_INT);
    return;
  }
  gpio_direction_input(OMAP_GPIO_OPEN_EAR_KEY_INT);

}
#endif
static inline void __init zeus_init_battery(void)
{
	samsung_charger_resources[0].start = IH_USBIC_BASE;
    
	samsung_charger_resources[1].start = IH_USBIC_BASE + 1;
    
	samsung_charger_resources[2].start = gpio_to_irq(OMAP_GPIO_CHG_ING_N);
	if (gpio_request(OMAP_GPIO_CHG_ING_N, "charge full irq") < 0) {
		printk(KERN_ERR "Failed to request GPIO%d for charge full IRQ\n",
		       OMAP_GPIO_CHG_ING_N);
		return;
	}
	omap_set_gpio_debounce_time( OMAP_GPIO_CHG_ING_N, 120 );
	omap_set_gpio_debounce( OMAP_GPIO_CHG_ING_N, true );
    
	samsung_charger_resources[3].start = OMAP_GPIO_CHG_EN;
	if (gpio_request(OMAP_GPIO_CHG_EN, "Charge enable gpio") < 0) {
		printk(KERN_ERR "Failed to request GPIO%d for charge enable gpio\n",
		       OMAP_GPIO_CHG_EN);
		return;
	}
}

static void __init omap_zeus_init_irq(void)
{

//	always_opp5 = 1; //Temporary hardcoding the OPP level to OPP5
	if(always_opp5) {
	printk("\n Option enabled to make always at OPP5\n");
        omap2_init_common_hw(hyb18m512160af6_sdrc_params, omap3_mpu_rate_table_opp5,
                             omap3_dsp_rate_table_opp5, omap3_l3_rate_table_opp5);	//Table which passes all the OPP as OPP5
	}
	else {
		omap2_init_common_hw(hyb18m512160af6_sdrc_params, omap3_mpu_rate_table,
			    omap3_dsp_rate_table_3440, omap3_l3_rate_table);
	}
	omap_init_irq();
	omap_gpio_init();
	zeus_init_smc91x();
	zeus_init_power_key();
#ifdef CONFIG_INPUT_ZEUS_EAR_KEY
	zeus_init_ear_key();
#endif
	zeus_init_battery();
}

static struct regulator_consumer_supply zeus_vmmc1_supply = {
	.supply		= "vmmc",
};
static struct regulator_consumer_supply zeus_vsim_supply = {
	.supply		= "vmmc_aux",
};

static struct regulator_consumer_supply zeus_vmmc2_supply = {
	.supply		= "vmmc",
};

static struct regulator_consumer_supply zeus_vaux1_supply = {
	.supply		= "vaux1",
};

/* VMMC1 for OMAP VDD_MMC1 (i/o) and MMC1 card */
static struct regulator_init_data zeus_vmmc1 = {
	.constraints = {
		.min_uV			= 1850000,
		.max_uV			= 3150000,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_VOLTAGE
					| REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vmmc1_supply,
};

//ZEUS_LCD
static struct omap_lcd_config zeus_lcd_config __initdata = {
        .ctrl_name      = "internal",
};
//ZEUS_LCD
static struct omap_uart_config zeus_uart_config __initdata = {
	.enabled_uarts	= ((1 << 0) | (1 << 1) | (1 << 2)),
};

static struct omap_board_config_kernel zeus_config[] __initdata = {
	{ OMAP_TAG_UART,	&zeus_uart_config },
	 { OMAP_TAG_LCD,         &zeus_lcd_config }, //ZEUS_LCD
};
/* VMMC2 for MMC2 card */

static struct regulator_init_data zeus_vmmc2 = {
	.constraints = {
		.min_uV			= 1850000,
		.max_uV			= 1850000,
		.apply_uV		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vmmc2_supply,
};

/* VSIM for OMAP VDD_MMC1A (i/o for DAT4..DAT7) */
static struct regulator_init_data zeus_vsim = {
	.constraints = {
		.min_uV			= 1800000,
		.max_uV			= 3000000,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_VOLTAGE
					| REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vsim_supply,
};

static struct regulator_init_data zeus_vdac = {
	.constraints = {
		.min_uV                 = 1800000,
		.max_uV                 = 1800000,
		.valid_modes_mask       = REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask         = REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vdda_dac_supply,
};

/* VAUX1 for PL_SENSOR */
static struct regulator_init_data zeus_aux1 = {
	.constraints = {
		.min_uV			= 3000000,
		.max_uV			= 3000000,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vaux1_supply,
};
static int zeus_batt_table[] = {
/* 0 C*/
30800, 29500, 28300, 27100,
26000, 24900, 23900, 22900, 22000, 21100, 20300, 19400, 18700, 17900,
17200, 16500, 15900, 15300, 14700, 14100, 13600, 13100, 12600, 12100,
11600, 11200, 10800, 10400, 10000, 9630,   9280,   8950,   8620,   8310,
8020,   7730,   7460,   7200,   6950,   6710,   6470,   6250,   6040,   5830,
5640,   5450,   5260,   5090,   4920,   4760,   4600,   4450,   4310,   4170,
4040,   3910,   3790,   3670,   3550
};
static struct twl4030_bci_platform_data zeus_bci_data = {
	.battery_tmp_tbl	= zeus_batt_table,
	.tblsize		= ARRAY_SIZE(zeus_batt_table),
	.twl4030_bci_charging_current	= 1100, /* 1.1A for Zoom2 */
};

static struct twl4030_hsmmc_info mmc[] __initdata = {
/*	{
		.mmc		= 1,
		.wires		= 4,
		.gpio_wp	= -EINVAL,
	},
	{
		.mmc		= 2,
		.wires		= 4,
		.gpio_wp	= -EINVAL,
	},
*/
	{
		.mmc		= 3,
		.wires		= 4,
		.gpio_wp	= -EINVAL,
	},
	{}      /* Terminator */
};



static int zeus_twl_gpio_setup(struct device *dev,
		unsigned gpio, unsigned ngpio)
{
	/* gpio + 0 is "mmc0_cd" (input/IRQ),
	 * gpio + 1 is "mmc1_cd" (input/IRQ)
	 */
	mmc[0].gpio_cd = 23;
//	mmc[1].gpio_cd = gpio + 1;
	twl4030_mmc_init(mmc);

	/* link regulators to MMC adapters ... we "know" the
	 * regulators will be set up only *after* we return.
	*/
	zeus_vmmc1_supply.dev = mmc[0].dev;
	zeus_vsim_supply.dev = mmc[0].dev;
	zeus_vmmc2_supply.dev = mmc[1].dev;

	return 0;
}
#if 0
static struct omap_lcd_config zoom2_lcd_config __initdata = {
        .ctrl_name      = "internal",
};

static struct omap_uart_config zoom2_uart_config __initdata = {
	.enabled_uarts	= ((1 << 0) | (1 << 1) | (1 << 2) | (1 << 3)),
};

static struct omap_board_config_kernel zoom2_config[] __initdata = {
	{ OMAP_TAG_UART,	&zoom2_uart_config },
        { OMAP_TAG_LCD,         &zoom2_lcd_config },
};
#endif
static int zoom2_batt_table[] = {
/* 0 C*/
30800, 29500, 28300, 27100,
26000, 24900, 23900, 22900, 22000, 21100, 20300, 19400, 18700, 17900,
17200, 16500, 15900, 15300, 14700, 14100, 13600, 13100, 12600, 12100,
11600, 11200, 10800, 10400, 10000, 9630,   9280,   8950,   8620,   8310,
8020,   7730,   7460,   7200,   6950,   6710,   6470,   6250,   6040,   5830,
5640,   5450,   5260,   5090,   4920,   4760,   4600,   4450,   4310,   4170,
4040,   3910,   3790,   3670,   3550
};

static struct twl4030_bci_platform_data zoom2_bci_data = {
	.battery_tmp_tbl	= zoom2_batt_table,
	.tblsize		= ARRAY_SIZE(zoom2_batt_table),
	.twl4030_bci_charging_current	= 1100, /* 1.1A for Zoom2 */
};

static struct twl4030_usb_data zoom2_usb_data = {
	.usb_mode	= T2_USB_MODE_ULPI,
};

static struct twl4030_gpio_platform_data zeus_gpio_data = {
	.gpio_base	= OMAP_MAX_GPIO_LINES,
	.irq_base	= TWL4030_GPIO_IRQ_BASE,
	.irq_end	= TWL4030_GPIO_IRQ_END,
	.setup		= zeus_twl_gpio_setup,
};

static struct twl4030_usb_data zeus_usb_data = {
	.usb_mode	= T2_USB_MODE_ULPI,
};

static struct twl4030_madc_platform_data zeus_madc_data = {
	.irq_line	= 1,
};

static struct twl4030_ins __initdata sleep_on_seq[] = {
#ifdef TWL4030_USING_BROADCAST_MSG
	{MSG_BROADCAST(DEV_GRP_NULL, RES_GRP_RC, RES_TYPE_ALL,0x0,RES_STATE_OFF), 2},
	{MSG_BROADCAST(DEV_GRP_NULL, RES_GRP_ALL, RES_TYPE_ALL,0x0,RES_STATE_SLEEP), 2},
	/* Turn OFF VDD1 */
	{MSG_SINGULAR(DEV_GRP_P1, 0xf, RES_STATE_OFF), 2},
	/* Turn OFF VDD2 */
	{MSG_SINGULAR(DEV_GRP_P1, 0x10, RES_STATE_OFF), 2},
	/* Turn OFF VPLL1 */
	{MSG_SINGULAR(DEV_GRP_P1, 0x7, RES_STATE_OFF), 2},        
#else
	/* Turn off HFCLKOUT */
	{MSG_SINGULAR(DEV_GRP_P1, 0x19, RES_STATE_OFF), 2},
	/* Turn OFF VDD1 */
	{MSG_SINGULAR(DEV_GRP_P1, 0xf, RES_STATE_OFF), 2},
	/* Turn OFF VDD2 */
	{MSG_SINGULAR(DEV_GRP_P1, 0x10, RES_STATE_OFF), 2},
	/* Turn OFF VPLL1 */
	{MSG_SINGULAR(DEV_GRP_P1, 0x7, RES_STATE_OFF), 2},
#endif
};

static struct twl4030_script sleep_on_script __initdata = {
	.script	= sleep_on_seq,
	.size	= ARRAY_SIZE(sleep_on_seq),
	.flags	= TRITON_SLEEP_SCRIPT,
};

static struct twl4030_ins wakeup_p12_seq[] __initdata = {
#ifdef TWL4030_USING_BROADCAST_MSG
	{MSG_BROADCAST(DEV_GRP_NULL, RES_GRP_RES, RES_TYPE_ALL,0x2,RES_STATE_ACTIVE), 2},
	{MSG_BROADCAST(DEV_GRP_NULL, RES_GRP_ALL, RES_TYPE_ALL,0x0,RES_STATE_ACTIVE), 2},
#else
	/* Turn on HFCLKOUT */
	{MSG_SINGULAR(DEV_GRP_P1, 0x19, RES_STATE_ACTIVE), 2},
	/* Turn ON VDD1 */
	{MSG_SINGULAR(DEV_GRP_P1, 0xf, RES_STATE_ACTIVE), 2},
	/* Turn ON VDD2 */
	{MSG_SINGULAR(DEV_GRP_P1, 0x10, RES_STATE_ACTIVE), 2},
	/* Turn ON VPLL1 */
	{MSG_SINGULAR(DEV_GRP_P1, 0x7, RES_STATE_ACTIVE), 2},
#endif
};

static struct twl4030_script wakeup_p12_script __initdata = {
	.script = wakeup_p12_seq,
	.size   = ARRAY_SIZE(wakeup_p12_seq),
	.flags  = TRITON_WAKEUP12_SCRIPT,
};
static struct twl4030_ins wakeup_p3_seq[] __initdata = {
#ifdef TWL4030_USING_BROADCAST_MSG
	{MSG_BROADCAST(DEV_GRP_NULL, RES_GRP_RC, RES_TYPE_ALL,0x0,RES_STATE_ACTIVE), 2},
#else
	{MSG_SINGULAR(DEV_GRP_P1, 0x19, RES_STATE_ACTIVE), 2},
#endif
};

static struct twl4030_script wakeup_p3_script __initdata = {
	.script = wakeup_p3_seq,
	.size   = ARRAY_SIZE(wakeup_p3_seq),
	.flags  = TRITON_WAKEUP3_SCRIPT,
};

static struct twl4030_ins wrst_seq[] __initdata = {
/*
 * Reset twl4030.
 * Reset VDD1 regulator.
 * Reset VDD2 regulator.
 * Reset VPLL1 regulator.
 * Enable sysclk output.
 * Reenable twl4030.
 */
	{MSG_SINGULAR(DEV_GRP_NULL, 0x1b, RES_STATE_OFF), 2},
	{MSG_SINGULAR(DEV_GRP_P1, 0xf, RES_STATE_WRST), 15},
	{MSG_SINGULAR(DEV_GRP_P1, 0x10, RES_STATE_WRST), 15},
	{MSG_SINGULAR(DEV_GRP_P1, 0x7, RES_STATE_WRST), 0x60},
	{MSG_SINGULAR(DEV_GRP_P1, 0x19, RES_STATE_ACTIVE), 2},
	{MSG_SINGULAR(DEV_GRP_NULL, 0x1b, RES_STATE_ACTIVE), 2},
};
static struct twl4030_script wrst_script __initdata = {
	.script = wrst_seq,
	.size   = ARRAY_SIZE(wrst_seq),
	.flags  = TRITON_WRST_SCRIPT,
};

static struct twl4030_script *twl4030_scripts[] __initdata = {
	&sleep_on_script,
	&wakeup_p12_script,
	&wakeup_p3_script,
	&wrst_script,
};

static struct twl4030_resconfig twl4030_rconfig[] = {
	{ .resource = RES_HFCLKOUT, .devgroup = DEV_GRP_P3, .type = -1,
		.type2 = -1 },
#ifdef TWL4030_USING_BROADCAST_MSG
	{ .resource = RES_CLKEN, .devgroup = DEV_GRP_P3, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VAUX1, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VAUX2, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VAUX3, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VAUX4, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VMMC1, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VMMC2, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VPLL2, .devgroup = DEV_GRP_P1, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VDAC, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VUSB_1V5, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VUSB_1V8, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VUSB_3V1, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VINTANA1, .devgroup = DEV_GRP_P1, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VINTANA2, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VINTDIG, .devgroup = DEV_GRP_P1, .type = -1,
		.type2 = -1 },
#endif
	{ .resource = RES_VDD1, .devgroup = DEV_GRP_P1, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VDD2, .devgroup = DEV_GRP_P1, .type = -1,
		.type2 = -1 },
	{ 0, 0},
};

static struct twl4030_power_data zeus_t2scripts_data __initdata = {
	.scripts	= twl4030_scripts,
	.size		= ARRAY_SIZE(twl4030_scripts),
	.resource_config = twl4030_rconfig,
};

/* VAUX3 for LCD board */
static struct regulator_init_data zeus_vaux3 = {
	.constraints = {
		.min_uV			= 2800000,
		.max_uV			= 2800000,
		.apply_uV		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
};

/* VPLL2 for digital video outputs */
static struct regulator_consumer_supply zeus_vpll2_supplies[] = {

	{
		.supply		= "vdds_dsi",
		.dev		= &zeus_dss_device.dev,
	}
};

static struct regulator_init_data zeus_vpll2 = {
	.constraints = {
		.name			= "vdds_dsi",
		.min_uV			= 1800000,
		.max_uV			= 1800000,
		.apply_uV		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies	= ARRAY_SIZE(zeus_vpll2_supplies),
	.consumer_supplies	= &zeus_vpll2_supplies,
};



static struct twl4030_platform_data zeus_twldata = {
	.irq_base	= TWL4030_IRQ_BASE,
	.irq_end	= TWL4030_IRQ_END,

	/* platform_data for children goes here */
	.bci		= &zeus_bci_data,
	.gpio		= &zeus_gpio_data,
	.madc		= &zeus_madc_data,
	.keypad		= &zeus_kp_data,
	.power		= &zeus_t2scripts_data,
	.usb		= &zeus_usb_data,
	.vaux3		= &zeus_vaux3,
	.vmmc1		= &zeus_vmmc1,
	.vmmc2		= &zeus_vmmc2,
	.vsim		= &zeus_vsim,
	.vdac		= &zeus_vdac,
	.vpll2		= &zeus_vpll2,
	.vaux1		= &zeus_aux1,

};


static struct i2c_board_info __initdata zeus_i2c_bus1_info[] = {
	{
		I2C_BOARD_INFO("twl4030", 0x48),
		.flags = I2C_CLIENT_WAKE,
		.irq = INT_34XX_SYS_NIRQ,
		.platform_data = &zeus_twldata,
	},
};
static struct i2c_board_info __initdata zeus_i2c_boardinfo1[] = {
	{
		I2C_BOARD_INFO("microusbic", 0x25),

	},
	{
		I2C_BOARD_INFO("max9877", 0x4d),

	},

	{
		I2C_BOARD_INFO(CE147_DRIVER_NAME, CE147_I2C_ADDR),
		.platform_data = &zeus_ce147_platform_data,
	},
	{
		I2C_BOARD_INFO("cam_pmic", CAM_PMIC_I2C_ADDR),		
	},
	{
		I2C_BOARD_INFO("secFuelgaugeDev", 0x36),		
	},
	{
		I2C_BOARD_INFO("PL_driver", 0x44),
	},
	{
		I2C_BOARD_INFO("kxsd9", 0x18),
	},
	{
		I2C_BOARD_INFO("ak8973b", 0x1c),
	},
	{
		I2C_BOARD_INFO("ts06", 0xd2),
	},
};

static void synaptics_dev_init(void)
{

#if TI_DEFAULT_MUX_CONFIG
	/* Set the ts_gpio pin mux */
        omap_cfg_reg(AF5_34XX_GPIO142);
#endif //TI_DEFAULT_MUX_CONFIG

	if (gpio_request(OMAP_SYNAPTICS_GPIO, "touch") < 0) {
		printk(KERN_ERR "can't get synaptics pen down GPIO\n");
		return;
	}
	gpio_direction_input(OMAP_SYNAPTICS_GPIO);
//	omap_set_gpio_debounce(OMAP_SYNAPTICS_GPIO, 1);
//	omap_set_gpio_debounce_time(OMAP_SYNAPTICS_GPIO, 0xa);
    omap_set_gpio_debounce(OMAP_SYNAPTICS_GPIO, 0);  //  added this to remove the debouncing feature
        //omap_set_gpio_debounce(OMAP_SYNAPTICS_GPIO, 1);
        //omap_set_gpio_debounce_time(OMAP_SYNAPTICS_GPIO, 0xa);
}

static int synaptics_power(int power_state)
{
	int ret  = 0;
        if(power_state)
        {
                if (ret != twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,0x09, TWL4030_VAUX2_DEDICATED))
                        return -EIO;
                if (ret != twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,0x20, TWL4030_VAUX2_DEV_GRP))
                        return -EIO;
        }
        else
        {
                if (ret != twl4030_i2c_write_u8(TWL4030_MODULE_PM_RECEIVER,0x00, TWL4030_VAUX2_DEDICATED))
                        return -EIO;
     }
	return 0;
}



static struct synaptics_i2c_rmi_platform_data synaptics_platform_data[] = {
	{
		.version	= 0x0,
		.power		= &synaptics_power,
		.flags		= SYNAPTICS_SWAP_XY,
	}
};

// [[ ryun 20091125 for atmel touch
static struct i2c_board_info __initdata zeus_i2c_boardinfo_4[] = {           // for tatmel
        {
                I2C_BOARD_INFO("tsp_driver",  0x4A),	// 10010(A1)(A0)  A1=PD0, A0=M(0=12bit, 1=8bit)
                .type = "tsp_driver",
//                .platform_data = &tsc2007_info,
        },
};
// ]] ryun 20091125 for atmel touch

static void microusbic_dev_init(void)        
{

#if TI_DEFAULT_MUX_CONFIG
/* Set the ts_gpio pin mux */
//	omap_cfg_reg(AG25_34XX_GPIO10);
#endif //TI_DEFAULT_MUX_CONFIG

	if (omap_request_gpio(OMAP_MICROUSBSW_GPIO) < 0) {
		printk(KERN_ERR " GFree can't get microusb pen down GPIO\n");
		return;
	}
	omap_set_gpio_direction(OMAP_MICROUSBSW_GPIO, 1);   

}
static struct i2c_board_info __initdata zeus_i2c_boardinfo_3[] = {           //Added for i2c3 register-CY8
        {
                I2C_BOARD_INFO(SYNAPTICS_I2C_RMI_NAME,  SYNAPTICS_I2C_ADDR),
                .irq = 0,
                .platform_data = &synaptics_platform_data,
        },
};
static int __init omapzeus_i2c_init(void)
{
	/* i2c1 for PMIC only */
	omap_register_i2c_bus(1, 100, zeus_i2c_bus1_info,
			ARRAY_SIZE(zeus_i2c_bus1_info));
	/* i2c2 on camera connector (for sensor control) and optional isp1301 */
//	omap_register_i2c_bus(2, 400, NULL, 0);         
	omap_register_i2c_bus(2, 400, zeus_i2c_boardinfo1,ARRAY_SIZE(zeus_i2c_boardinfo1));
	/* i2c3 on touchscreen */
	/*
	zeus_i2c_boardinfo_3[0].irq = OMAP_GPIO_IRQ(OMAP_SYNAPTICS_GPIO);   //Added to set GPIO Interrupt as irq-CY8
    	omap_register_i2c_bus(3, 100, zeus_i2c_boardinfo_3,ARRAY_SIZE(zeus_i2c_boardinfo_3));
    */
    	/* ryun for atmel */
  	zeus_i2c_boardinfo_4[0].irq = OMAP_GPIO_IRQ(OMAP_ATMEL_GPIO);   //Added to set GPIO Interrupt as irq-CY8
  	omap_register_i2c_bus(3, 400, zeus_i2c_boardinfo_4,ARRAY_SIZE(zeus_i2c_boardinfo_4));

	return 0;
}

static void config_wlan_gpio(void)
{
	int ret = 0;	

#if TI_DEFAULT_MUX_CONFIG
	/* WLAN PW_EN and IRQ */
	omap_cfg_reg(AH14_34XX_GPIO21_IN);
	omap_cfg_reg(T21_34XX_GPIO160_OUT);
#endif //TI_DEFAULT_MUX_CONFIG

	ret = gpio_request(WL127X_WLAN_IRQ_GPIO, "wifi_irq");
	if (ret < 0) {
		printk(KERN_ERR "%s: can't reserve GPIO: %d\n", __func__,
			WL127X_WLAN_IRQ_GPIO);
		return;
	}
	ret = gpio_request(WL127X_WLAN_EN_GPIO, "wifi_pmena");
	if (ret < 0) {
		printk(KERN_ERR "%s: can't reserve GPIO: %d\n", __func__,
			WL127X_WLAN_EN_GPIO);
		gpio_free(WL127X_WLAN_EN_GPIO);
		return;
	}
	gpio_direction_input(WL127X_WLAN_IRQ_GPIO);
	gpio_direction_output(WL127X_WLAN_EN_GPIO, 0);

#ifdef __TRISCOPE__ 
	gpio_set_value(WL127X_WLAN_EN_GPIO,1); 
#endif
}

static void enable_board_wakeup_source(void)
{

#if TI_DEFAULT_MUX_CONFIG
	omap_cfg_reg(AF26_34XX_SYS_NIRQ);
#endif //TI_DEFAULT_MUX_CONFIG

}

static void config_hdmi_gpio(void)
{

#if TI_DEFAULT_MUX_CONFIG
	/* HDMI_RESET uses CAM_PCLK mode 4*/
	omap_cfg_reg(C27_34XX_CAM_PCLK);
#endif //TI_DEFAULT_MUX_CONFIG

}




static void __init zeus_lcd__panel_init(void)
{
	int ret=0;

#if TI_DEFAULT_MUX_CONFIG
	omap_cfg_reg(J25_34XX_MLCD_RST);
	omap_cfg_reg(R21_34XX_IMAGE_RESET);
#endif // TI_DEFAULT_MUX_CONFIG

#if (CONFIG_ZEUS_REV < CONFIG_ZEUS_REV02_N01)

#if TI_DEFAULT_MUX_CONFIG
	omap_cfg_reg(AD1_34XX_MLCD_ON);
#endif // TI_DEFAULT_MUX_CONFIG

#endif

#if TI_DEFAULT_MUX_CONFIG
        omap_cfg_reg(AC1_34XX_IMAGE_POWER_EN1);
        omap_cfg_reg(U21_34XX_IMAGE_POWER_EN2);
        omap_cfg_reg(Y4_34XX_GPIO181);
        omap_cfg_reg(AE5_34XX_GPIO143);
	omap_cfg_reg(K26_3430_LCD_ID_EN);
	omap_cfg_reg(AG17_3430_LCD_REG_RST);
#endif // TI_DEFAULT_MUX_CONFIG

printk("\n zeus_lcd__panel_init");
	ret = gpio_request(OMAP_GPIO_MLCD_RST, "MLCD_RST");
	if (ret) {
		printk(KERN_ERR "failed to get LCD reset GPIO\n");
		goto err0;
	}


	ret = gpio_request(OMAP3430_GPIO_TEAR, "TEAR_LCD");
	if (ret) {
		printk(KERN_ERR "failed to get TEAR_LCD\n");
		goto err0;
	}
	
        gpio_direction_output(OMAP_GPIO_MLCD_RST,1 );
	 gpio_direction_input(OMAP3430_GPIO_TEAR);

err0:
	return;
	
}

static void config_mux_mcbsp3(void)
{

#if TI_DEFAULT_MUX_CONFIG
	/*Mux setting for GPIO164 McBSP3*/
//	omap_cfg_reg(H19_34XX_GPIO164_OUT);
#endif // TI_DEFAULT_MUX_CONFIG
}

static int __init wl127x_vio_leakage_fix(void)
{
	int ret = 0;

#if TI_DEFAULT_MUX_CONFIG
	omap_cfg_reg(L8_34XX_GPIO63_OUT);
#endif // TI_DEFAULT_MUX_CONFIG

	ret = gpio_request(WL127X_BTEN_GPIO, "wl127x_bten");
	if (ret < 0) {
		printk(KERN_ERR "wl127x_bten gpio_%d request fail",
						WL127X_BTEN_GPIO);
		goto fail;
	}

	gpio_direction_output(WL127X_BTEN_GPIO, 1);
	mdelay(10);
	gpio_direction_output(WL127X_BTEN_GPIO, 0);
	udelay(64);

	gpio_free(WL127X_BTEN_GPIO);

fail:
	return ret;
}

static void mod_clock_correction(void)
{
    cm_write_mod_reg(0x00,OMAP3430ES2_SGX_MOD,CM_CLKSEL);
    cm_write_mod_reg(0x04,OMAP3430_CAM_MOD,CM_CLKSEL);

}

static void config_mux_mcbsp2(void)
{

#if TI_DEFAULT_MUX_CONFIG
         omap_cfg_reg(P21_OMAP34XX_MCBSP2_FSX);
         omap_cfg_reg(N21_OMAP34XX_MCBSP2_CLKX);
        omap_cfg_reg(R21_OMAP34XX_MCBSP2_DR);
        omap_cfg_reg(M21_OMAP34XX_MCBSP2_DX);
#endif // TI_DEFAULT_MUX_CONFIG

}

int config_twl4030_resource_remap( void )
{
    int ret = 0;
    
	twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, CLEAR_REMAP, TWL4030_VDD1_REMAP );
	twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, CLEAR_REMAP, TWL4030_VDD2_REMAP );
	twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, CLEAR_REMAP, TWL4030_VPLL1_REMAP );
	twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, CLEAR_REMAP, TWL4030_VPLL2_REMAP );
	twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, CLEAR_REMAP, TWL4030_HFCLKOUT_REMAP );

    // [ - In order to prevent damage to the PMIC(TWL4030 or 5030), 
    //     VINTANA1 should maintain active state even though the system is in offmode.
	twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, 0xE, TWL4030_VINTANA1_REMAP );
    // ]

    return ret;
}

#define POWERUP_REASON "androidboot.mode"
int get_powerup_reason(char *str)
{
	extern char *saved_command_line;
	char *next, *start = NULL;
	int i;

	i = strlen(POWERUP_REASON);
	next = saved_command_line;
    
	while ((next = strchr(next, 'a')) != NULL) {
		if (!strncmp(next, POWERUP_REASON, i)) {
			start = next;
			break;
		} else {
			next++;
		}
	}
	if (!start)
		return -EPERM;
	i = 0;
	start = strchr(start, '=') + 1;
	while (*start != ' ') {
		str[i++] = *start++;
		if (i > 14) {
			printk(KERN_INFO "Invalid Powerup reason\n");
			return -EPERM;
		}
	}
	str[i] = '\0';
	return 0;
}


static void __init omap_zeus_init(void)
{

 	  int r;
	printk("\n zeus init");

#if TI_DEFAULT_MUX_CONFIG
#else
    // Mux Conf.
    if( omap_padconf_init() ){
        printk( "zeus pad conf. fail!!!!\n" );
    }
    printk("Mux Setting Done\n");

    if( omap_gpio_out_init() ){
        printk( "zeus gpio ouput set fail!!!!\n" );
    }
    printk("Gpio Output Setting Done");
#endif // TI_DEFAULT_MUX_CONFIG

	set_wakeup_gpio();

    get_powerup_reason(str_powerup_reason);
    printk( "\n\n <Powerup Reason : %s>\n\n", str_powerup_reason);

	

    omapzeus_i2c_init();
    config_mux_mcbsp2();
    wl127x_vio_leakage_fix();
    platform_add_devices(zeus_devices, ARRAY_SIZE(zeus_devices));

// For Regulator Framework [
	zeus_vaux1_supply.dev = &samsung_pl_sensor_power_device.dev;
// ]

    zeus_usb_data.batt_dev = &samsung_battery_device.dev;

    omap_board_config = zeus_config;
    omap_board_config_size = ARRAY_SIZE(zeus_config);
    spi_register_board_info(zeus_spi_board_info,
    ARRAY_SIZE(zeus_spi_board_info));
//	synaptics_dev_init();	// ryun 20091125 
    microusbic_dev_init();
    //sdp3430_flash_init();
    msecure_init();
    omap_serial_init();
    usb_musb_init();
    usb_ehci_init();
    config_wlan_gpio(); 
    //Configuration for Power ON switch - output high

#if TI_DEFAULT_MUX_CONFIG
    omap_cfg_reg(AA10_3430_GPIO_25);
#endif // TI_DEFAULT_MUX_CONFIG

    config_wlan_gpio();
    config_mux_mcbsp3();

    config_twl4030_resource_remap();

#if TI_DEFAULT_MUX_CONFIG
    omap_cfg_reg(Y8_34XX_UART1_RX);
    omap_cfg_reg(AA11_3430_MMC_DT);

    omap_cfg_reg(AD25_34XX_UART2_RX);
    omap_cfg_reg(AA25_34XX_UART2_TX);
    omap_cfg_reg(AB25_34XX_UART2_RTS);
    omap_cfg_reg(AB26_34XX_UART2_CTS);
#endif // TI_DEFAULT_MUX_CONFIG

    enable_gpio    = 4;

    r = gpio_request(enable_gpio, "LCD reset");
    if (r) {
        printk(KERN_ERR "failed to get LCD reset GPIO\n");
        //goto err0;
        return;
    }
    gpio_direction_output(enable_gpio, 1);
    //		gpio_direction_dataout(enable_gpio,0);



    zeus_lcd__panel_init();
    enable_board_wakeup_source();

    mod_clock_correction();
}

static void __init omap_zeus_map_io(void)
{
	omap2_set_globals_343x();
	omap2_map_common_io();
}

MACHINE_START(ZEUS, "Ticker Samsung board")
	/* Maintainer: Syed Khasim - Texas Instruments Inc */
	.phys_io	= 0x48000000,
	.io_pg_offst	= ((0xd8000000) >> 18) & 0xfffc,
	.boot_params	= 0x80000100,
	.map_io		= omap_zeus_map_io,
	.init_irq	= omap_zeus_init_irq,
	.init_machine	= omap_zeus_init,
	.timer		= &omap_timer,
	MACHINE_END
