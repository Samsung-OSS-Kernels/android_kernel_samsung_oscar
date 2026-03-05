/*
 * linux/arch/arm/mach-omap2/board-archer.c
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
#include <linux/omapfb.h>
#include <linux/bootmem.h>

#include <mach/hardware.h>
#include <asm/mach-types.h>
#include <asm/mach/arch.h>
#include <asm/mach/map.h>
#include <asm/setup.h>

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
#include <mach/board-halo.h>
#include <mach/halo.h>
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
#include "../../../drivers/media/video/s5ka3dfx.h"
struct ce147_platform_data zeus_ce147_platform_data;
struct s5ka3dfx_platform_data zeus_s5ka3dfx_platform_data;
#endif

struct class *sec_class;
EXPORT_SYMBOL(sec_class);

#ifdef CONFIG_SEC_LOG_BUF
struct device *sec_log_dev;
EXPORT_SYMBOL(sec_log_dev);
#endif

void (*sec_set_param_value)(int idx, void *value);
EXPORT_SYMBOL(sec_set_param_value);

void (*sec_get_param_value)(int idx, void *value);
EXPORT_SYMBOL(sec_get_param_value);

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
#else
#define TWL4030_USING_BROADCAST_MSG 
#endif

#ifdef CONFIG_WL127X_RFKILL
#include <linux/wl127x-rfkill.h>
#endif

extern int always_opp5;
int usbsel = 1;	
EXPORT_SYMBOL(usbsel);
void (*usbsel_notify)(int) = NULL;
EXPORT_SYMBOL(usbsel_notify);


#ifdef CONFIG_WL127X_RFKILL
static struct wl127x_rfkill_platform_data wl127x_plat_data = {
	.bt_nshutdown_gpio = OMAP_GPIO_BT_NSHUTDOWN , 	/* Bluetooth Enable GPIO */
	.fm_enable_gpio = -1,		/* FM Enable GPIO */
};

static struct platform_device zoom2_wl127x_device = {
	.name           = "wl127x-rfkill",
	.id             = -1,
	.dev.platform_data = &wl127x_plat_data,
};
#endif
static int zeus_twl4030_keymap[] = {
	KEY(1, 0, KEY_ZOOM),
	KEY(1, 1, KEY_HOME),
	KEY(1, 2, KEY_VENDOR),
	KEY(2, 0, KEY_CAMERA),
	KEY(2, 1, KEY_VOLUMEUP),
	KEY(2, 2, KEY_VOLUMEDOWN),
	0
};

static struct twl4030_keypad_data zeus_kp_data = {
	.rows		= 5,
	.cols		= 6,
	.keymap		= zeus_twl4030_keymap,
	.keymapsize	= ARRAY_SIZE(zeus_twl4030_keymap),
	.rep		= 1,
};
static struct resource zeus_power_key_resources[] = {
    [0] = {
	// PWRON KEY
                .start  = 0,
                .end    = 0,
                .flags  = IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL,
    },
    [1] = {
	// VOLDN KEY
                .start  = 0,
                .end    = 0,
                .flags  = IORESOURCE_IRQ | IORESOURCE_IRQ_HIGHLEVEL,
    },

};
static struct platform_device zeus_power_key_device = {
        .name           = "power_key_device",
        .id             = -1,
        .num_resources  = ARRAY_SIZE(zeus_power_key_resources),
        .resource       = zeus_power_key_resources,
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




//ZEUS_LCD
static struct omap2_mcspi_device_config zeus_lcd_mcspi_config = {
	.turbo_mode		= 0,
	.single_channel		= 1,  /* 0: slave, 1: master */
};
//ZEUS_LCD
static struct spi_board_info zeus_spi_board_info[] __initdata = {
	//ZEUS LCD
#if (CONFIG_HALO_REV >= HALO_REV00)
		[0] = {
		.modalias		= "ams353_disp_spi",
		.bus_num		= 1,
		.chip_select		= 0,
		.max_speed_hz		= 375000,
		.controller_data 	= &zeus_lcd_mcspi_config,
	},//AMS353 LCD
#else
		[0] = {
		.modalias		= "tl2796_disp_spi",
		.bus_num		= 1,
		.chip_select		= 0,
		.max_speed_hz		= 375000,
		.controller_data 	= &zeus_lcd_mcspi_config,
	},//ZEUS LCD
#endif
};

#if (CONFIG_HALO_REV >= HALO_REV00)
static struct omap_dss_device zeus_lcd_device = {
	.name = "lcd",
	.driver_name = "ams353_panel",
	.type = OMAP_DISPLAY_TYPE_DPI,
	.phy.dpi.data_lines = 24,
	.platform_enable = NULL,
        .platform_disable = NULL,
};
#else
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
	//&zeus_dvi_device,
	//&zeus_tv_device,
};

