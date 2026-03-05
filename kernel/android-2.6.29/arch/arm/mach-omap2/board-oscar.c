/*
 * linux/arch/arm/mach-omap2/board-oscar.c
 *
 * Copyright (C) 2008 Texas Instruments Inc.
 * Vikram Pandita <vikram.pandita@ti.com>
 *
 * Modified from mach-omap2/board-OSCAR.c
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
#include <mach/board-oscar.h>
#include <mach/oscar.h>
#include <mach/omap-pm.h>
#include <linux/interrupt.h>
#include <mach/control.h>
#include <mach/clock.h>
#if CONFIG_OSCAR_REV < CONFIG_OSCAR_REV00
#include <linux/i2c/tsc2007.h>	// ryun 20091120
#endif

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


//#define __TEST__

//extern void zoom2_cam_init(void);

#ifdef CONFIG_PM
#include <../drivers/media/video/omap/omap_voutdef.h>
#endif

#define ZEUS_CAM
#ifdef ZEUS_CAM
/* include files for cam pmic (power) and cam sensor */
#include "../../../drivers/media/video/cam_pmic.h"
#if CONFIG_VIDEO_CAM_ISX006
	#include "../../../drivers/media/video/isx006.h"
	struct isx006_platform_data main_camera_platform_data;
#else
	#include "../../../drivers/media/video/ce147.h"
	struct ce147_platform_data main_camera_platform_data;
#endif // CONFIG_VIDEO_CAM_ISX006
#include "../../../drivers/media/video/s5ka3dfx.h"
struct s5ka3dfx_platform_data vt_camera_platform_data;
#endif
#ifdef CONFIG_SEC_LOG_BUF
struct device *sec_class;
EXPORT_SYMBOL(sec_class);
struct device *sec_log_dev;
EXPORT_SYMBOL(sec_log_dev);
#endif
u32 hw_revision;
EXPORT_SYMBOL(hw_revision);

void (*sec_set_param_value)(int idx, void *value);
EXPORT_SYMBOL(sec_set_param_value);

void (*sec_get_param_value)(int idx, void *value);
EXPORT_SYMBOL(sec_get_param_value);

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
#else
#define TWL4030_USING_BROADCAST_MSG 
#endif

#ifdef CONFIG_WL127X_RFKILL
#include <linux/wl127x-rfkill.h>
#endif

#if CONFIG_OSCAR_REV < CONFIG_OSCAR_REV00
#if CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02
#define OMAP_TSC2007_INT_GPIO		142	// ryun 20091120
#else
#define OMAP_TSC2007_INT_GPIO		164	// ryun 20091120
#endif
#define OMAP_TSC2007_EN_GPIO		37	// ryun 20091120
#endif

#define ZEUS_TS_GPIO_IRQ_SDPV1	3
#define CONFIG_DISABLE_HFCLK 1
#define ENABLE_VAUX3_DEDICATED  0x03
#define ENABLE_VAUX3_DEV_GRP  	0x20
#define  ZEUS_ETHR_GPIO_IRQ_SDPV1 29
#define	 ZEUS_ETHR_GPIO_IRQ_SDPV2 6
#define ZEUS_SMC91X_CS		3	
#define ZEUS_TS_GPIO_IRQ_SDPV2	2

#define ZEUS_ETHR_START		DEBUG_BASE
#define WL127X_BTEN_GPIO 		63	 //by_eunji_63   to 155
#define WL127X_WLAN_EN_GPIO	59	 //Eugene changed 160 to 59

#define WL127X_WLAN_IRQ_GPIO  21

extern int always_opp5;
#define TWL4030_VPLL1_REMAP             0x31
#define TWL4030_VPLL2_REMAP             0x35
#define TWL4030_VINTANA1_REMAP          0x41
#define TWL4030_VDD1_REMAP              0x57
#define TWL4030_VDD2_REMAP              0x65
#define TWL4030_HFCLKOUT_REMAP          0x8D
#define CLEAR_REMAP                     0x0

#define TWL4030_MSECURE_GPIO 22
#define OMAP_MICROUSBSW_GPIO		10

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

