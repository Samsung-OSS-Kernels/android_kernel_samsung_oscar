/*
 * sideload.h 
 * Description: This file contains the defination of macros common to the complete code
 *
 */

#ifndef _SIDELOAD_H
#define _SIDELOAD_H

#include <linux/kernel.h>
#include <linux/types.h>



//! Modes of sideload chip on which it can be operated

#define SOC_STANDBY_MODE	0
#define SOC_BOOT_FLASH_MODE    	1
#define SOC_PHONE_USB_MODE	2
#define SOC_HIGHSEED_HUBMODE	3
#define FLASH_MEDIA_MODE	4
#define SOC_MTP_MODE		5
#define SOC_UMS_MODE		6

#define READ_SOC_IREG(n)	(0x00|n)
#define WRITE_SOC_IREG(n)  	((0x80|n)<<8)
#define READ_AMBA_RAMSPACE	0X40
#define READ_PROGRAM_SRAM	0x60
#define WRITE_AMBA_RAMSPACE	0xC0
#define WRITE_TO_SRAM		0xE0

//! Sideload  SOC Interface control Register
#define SOC_CTL			0x00
#define SOC_ID_LOW		0x01
#define SOC_ID_HIGH		0x02
#define SOC_ID_REVISION		0x03
#define SOC_BATT_CHRG		0x04
#define SOC_STATUS		0x05
#define SOC_CTL2		0x06
#define SOC_DATA		0x07
#define SOC_ADDR_LO		0x08
#define SOC_ADDR_HI		0x09			

//! Sideload SOC Access control Register
#define SOC_ACCESS_CTL		0x0a
#define SOC_CHK_SUM_LO		0x1c
#define SOC_CHK_SUM_HI		0x1d


#define SIZE_OF_ARRAY(x) 	(sizeof(x)/sizeof(*x))

extern unsigned char sideload_ums_data[];
	
int sizeZ(void);



#endif //! _SIDELOAD_H