static struct omap_dss_board_info zeus_dss_data = {
	.get_last_off_on_transaction_id = (void *) get_last_off_on_transaction_id,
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

static struct platform_device sec_device_dpram = {
	.name	= "dpram-device",
	.id		= -1,
};


struct platform_device sec_sio_switch = {
	.name	= "switch-sio",
	.id		= -1,
};


static struct platform_device *zeus_devices[] __initdata = {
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
	&sec_device_dpram,
	&samsung_pl_sensor_power_device,

	&sec_sio_switch,
#ifdef CONFIG_RTC_DRV_VIRTUAL
	&samsung_virtual_rtc_device,
#endif

};

static inline void __init zeus_init_power_key(void)
{
    zeus_power_key_resources[0].start = gpio_to_irq(OMAP_GPIO_KEY_PWRON);
  if(gpio_request(OMAP_GPIO_KEY_PWRON, "power_key_irq") < 0 ){
    printk(KERN_ERR"\n FAILED TO REQUEST GPIO %d for POWER KEY IRQ \n",OMAP_GPIO_KEY_PWRON);
    return;
  }
  zeus_power_key_resources[1].start = gpio_to_irq(OMAP_GPIO_KEY_VOLDN);
  if(gpio_request(OMAP_GPIO_KEY_VOLDN, "voldn_key_irq") < 0 ){
    printk(KERN_ERR"\n FAILED TO REQUEST GPIO %d for VOLDN KEY IRQ \n",OMAP_GPIO_KEY_VOLDN);
    return;
  }
  gpio_direction_input(OMAP_GPIO_KEY_PWRON);
  gpio_direction_input(OMAP_GPIO_KEY_VOLDN);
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
#if (CONFIG_HALO_REV >= HALO_REV03)	
	samsung_charger_resources[0].start = 0;    
	if (gpio_request(OMAP_GPIO_TA_NCONNECTED, "ta_nconnected irq") < 0) {
		printk(KERN_ERR "Failed to request GPIO%d for ta_nconnected IRQ\n",
		       OMAP_GPIO_TA_NCONNECTED);
		samsung_charger_resources[1].start = -1;
	}
	else {
		samsung_charger_resources[1].start = gpio_to_irq(OMAP_GPIO_TA_NCONNECTED);
		omap_set_gpio_debounce_time( OMAP_GPIO_TA_NCONNECTED, 3 );
		omap_set_gpio_debounce( OMAP_GPIO_TA_NCONNECTED, true );
	}
#else
#if defined(CONFIG_FSA9480_MICROUSB)
	samsung_charger_resources[0].start = gpio_to_irq(OMAP_GPIO_USBSW_NINT);

	samsung_charger_resources[1].start = gpio_to_irq(57); // NC GPIO
#elif defined(CONFIG_MICROUSBIC_INTR)
	samsung_charger_resources[0].start = IH_USBIC_BASE;
    
	samsung_charger_resources[1].start = IH_USBIC_BASE + 1;
#endif
#endif
	samsung_charger_resources[2].start = gpio_to_irq(OMAP_GPIO_CHG_ING_N);
	samsung_charger_resources[3].start = gpio_to_irq(OMAP_GPIO_CHG_EN);
}

static int __init msecure_init(void)
{
	int ret = 0;

#ifdef CONFIG_RTC_DRV_TWL4030
	/* 3430ES2.0 doesn't have msecure/gpio-22 line connected to T2 */
	//if (omap_type() == OMAP2_DEVICE_TYPE_GP &&    commented as msecure pin is routed to triton
	//		omap_rev() < OMAP3430_REV_ES2_0) 
	if (omap_type() == OMAP2_DEVICE_TYPE_GP){
		void __iomem *msecure_pad_config_reg = omap_ctrl_base_get() + 0xA3C;
		int mux_mask = 0x04;
		u16 tmp;

		ret = gpio_request(OMAP_GPIO_SYS_DRM_MSECURE, "msecure");
		if (ret < 0) {
			printk(KERN_ERR "msecure_init: can't"
				"reserve GPIO:%d !\n", OMAP_GPIO_SYS_DRM_MSECURE);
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

		gpio_direction_output(OMAP_GPIO_SYS_DRM_MSECURE, 1);
	}
out:
#endif
	return ret;
}
static void __init omap_halo_init_irq(void)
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

static struct regulator_consumer_supply zeus_vaux3_supply = {
	.supply		= "vaux3",
};

static struct regulator_consumer_supply zeus_vaux4_supply = {
	.supply		= "vaux4",
};

static struct regulator_consumer_supply zeus_vpll2_supply = {
	.supply		= "vpll2",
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

/* VMMC2 for key LED */
static struct regulator_init_data zeus_vmmc2 = {
	.constraints = {
		.min_uV			= 1850000,
		.max_uV			= 3150000,
		//.apply_uV		= true,
		.valid_modes_mask	= REGULATOR_MODE_NORMAL
					| REGULATOR_MODE_STANDBY,
		.valid_ops_mask		= REGULATOR_CHANGE_VOLTAGE
		            | REGULATOR_CHANGE_MODE
					| REGULATOR_CHANGE_STATUS,
	},
	.num_consumer_supplies  = 1,
	.consumer_supplies      = &zeus_vmmc2_supply,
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
	/* andre DA02 : Because of H/W defect, we must use 1-bit interface  */
	{
		.mmc            = 1,
		.wires          = 4,
		.gpio_wp        = -EINVAL,
	},
#ifdef CONFIG_OMAP_HS_MMC2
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
	mmc[0].gpio_cd = 23;
//	mmc[1].gpio_cd = gpio + 1;
	twl4030_mmc_init(mmc);

	/* link regulators to MMC adapters ... we "know" the
	 * regulators will be set up only *after* we return.
	*/
	zeus_vmmc1_supply.dev = mmc[0].dev;
	zeus_vmmc2_supply.dev = mmc[1].dev;

	return 0;
}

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
	{MSG_SINGULAR(DEV_GRP_P1, RES_HFCLKOUT, RES_STATE_OFF), 2},
	/* Turn OFF VDD1 */
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD1, RES_STATE_OFF), 2},
	/* Turn OFF VDD2 */
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD2, RES_STATE_OFF), 2},
	/* Turn OFF VPLL1 */
	{MSG_SINGULAR(DEV_GRP_P1, RES_VPLL1, RES_STATE_OFF), 2},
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
	{MSG_SINGULAR(DEV_GRP_P1, RES_HFCLKOUT, RES_STATE_ACTIVE), 2},
	/* Turn ON VDD1 */
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD1, RES_STATE_ACTIVE), 2},
	/* Turn ON VDD2 */
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD2, RES_STATE_ACTIVE), 2},
	/* Turn ON VPLL1 */
	{MSG_SINGULAR(DEV_GRP_P1, RES_VPLL1, RES_STATE_ACTIVE), 2},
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
	{MSG_SINGULAR(DEV_GRP_P1, RES_HFCLKOUT, RES_STATE_ACTIVE), 2},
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
	{MSG_SINGULAR(DEV_GRP_NULL, RES_RESET, RES_STATE_OFF), 2},
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD1, RES_STATE_WRST), 15},
	{MSG_SINGULAR(DEV_GRP_P1, RES_VDD2, RES_STATE_WRST), 15},
	{MSG_SINGULAR(DEV_GRP_P1, RES_VPLL1, RES_STATE_WRST), 0x60},
	{MSG_SINGULAR(DEV_GRP_P1, RES_HFCLKOUT, RES_STATE_ACTIVE), 2},
	{MSG_SINGULAR(DEV_GRP_NULL, RES_RESET, RES_STATE_ACTIVE), 2},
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
	{ .resource = RES_HFCLKOUT, .devgroup = DEV_GRP_P3, .type = -1, .type2 = -1 },