#if (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02)
static int zeus_twl4030_keymap[] = {
	KEY(0, 1, KEY_VOLUMEUP),
	KEY(1, 0, KEY_BACK),
	KEY(1, 1, KEY_CAMERA),
	KEY(1, 2, KEY_SEARCH),
	KEY(2, 0, KEY_VOLUMEDOWN),
	KEY(2, 1, KEY_HOME),
	KEY(2, 2, KEY_MENU),
	0
};
#elif (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV00)
static int zeus_twl4030_keymap[] = {
	KEY(0, 1, KEY_MENU),
	KEY(0, 2, KEY_HOME),
	KEY(0, 3, KEY_SEARCH),
	KEY(1, 0, KEY_ZOOM),
	KEY(1, 1, KEY_CAMERA),
	KEY(1, 2, KEY_BACK),
	KEY(1, 3, KEY_OK),
	KEY(2, 1, KEY_VOLUMEUP),
	KEY(2, 2, KEY_VOLUMEDOWN),
	0
};
#endif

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

static int samsung_charger_config_data[] = {
	// [ CHECK VF USING ADC ]
	/*   1. ENABLE  (true, flase) */ 
	false,

	/*   2. ADCPORT (ADCPORT NUM) */
	1,

	
	// [ SUPPORT CHG_ING IRQ FOR CHECKING FULL ]
	/*   1. ENABLE  (true, flase) */
	true,
};

static int samsung_battery_config_data[] = {
	// [ SUPPORT MONITORING CHARGE CURRENT FOR CHECKING FULL ]
	/*   1. ENABLE  (true, flase) */
	false,
	/*   2. ADCPORT (ADCPORT NUM) */
	4,

	
	// [ SUPPORT MONITORING TEMPERATURE OF THE SYSTEM FOR BLOCKING CHARGE ]
	/*   1. ENABLE  (true, flase) */
	true,
	
	/*   2. ADCPORT (ADCPORT NUM) */
	5,
};

static struct platform_device samsung_charger_device = {
	.name           = "secChargerDev",
	.id             = -1,
	.num_resources  = ARRAY_SIZE(samsung_charger_resources), 
	.resource       = samsung_charger_resources,

	.dev = {
		.platform_data = &samsung_charger_config_data,
	}
};

static struct platform_device samsung_battery_device = {
	.name           = "secBattMonitor",
	.id             = -1,
	.num_resources  = 0, 
	.dev = {
		.platform_data = &samsung_battery_config_data,
	}
};

static struct platform_device samsung_virtual_rtc_device = {
    .name           = "virtual_rtc",
    .id             = -1,
};
 
