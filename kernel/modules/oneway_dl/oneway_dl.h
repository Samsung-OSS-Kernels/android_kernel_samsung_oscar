/*****************************************************
* DPRAM HEADER
* Samsung Elctronics Co.Ltd
* Wonhee Seo, wonhee48.seo@samsung.com
*****************************************************/

#ifndef __ONEWAY_DL_H__
#define __ONEWAY_DL_H__

#define dprintk( s, args... )		printk( "[ONEWAY] %d - " s, __LINE__,  ##args )
#define gdprintk( s, args... )	do {} while(0);


// OMAP GPMC
#define OMAP_GPMC_CLK_REG			0x480020BE
#define OMAP_GPMC_CLK_MODE			0x00000000

#define OMAP_GPMC_NCS4					0x480020B6
#define OMAP_GPMC_NCS_REG			0x00000018

#define OMAP_GPMC_BASE_ADDR			0x6E000000
#define OMAP_GPMC_CS_BASE_ADDR		0x00000060
#define OMAP_GPMC_CS_SIZE				0x00000030
#define OMAP_GPMC_CS_NUM				4

#define OMAP_GPMC_CONFIG_1			0x00401200
#define OMAP_GPMC_CONFIG_2			0x00101001
#define OMAP_GPMC_CONFIG_3			0x00050501
#define OMAP_GPMC_CONFIG_4			0x0F061006
#define OMAP_GPMC_CONFIG_5			0x010A1414
#define OMAP_GPMC_CONFIG_6			0x13070000
#define OMAP_GPMC_CONFIG_7			0x00000C44 // Dpram Physical Address


// Dpram Memory Map

#define DPRAM_PHYSICAL_ADDR			0x04000000 // Dual port ram
#define DPRAM_SIZE						0x4000 // 16KB
#define DPRAM_SHARED_BANK_SIZE		0x4000 - 0x0004 // 16KB - 4B (APInt, BPInt)

#define DPRAM_PDA_2_PHONE_INT_ADDR	DPRAM_START_ADDR + 0X3FFE
#define DPRAM_PHONE_2_PDA_INT_ADDR	DPRAM_START_ADDR + 0X3FFC

#define DPRAM_START_ADDR				0x0000
#define DPRAM_MAGIC_CODE_ADDR		DPRAM_START_ADDR
#define DPRAM_ACCESS_ENABLE_ADDR	DPRAM_START_ADDR + 0x0002


// IOCTL Command
#define IOC_SEC_MAGIC					0xF0
#define ONEWAY_DL_INIT					_IO( IOC_SEC_MAGIC, 0xD1 )
#define ENTER_ONEWAY_DL_MODE		_IO( IOC_SEC_MAGIC, 0xD2 )
#define BOOT_SEND_REQEUST				_IO( IOC_SEC_MAGIC, 0xD3 )
#define CHECK_READY_NOTI				_IO( IOC_SEC_MAGIC, 0xD4 )
#define DOWNLOAD_START_REQEUST		_IO( IOC_SEC_MAGIC, 0xD5 )
#define MAIN_SEND_REQEUST				_IO( IOC_SEC_MAGIC, 0xD6 )
#define DOWNLOAD_SEND_DONE_REQ		_IO( IOC_SEC_MAGIC, 0xD7 )

#endif // __ONEWAY_DL_H__

