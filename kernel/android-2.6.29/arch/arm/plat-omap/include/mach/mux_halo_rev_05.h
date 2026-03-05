/*
 * arch/arm/plat-omap/include/mach/mux_archer.h
 *
 */

#ifndef _MUX_HALO_H_
#define _MUX_HALO_H_

#define OMAP_GPIO_FM_INT			3
#define OMAP_GPIO_USBSW_NINT        10
#define OMAP_GPIO_FUEL_INT_N        12
#define OMAP_GPIO_AP_NAND_INT       13
#define OMAP_GPIO_AP_ALARM          14
#define OMAP_GPIO_INT_ONEDRAM_AP    15
#define OMAP_GPIO_CHG_ING_N         16
#define OMAP_GPIO_WLAN_IRQ          21
#define OMAP_GPIO_SYS_DRM_MSECURE   22    //output
#define OMAP_GPIO_TF_DETECT         23
#define OMAP_GPIO_KEY_PWRON         24
#define OMAP_GPIO_PS_HOLD_PU        25    //output H
#define OMAP_GPIO_EAR_KEY           26
#define OMAP_GPIO_DET_3_5           27
#define OMAP_GPIO_PS_VOUT           28
#define OMAP_GPIO_VGA_STBY          29		
#define OMAP_GPIO_COMPASS_RST	    35   // output
#define OMAP_GPIO_PS_OUT            53
#define OMAP_GPIO_IF_CON_SENSE      54
#define OMAP_GPIO_FM_nRST			56
#define OMAP_GPIO_MAIN_MIC_LDO_EN	55
#define OMAP_GPIO_TV_SEL			60
#define OMAP_GPIO_TA_NCONNECTED		61
#define OMAP_GPIO_CAM_1P8V_EN       62    //output
#define OMAP_GPIO_BT_NSHUTDOWN      63    //output
#define OMAP_GPIO_PM_INT_N18        64
#define OMAP_GPIO_CP_BOOT_SEL       65    //output
#define OMAP_GPIO_CAM_RST           98    //output
#define OMAP_GPIO_LCD_REG_RST       99
#define OMAP_GPIO_ISP_INT           100
#define OMAP_GPIO_USIM_BOOT         101   //output
#define OMAP_GPIO_CAM_1P2V_EN       102   //output
#define OMAP_GPIO_PDA_ACTIVE        111   //output
#ifdef CONFIG_TDMB
#define OMAP_GPIO_TDMB_INT          113
#endif
#define OMAP_GPIO_MIC_SEL       114
#define OMAP_GPIO_ACC_INT           115
#define OMAP_GPIO_UART_SEL          126   //output
#define OMAP_GPIO_VGA_RST			127   
#define OMAP_GPIO_EAR_SEL         	136
#define OMAP_GPIO_FONE_ON			140	//output
#define OMAP_GPIO_MOTOR_EN          141   //output
#define OMAP_GPIO_TOUCH_IRQ         142
#define OMAP_GPIO_MSM_RST18_N       143   //output H
#define OMAP_GPIO_TSP_EN            149
#define OMAP_GPIO_USB_SEL           150   //output
#define OMAP_GPIO_CAM_EN            152   //output
#define OMAP_GPIO_CAM_STBY          153   //output
#define OMAP_GPIO_PHONE_ACTIVE      154
#ifdef CONFIG_TDMB
#define OMAP_GPIO_TDMB_EN			155	//output
#endif
#define OMAP_GPIO_HW_REV0           156
#define OMAP_GPIO_CHG_EN            157   //output 
#define OMAP_GPIO_HW_REV1           158
#define OMAP_GPIO_HW_REV2           159
#define OMAP_GPIO_WLAN_EN           160   //output
#define OMAP_GPIO_LCD_ID            161
#define OMAP_GPIO_EAR_MIC_LDO_EN    162   //output
#define OMAP_GPIO_CMC_EN			163  //output
#define OMAP_GPIO_KEY_VOLDN         164
#define OMAP_GPIO_VGA_SEL           167   //output H
#define OMAP_GPIO_MLCD_RST          170   //output H
#define OMAP_GPIO_EAR_ADC_SEL       177   //output
#define OMAP_GPIO_TOUCH_EN          182
#define OMAP_GPIO_TSP_SCL           184
#define OMAP_GPIO_TSP_SDA           185
#define OMAP_GPIO_TSP_INT           186
// Projector Control Pins
#define OMAP_GPIO_MP_ON0             112
#define OMAP_GPIO_MP_ON             138
#define OMAP_GPIO_SYS_PWRGOOD       53
#define OMAP_GPIO_EMURESET          128
#define OMAP_GPIO_CMC_BYPASS        58
#define OMAP_GPIO_CMC_RST           129
#define OMAP_GPIO_CMC_SHDN          139
#define OMAP_GPIO_LEDDRV_ON         163

#endif