// cdy_100111 add vibrator device 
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
//	if (omap_type() == OMAP2_DEVICE_TYPE_GP &&
//			omap_rev() < OMAP3430_REV_ES2_0) {
	if (omap_type() == OMAP2_DEVICE_TYPE_GP){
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

//+CMMB Innofidei Mason 2009.12.09
static struct omap2_mcspi_device_config oscar_cmmb_mcspi_config = {
	.turbo_mode			= 0,
	.single_channel		= 1,  /* 0: slave, 1: master */
};
//-CMMB Innofidei Mason 2009.12.09

//ZEUS_LCD
static struct spi_board_info zeus_spi_board_info[] __initdata = {
	//ZEUS LCD
#ifdef CONFIG_PANEL_AMS353 
		[0] = {
		.modalias		= "ams353_disp_spi",
		.bus_num		= 1,
		.chip_select		= 0,
		.max_speed_hz		= 375000,
		.controller_data 	= &zeus_lcd_mcspi_config,
	},//AMS353 LCD
#elif defined(CONFIG_PANEL_TL2796)
		[0] = {
		.modalias		= "tl2796_disp_spi",
		.bus_num		= 1,
		.chip_select		= 0,
		.max_speed_hz		= 375000,
		.controller_data 	= &zeus_lcd_mcspi_config,
	},//ZEUS LCD
#endif
	//+CMMB Innofidei Mason 2009.12.09
		[1] = {
		.modalias		= "inno-spi",
		.bus_num		= 2,
		.chip_select		= 0,
		.max_speed_hz		= 7*1000*1000,		//the actual freq should be 6MHZ
		.controller_data 	= &oscar_cmmb_mcspi_config,
	},
	//-CMMB Innofidei Mason 2009.12.09
		
};


//ZEUS_LCD



#ifdef CONFIG_PANEL_AMS353
static struct omap_dss_device zeus_lcd_device = {
	.name = "lcd",
	.driver_name = "ams353_panel",
	.type = OMAP_DISPLAY_TYPE_DPI,
	.phy.dpi.data_lines = 24,
	.platform_enable = NULL,
	.platform_disable = NULL,
};
#elif defined(CONFIG_PANEL_TL2796)
static struct omap_dss_device zeus_lcd_device = {
	.name = "lcd",
	.driver_name = "tl2796_panel",
	.type = OMAP_DISPLAY_TYPE_DPI,
	.phy.dpi.data_lines = 24,
	.platform_enable = NULL,
	.platform_disable = NULL,
};
#endif
//ZEUS LCD

static struct omap_dss_device *zeus_dss_devices[] = {
	&zeus_lcd_device,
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
	.set_vdd1_opp = omap_pm_set_min_mpu_freq,
	.set_cpu_freq = omap_pm_cpu_set_freq,
};
#endif
static struct platform_device zeus_vout_device = {
	.name		= "omap_vout",
	.num_resources  = 1, /* ARRAY_SIZE(zeus_vout_resource) */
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
	&samsung_vibrator_device,   // cdy_100111 add vibrator device
	&samsung_pl_sensor_power_device,
#ifdef CONFIG_RTC_DRV_VIRTUAL
	&samsung_virtual_rtc_device,
#endif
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
  zeus_ear_key_resource.start = gpio_to_irq(OMAP_GPIO_EAR_KEY);
  if(gpio_request(OMAP_GPIO_EAR_KEY, "ear_key_irq") < 0 ){
    printk(KERN_ERR"\n FAILED TO REQUEST GPIO %d for POWER KEY IRQ \n",OMAP_GPIO_EAR_KEY);
    return;
  }
  gpio_direction_input(OMAP_GPIO_EAR_KEY);

}
#endif
static inline void __init zeus_init_battery(void)
{
	samsung_charger_resources[0].start = IH_USBIC_BASE;
    
	samsung_charger_resources[1].start = IH_USBIC_BASE + 1;
    
	samsung_charger_resources[2].start = gpio_to_irq(OMAP_GPIO_CHG_ING_N);
	samsung_charger_resources[3].start = gpio_to_irq(OMAP_GPIO_CHG_EN);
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




static struct regulator_consumer_supply zeus_vdda_dac_supply = {
	.supply		= "vdda_dac",
	.dev		= &zeus_dss_device.dev,
};

static struct regulator_consumer_supply zeus_vmmc1_supply = {
	.supply		= "vmmc",
};

static struct regulator_consumer_supply zeus_vmmc2_supply = {
	.supply		= "vmmc2",
};

static struct regulator_consumer_supply zeus_vaux1_supply = {
	.supply		= "vaux1",
};


#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02)
static struct regulator_consumer_supply zeus_vaux2_supply = {
	.supply		= "vaux2",
};

static struct regulator_consumer_supply zeus_vaux3_supply = {
	.supply		= "vaux3",
};
#else
static struct regulator_consumer_supply zeus_vaux3_supply = {
	.supply		= "vaux3",
};

static struct regulator_consumer_supply zeus_vaux4_supply = {
	.supply		= "vaux4",
};
#endif


static struct regulator_consumer_supply zeus_vpll2_supply = {
	.supply		= "vpll2",
};

static struct regulator_consumer_supply zeus_vsim_supply = {
	.supply		= "vmmc_aux",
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
#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV00)
		.min_uV			= 3000000,
		.max_uV			= 3000000,
#else
		.min_uV			= 1850000,
		.max_uV			= 1850000,
#endif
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

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02)
/* VAUX3 for LCD */
static struct regulator_init_data zeus_aux2 = {
	.constraints = {
		.min_uV			= 1800000,
		.max_uV			= 1800000,
		.boot_on		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vaux2_supply,
};

/* VAUX4 for LCD */
static struct regulator_init_data zeus_aux3 = {
	.constraints = {
		.min_uV			= 2800000,
		.max_uV			= 2800000,
		.boot_on		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		=  REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vaux3_supply,
};
#else
/* VAUX3 for LCD */
static struct regulator_init_data zeus_aux3 = {
	.constraints = {
		.min_uV			= 1800000,
		.max_uV			= 1800000,
		.boot_on		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vaux3_supply,
};

/* VAUX4 for LCD */
static struct regulator_init_data zeus_aux4 = {
	.constraints = {
		.min_uV			= 2800000,
		.max_uV			= 2800000,
		.boot_on		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		=  REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vaux4_supply,
};
#endif
/* VPLL2 for LCD */
static struct regulator_init_data zeus_vpll2 = {
	.constraints = {
		.min_uV			= 1800000,
		.max_uV			= 1800000,
		.boot_on		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vpll2_supply,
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
	{
		.mmc		= 1,
		.wires		= 4,
		.gpio_wp	= -EINVAL,
	},
#ifdef CONFIG_OMAP_HS_MMC2     //added
	{
		.mmc		= 2,
		.wires		= 4,
		.gpio_wp	= -EINVAL,
	},
#endif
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
	mmc[0].gpio_cd = OMAP_GPIO_TF_DETECT;
//	mmc[1].gpio_cd = gpio + 1;
	twl4030_mmc_init(mmc);

	/* link regulators to MMC adapters ... we "know" the
	 * regulators will be set up only *after* we return.
	*/
	zeus_vmmc1_supply.dev = mmc[0].dev;
	zeus_vsim_supply.dev = mmc[0].dev;
#if !defined(CONFIG_MACH_OSCAR) || (CONFIG_OSCAR_REV < CONFIG_OSCAR_REV00)
	zeus_vmmc2_supply.dev = mmc[1].dev;
#endif
	return 0;
}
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
#ifdef NOT_SUPPORT_HW_RESET_DURING_SLEEP
	{MSG_SINGULAR(DEV_GRP_NULL, 0x1b, RES_STATE_OFF), 2},
	{MSG_SINGULAR(DEV_GRP_P1, 0xf, RES_STATE_WRST), 15},
	{MSG_SINGULAR(DEV_GRP_P1, 0x10, RES_STATE_WRST), 15},
	{MSG_SINGULAR(DEV_GRP_P1, 0x7, RES_STATE_WRST), 0x60},
	{MSG_SINGULAR(DEV_GRP_P1, 0x19, RES_STATE_ACTIVE), 2},
	{MSG_SINGULAR(DEV_GRP_NULL, 0x1b, RES_STATE_ACTIVE), 2},
#else
	{MSG_SINGULAR(DEV_GRP_NULL, RES_RESET, RES_STATE_OFF), 2},
	{MSG_SINGULAR(DEV_GRP_P1, RES_Main_Ref, RES_STATE_WRST), 2},
	{MSG_SINGULAR(DEV_GRP_P1, RES_VIO, RES_STATE_ACTIVE), 15},            // VIO active
	{MSG_SINGULAR(DEV_GRP_P3, RES_CLKEN, RES_STATE_ACTIVE), 2},          // CLKEN active
	{MSG_SINGULAR(DEV_GRP_P1, RES_VPLL1, RES_STATE_ACTIVE), 2},           // VPLL1 active
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD2, RES_STATE_ACTIVE), 15},          // VDD2 active
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD1, RES_STATE_ACTIVE), 25},          // VDD1 active
// {MSG_BROADCAST(DEV_GRP_NULL, RES_GRP_ALL, RES_TYPE_ALL, RES_TYPE_ALL, RES_STATE_WRST), 75},            // All resources reset
	{MSG_BROADCAST(DEV_GRP_P1, RES_GRP_RC, RES_TYPE_ALL,RES_TYPE_ALL,RES_STATE_ACTIVE), 2},                    // All RC resources active
	{MSG_SINGULAR(DEV_GRP_NULL, RES_RESET, RES_STATE_ACTIVE), 2},
#endif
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
#ifndef CONFIG_PANEL_BOOTLOADER_INIT
	{ .resource = RES_VAUX3, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
	{ .resource = RES_VAUX4, .devgroup = DEV_GRP_NULL, .type = -1,
		.type2 = -1 },
#endif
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
	.vmmc1		= &zeus_vmmc1,
	.vmmc2		= &zeus_vmmc2,
	.vsim		= &zeus_vsim,
	.vdac		= &zeus_vdac,

	.vaux1		= &zeus_aux1,
#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02)
	.vaux2		= &zeus_aux2,
	.vaux3		= &zeus_aux3,
#else
	.vaux3		= &zeus_aux3,
	.vaux4		= &zeus_aux4,
#endif
	.vpll2		= &zeus_vpll2,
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
#if CONFIG_VIDEO_CAM_ISX006
		I2C_BOARD_INFO(ISX006_DRIVER_NAME, ISX006_I2C_ADDR),
#else
		I2C_BOARD_INFO(CE147_DRIVER_NAME, CE147_I2C_ADDR),
#endif
		.platform_data = &main_camera_platform_data,
	},
	{
		I2C_BOARD_INFO(S5KA3DFX_DRIVER_NAME, S5KA3DFX_I2C_ADDR),
		.platform_data = &vt_camera_platform_data,
	},
	{
		I2C_BOARD_INFO("cam_pmic", CAM_PMIC_I2C_ADDR),		
	},
	{
		I2C_BOARD_INFO("secFuelgaugeDev", 0x36),		
		.flags = I2C_CLIENT_WAKE,
		.irq = OMAP_GPIO_IRQ(OMAP_GPIO_LOW_BAT_DET),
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
};

#if CONFIG_OSCAR_REV < CONFIG_OSCAR_REV00
// [[ ryun 20091120
static tsc2007_get_pendown_state(vod)
{
	int val = 0;

//	omap_cfg_reg(H19_UART3_RTS_SD);
//	gpio_direction_input(OMAP_TSC2007_INT_GPIO);
	val = gpio_get_value(OMAP_TSC2007_INT_GPIO);

//	printk(KERN_ERR "[TSC2007] tsc2007_get_pendown_state() return val = %d\n", val ? 0 : 1 );
	return val ? 0 : 1 ;
}

static void ts2007_clear_penirq(void)
{
	
}
static int init_tsc2007(vod)
{
	printk("[TSC2007] init_tsc2007() + \n");
/* [[ GPIO 164 pull down */
	void __iomem* gpio_pad_config_reg;
	u32 reg_val;
#if CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02
	gpio_pad_config_reg = ( void __iomem * )IO_ADDRESS( 0x48002170 );  // 0x4800219C : gpio_142
#else
	gpio_pad_config_reg = ( void __iomem * )IO_ADDRESS( 0x4800219C );  // 0x4800219C : gpio_164
#endif
	reg_val = __raw_readl( gpio_pad_config_reg );
	printk("[TSC2007] init_tsc2007()  1. reg_val = %08x \n", reg_val);
	reg_val &= 0xFFFFFEE0; // save origin val
	reg_val |= 0x0000010C; // input En, PullType UP, Pull En, Muxmod 4 : GPIO
	printk("[TSC2007] init_tsc2007()  2. reg_val = %08x \n", reg_val);
	__raw_writel( reg_val, gpio_pad_config_reg );
/* ]] GPIO 164 pull down */
	
	/* Set the ts_gpio pin mux */	
	omap_cfg_reg(K4_GPMC_A4);	// OMAP_TSC2007_EN_GPIO
	if (gpio_request(OMAP_TSC2007_EN_GPIO, "touch_en") < 0) {
		printk(KERN_ERR "[TSC2007] init_tsc2007() can't get TSC2007 touch_en GPIO\n");
		return;
	}		
	gpio_direction_output(OMAP_TSC2007_EN_GPIO, 1);
	gpio_set_value( OMAP_TSC2007_EN_GPIO, 1 );
	printk("[TSC2007] init_tsc2007()  set OMAP_TSC2007_EN_GPIO : 1 \n");

#if CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02
	omap_cfg_reg(AF5_MCBSP3_CLKX);	// OMAP_TSC2007_INT_GPIO	
#else
	omap_cfg_reg(H19_UART3_RTS_SD);	// OMAP_TSC2007_INT_GPIO	
#endif
	if (gpio_request(OMAP_TSC2007_INT_GPIO, "touch") < 0) {
		printk(KERN_ERR "[TSC2007] init_tsc2007() can't get TSC2007 pen down GPIO\n");
		return;
	}
	gpio_direction_input(OMAP_TSC2007_INT_GPIO);
	printk("[TSC2007] OMAP_TSC2007_INT_GPIO=%d \n",gpio_get_value( OMAP_TSC2007_INT_GPIO));
        return 0;
}

static void exit_tsc2007(vod)
{
	gpio_free(OMAP_TSC2007_INT_GPIO) ;
}

static struct tsc2007_platform_data tsc2007_info[] = {
	{
		.model = 2007,
		.x_plate_ohms = 180,	
		.get_pendown_state = tsc2007_get_pendown_state,
		.clear_penirq = ts2007_clear_penirq,
		.init_platform_hw = init_tsc2007,
		.exit_platform_hw = exit_tsc2007,
	}
};

static struct i2c_board_info __initdata zeus_i2c_boardinfo_4[] = {           // for tsc2007
        {
                I2C_BOARD_INFO("tsc2007",  0x48),	// 10010(A1)(A0)  A1=PD0, A0=M(0=12bit, 1=8bit)
                .type = "tsc2007",
                .platform_data = &tsc2007_info,
        },
};
// ]] ryun
#endif

static void microusbic_dev_init(void)        
{

#if TI_DEFAULT_MUX_CONFIG
/* Set the ts_gpio pin mux */
	omap_cfg_reg(AG25_34XX_GPIO10);
#endif //TI_DEFAULT_MUX_CONFIG

	if (omap_request_gpio(OMAP_MICROUSBSW_GPIO) < 0) {
		printk(KERN_ERR " GFree can't get microusb pen down GPIO\n");
		return;
	}
	omap_set_gpio_direction(OMAP_MICROUSBSW_GPIO, 1);   

}
static int __init omapzeus_i2c_init(void)
{
	/* i2c1 for PMIC only */
	//omap_register_i2c_bus(1, 100, zeus_i2c_bus1_info, ARRAY_SIZE(zeus_i2c_bus1_info));
	omap_register_i2c_bus(1, 400, zeus_i2c_bus1_info, ARRAY_SIZE(zeus_i2c_bus1_info));
	/* i2c2 on camera connector (for sensor control) and optional isp1301 */
//	omap_register_i2c_bus(2, 400, NULL, 0);         
	omap_register_i2c_bus(2, 400, zeus_i2c_boardinfo1,ARRAY_SIZE(zeus_i2c_boardinfo1));
	/* i2c3 on touchscreen */
#if CONFIG_OSCAR_REV < CONFIG_OSCAR_REV00
    	/* ryun 20091120 for tsc2007 */
  	zeus_i2c_boardinfo_4[0].irq = OMAP_GPIO_IRQ(OMAP_TSC2007_INT_GPIO);   //Added to set GPIO Interrupt as irq-CY8
  	omap_register_i2c_bus(3, 400, zeus_i2c_boardinfo_4,ARRAY_SIZE(zeus_i2c_boardinfo_4));
#else
	omap_register_i2c_bus(3, 400, NULL, 0);
#endif

	return 0;
}

static void config_wlan_gpio(void)
{
	int ret = 0;	

#if TI_DEFAULT_MUX_CONFIG
	/* WLAN PW_EN and IRQ */
	omap_cfg_reg(AH14_34XX_GPIO21_IN);
	omap_cfg_reg(T21_34XX_GPIO160_OUT); //Eugene changed T21_34XX_GPIO160_OUT to T4_34XX_GPIO59_OUT for WLAN_EN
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


static void config_mux_mcbsp3(void)
{

#if TI_DEFAULT_MUX_CONFIG
	/*Mux setting for GPIO164 McBSP3*/
//	omap_cfg_reg(H19_UART3_RTS_SD);
#endif // TI_DEFAULT_MUX_CONFIG

}

static int __init wl127x_vio_leakage_fix(void)
{
	int ret = 0;

#if TI_DEFAULT_MUX_CONFIG
	omap_cfg_reg(AC1_34XX_GPIO155); //Eugene added for BT_NSHUTDOWN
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


//#ifndef __TEST__
	gpio_free(WL127X_BTEN_GPIO);
//#else
//	gpio_set_value(WL127X_BTEN_GPIO, 1);
//#endif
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

	printk("Start config_twl4030_resource_remap\n");

	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_OFF, TWL4030_VDD1_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_VDD1_REMAP\n");
	
	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_OFF, TWL4030_VDD2_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_VDD2_REMAP\n");

	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_OFF, TWL4030_VPLL1_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_VPLL1_REMAP\n");

	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_OFF, TWL4030_VPLL2_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_VPLL2_REMAP\n");

	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_OFF, TWL4030_HFCLKOUT_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_HFCLKOUT_REMAP\n");

	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_OFF, TWL4030_VINTANA2_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_VINTANA2_REMAP\n");

	// [ - In order to prevent damage to the PMIC(TWL4030 or 5030), 
	//     VINTANA1 should maintain active state even though the system is in offmode.
	ret = twl4030_i2c_write_u8( TWL4030_MODULE_PM_RECEIVER, REMAP_ACTIVE, TWL4030_VINTANA1_REMAP );
	if (ret)
		printk(" board-file: fail to set reousrce remap TWL4030_VINTANA1_REMAP\n");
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

#ifdef CONFIG_ARCHER_KOR_DEBUG

typedef struct {
	char Magic[4];
	char BuildRev[12];
	char BuildDate[12];
	char BuildTime[9];
	void *Excp_reserve1;
	void *Excp_reserve2;
	void *Excp_reserve3;
	void *Excp_reserve4;
}gExcpDebugInfo_t;

void debug_info_init(void)
{
	/*
	gExcpDebugInfo_t *debug_info;

	debug_info = phys_to_virt(0x8FF00000);
	memcpy(debug_info->Magic,"DBG",4);
	memcpy(debug_info->BuildRev,CONFIG_REV_STR,12);
	memcpy(debug_info->BuildDate,__DATE__,12);
	memcpy(debug_info->BuildTime,__TIME__,9);
	*/
}
#endif

static void __init omap_zeus_init(void)
{

    int r;
    u32 regval;
    
	  printk("\n zeus init");

	  // change reset duration (PRM_RSTTIME register)
	  regval = omap_readl(0x48307254);
	  regval |= 0xFF;
	  omap_writew(regval, 0x48307254);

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
    platform_add_devices(zeus_devices, ARRAY_SIZE(zeus_devices));

// For Regulator Framework [
	zeus_vaux1_supply.dev = &samsung_pl_sensor_power_device.dev;
#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02)
	zeus_vaux2_supply.dev = &zeus_lcd_device.dev;
	zeus_vaux3_supply.dev = &zeus_lcd_device.dev;
#else
	zeus_vaux3_supply.dev = &zeus_lcd_device.dev;
	zeus_vaux4_supply.dev = &zeus_lcd_device.dev;
#endif
	zeus_vpll2_supply.dev = &zeus_lcd_device.dev;
#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV00)
	zeus_vmmc2_supply.dev = &samsung_pl_sensor_power_device.dev;
#else
	zeus_vmmc2_supply.dev = &zeus_lcd_device.dev;
#endif
// ]
    zeus_usb_data.batt_dev = &samsung_battery_device.dev;
	zeus_usb_data.charger_dev = &samsung_charger_device.dev;

    omap_board_config = zeus_config;
    omap_board_config_size = ARRAY_SIZE(zeus_config);
    spi_register_board_info(zeus_spi_board_info,
    ARRAY_SIZE(zeus_spi_board_info));
	wl127x_vio_leakage_fix();	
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


#if TI_DEFAULT_MUX_CONFIG
    omap_cfg_reg(Y8_34XX_UART1_RX);
    omap_cfg_reg(AA11_3430_MMC_DT);

    omap_cfg_reg(AD25_34XX_UART2_RX);
    omap_cfg_reg(AA25_34XX_UART2_TX);
    omap_cfg_reg(AB25_34XX_UART2_RTS);
    omap_cfg_reg(AB26_34XX_UART2_CTS);
#endif // TI_DEFAULT_MUX_CONFIG

    enable_board_wakeup_source();

    mod_clock_correction();

#ifdef CONFIG_SEC_LOG_BUF
    sec_class = class_create(THIS_MODULE, "sec_class");
    if (IS_ERR(sec_class))
    {
        pr_err("Failed to create class(sec)!\n");
    }
	sec_log_buf_init();
#endif

#ifdef CONFIG_ARCHER_KOR_DEBUG
	debug_info_init();
#endif
}

static void __init omap_zeus_map_io(void)
{
	omap2_set_globals_343x();
	omap2_map_common_io();
}

MACHINE_START(OSCAR, "Oscar Samsung board")
	/* Maintainer: Syed Khasim - Texas Instruments Inc */
	.phys_io	= 0x48000000,
	.io_pg_offst	= ((0xd8000000) >> 18) & 0xfffc,
	.boot_params	= 0x80000100,
	.map_io		= omap_zeus_map_io,
	.init_irq	= omap_zeus_init_irq,
	.init_machine	= omap_zeus_init,
	.timer		= &omap_timer,
	MACHINE_END