#ifdef TWL4030_USING_BROADCAST_MSG
	{ .resource = RES_CLKEN, .devgroup = DEV_GRP_P3, .type = -1, .type2 = -1 },
	{ .resource = RES_VAUX1, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VAUX2, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
#ifndef CONFIG_PANEL_BOOTLOADER_INIT
	{ .resource = RES_VAUX3, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VAUX4, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
#endif
	{ .resource = RES_VMMC1, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VMMC2, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VPLL2, .devgroup = DEV_GRP_P1, .type = -1, .type2 = -1 },
	{ .resource = RES_VSIM, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VDAC, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VUSB_1V5, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VUSB_1V8, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VUSB_3V1, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VINTANA1, .devgroup = DEV_GRP_P1, .type = -1, .type2 = -1 },
	{ .resource = RES_VINTANA2, .devgroup = DEV_GRP_NULL, .type = -1, .type2 = -1 },
	{ .resource = RES_VINTDIG, .devgroup = DEV_GRP_P1, .type = -1, .type2 = -1 },
#endif
	{ .resource = RES_VDD1, .devgroup = DEV_GRP_P1, .type = -1, .type2 = -1 },
	{ .resource = RES_VDD2, .devgroup = DEV_GRP_P1, .type = -1, .type2 = -1 },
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
	.vdac		= &zeus_vdac,

	.vaux1		= &zeus_aux1,
	.vaux3		= &zeus_aux3,
	.vaux4		= &zeus_aux4,
	.vpll2		= &zeus_vpll2,
};


#ifdef CONFIG_MICROUSBIC_INTR
static void microusbic_dev_init(void)        
{
#if TI_DEFAULT_MUX_CONFIG
/* Set the ts_gpio pin mux */
	omap_cfg_reg(AG25_34XX_GPIO10);
#endif //TI_DEFAULT_MUX_CONFIG

	if (omap_request_gpio(OMAP_GPIO_USBSW_NINT) < 0) {
		printk(KERN_ERR " GFree can't get microusb pen down GPIO\n");
		return;
	}
	omap_set_gpio_direction(OMAP_GPIO_USBSW_NINT, 1);   
}
#endif

static struct i2c_board_info __initdata zeus_i2c_bus1_info[] = {
	{
		I2C_BOARD_INFO("twl4030", 0x48),
		.flags = I2C_CLIENT_WAKE,
		.irq = INT_34XX_SYS_NIRQ,
		.platform_data = &zeus_twldata,
	},
};
static struct i2c_board_info __initdata zeus_i2c_boardinfo1[] = {
#if defined(CONFIG_FSA9480_MICROUSB)
	{
		I2C_BOARD_INFO("fsa9480", 0x25),
		.flags = I2C_CLIENT_WAKE,
		.irq = OMAP_GPIO_IRQ(OMAP_GPIO_USBSW_NINT),
	},
#elif defined(CONFIG_MICROUSBIC_INTR)
	{
		I2C_BOARD_INFO("microusbic", 0x25),
	},
#endif

	{
		I2C_BOARD_INFO("max9877", 0x4d),

	},
	{
		I2C_BOARD_INFO(CE147_DRIVER_NAME, CE147_I2C_ADDR),
		.platform_data = &zeus_ce147_platform_data,
	},
	{
		I2C_BOARD_INFO(S5KA3DFX_DRIVER_NAME, S5KA3DFX_I2C_ADDR),
		.platform_data = &zeus_s5ka3dfx_platform_data,
	},	
	{
		I2C_BOARD_INFO("cam_pmic", CAM_PMIC_I2C_ADDR),		
	},
	{
		I2C_BOARD_INFO("secFuelgaugeDev", 0x32),
		.flags = I2C_CLIENT_WAKE,
		.irq = OMAP_GPIO_IRQ(OMAP_GPIO_FUEL_INT_N),
	},
	{
		I2C_BOARD_INFO("Si4709_driver", 0x10),
	},
	{
		I2C_BOARD_INFO("dpp2600", 0x1b),
	},
	{
		I2C_BOARD_INFO("lm3529", 0x36),
	},
	{
		I2C_BOARD_INFO("cmc622", 0x38),
	},
	{
		I2C_BOARD_INFO("kr3dm", 0x9),
	},
	{
		I2C_BOARD_INFO("ms3c", 0x2E),
	},
	{
		I2C_BOARD_INFO("PL_driver", 0x44),	// proximity
	},
	{
		I2C_BOARD_INFO("kxsd9", 0x18),		// accel sensor
	},
	{
		I2C_BOARD_INFO("ak8973b", 0x1c),	// compass
	}
};

static struct i2c_board_info __initdata zeus_i2c_boardinfo_4[] = {
	{
		I2C_BOARD_INFO("melfas_ts",  0x20),
	 },
	{
		I2C_BOARD_INFO("cm3623_i2c_driver", 0x11),
	},
};

static int __init omapzeus_i2c_init(void)
{
	/* i2c1 for PMIC only */
//	omap_register_i2c_bus(1, 100, zeus_i2c_bus1_info,ARRAY_SIZE(zeus_i2c_bus1_info));
	omap_register_i2c_bus(1, 400, zeus_i2c_bus1_info,ARRAY_SIZE(zeus_i2c_bus1_info));
	/* i2c2 on camera connector (for sensor control) and optional isp1301 */
//	omap_register_i2c_bus(2, 400, NULL, 0);         
	omap_register_i2c_bus(2, 400, zeus_i2c_boardinfo1,ARRAY_SIZE(zeus_i2c_boardinfo1));
	/* i2c3 on touchscreen */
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

	ret = gpio_request(OMAP_GPIO_WLAN_IRQ, "wifi_irq");
	if (ret < 0) {
		printk(KERN_ERR "%s: can't reserve GPIO: %d\n", __func__,
			OMAP_GPIO_WLAN_IRQ);
		return;
	}
	ret = gpio_request(OMAP_GPIO_WLAN_EN, "wifi_pmena");
	if (ret < 0) {
		printk(KERN_ERR "%s: can't reserve GPIO: %d\n", __func__,
			OMAP_GPIO_WLAN_EN);
		gpio_free(OMAP_GPIO_WLAN_EN);
		return;
	}
	gpio_direction_input(OMAP_GPIO_WLAN_IRQ);
	gpio_direction_output(OMAP_GPIO_WLAN_EN, 0);

#ifdef __TRISCOPE__ 
	gpio_set_value(OMAP_GPIO_WLAN_EN, 1); 
#endif
}

static void enable_board_wakeup_source(void)
{

#if TI_DEFAULT_MUX_CONFIG
	omap_cfg_reg(AF26_34XX_SYS_NIRQ);
#endif //TI_DEFAULT_MUX_CONFIG

}



static void config_mux_mcbsp3(void)
{

#if TI_DEFAULT_MUX_CONFIG
	/*Mux setting for GPIO164 McBSP3*/
	omap_cfg_reg(H19_34XX_GPIO164_OUT);
#endif // TI_DEFAULT_MUX_CONFIG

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


static void __init omap_halo_init(void)
{
	char str_powerup_reason[15];
    int r;
	printk("\n[Archer] Initializing...\n");

#if TI_DEFAULT_MUX_CONFIG
#else
    // Mux Conf.
    if( omap_padconf_init() ){
		printk( "[ERROR] Archer pad configuration failed!!!\n" );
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
	zeus_vaux3_supply.dev = &zeus_lcd_device.dev;
	zeus_vaux4_supply.dev = &zeus_lcd_device.dev;
	zeus_vpll2_supply.dev = &zeus_lcd_device.dev;
	//zeus_vmmc2_supply.dev = &zeus_lcd_device.dev;
// ]

    zeus_usb_data.batt_dev = &samsung_battery_device.dev;
	zeus_usb_data.charger_dev = &samsung_charger_device.dev;

    omap_board_config = zeus_config;
    omap_board_config_size = ARRAY_SIZE(zeus_config);
    spi_register_board_info(zeus_spi_board_info,
    ARRAY_SIZE(zeus_spi_board_info));

//klaatu TDMB SPI
#ifdef CONFIG_MICROUSBIC_INTR
    microusbic_dev_init();
#endif
    //sdp3430_flash_init();
    msecure_init();
    omap_serial_init();
    usb_musb_init();
    usb_ehci_init();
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


    sec_class = class_create(THIS_MODULE, "sec");
    if (IS_ERR(sec_class))
    {
        pr_err("Failed to create class(sec)!\n");
    }

#ifdef CONFIG_SEC_LOG_BUF
	sec_log_buf_init();
#endif
}

static void __init bootloader_reserve_sdram(void)
{
	u32 paddr;
#ifdef CONFIG_SEC_LOG_BUF
	u32 size = 0x100000;
#else
	u32 size = 0x80000;
#endif


	paddr = 0x95000000;


	paddr -= size;

	if (reserve_bootmem(paddr, size, BOOTMEM_EXCLUSIVE) < 0) {
		pr_err("FB: failed to reserve VRAM\n");
	}

}
static void __init omap_halo_map_io(void)
{
	omap2_set_globals_343x();
	omap2_map_common_io();
	bootloader_reserve_sdram();
}

static void __init omap_halo_fixup(struct machine_desc *desc,
					struct tag *tags, char **cmdline,
					struct meminfo *mi)
{

#if (CONFIG_HALO_REV >= HALO_REV00)
	mi->bank[0].start = 0x80000000;
	mi->bank[0].size = 256 * SZ_1M; // DDR 256MB
	mi->bank[0].node = 0;

	mi->bank[1].start = 0x90000000;
	mi->bank[1].size = 80 * SZ_1M; // OneDRAM 80MB
	mi->bank[1].node = 0;

	mi->nr_banks = 2;
#else
	mi->bank[0].start = 0x80000000;
	mi->bank[0].size = 128 * SZ_1M; // DDR 128MB
	mi->bank[0].node = 0;

	mi->bank[1].start = 0x88000000;
	mi->bank[1].size = 80 * SZ_1M; // OneDRAM 80MB
	mi->bank[1].node = 0;

	mi->nr_banks = 2;
#endif

}

MACHINE_START(ZEUS, "Halo Samsung board")
	/* Maintainer: Syed Khasim - Texas Instruments Inc */
	.phys_io	= 0x48000000,
	.io_pg_offst	= ((0xd8000000) >> 18) & 0xfffc,
	.boot_params	= 0x80000100,
	.fixup		= omap_halo_fixup,
	.map_io		= omap_halo_map_io,
	.init_irq	= omap_halo_init_irq,
	.init_machine	= omap_halo_init,
	.timer		= &omap_timer,
MACHINE_END
