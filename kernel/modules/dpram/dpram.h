/*****************************************************
* DPRAM HEADER
* Samsung Elctronics Co.Ltd
* Wonhee Seo, wonhee48.seo@samsung.com
*****************************************************/

#ifndef __DPRAM_H__
#define __DPRAM_H__

//Trace Log
//#define _GENERAL_DEBUG
//#define _INTERRUPT_DEBUG
//#define _LOCK_DEBUG
//#define _SEMAPHORE_DEBUG

//#define _LOOP_BACK // Performance test
//#define _AUTO_MODEM_FATAL

#define DRIVER_PROC_ENTRY			"driver/dpram"
#define DRIVER_PROC_LOGA_ENTRY	"driver/dpramloga"
#define DRIVER_PROC_LOGB_ENTRY	"driver/dpramlogb"
#define DRIVER_PROC_LOGC_ENTRY	"driver/dpramlogc"

#define dprintk( s, args... )		printk( "[DPRAM] %d - " s, __LINE__,  ##args )

#ifdef _GENERAL_DEBUG
#define gdprintk( s, args... )	printk( "[DPRAM] %s:%d - " s, __func__, __LINE__,  ##args )
#else
#define gdprintk( s, args... )	do {} while(0);
#endif // _GENERAL_DEBUG

#ifdef _READ_DATA_DEBUG
#define rdprintk( s, args... )	printk( "[DPRAM] %s:%d - " s, __func__, __LINE__,  ##args )
#else
#define rdprintk( s, args... )	do {} while(0);
#endif // _READ_DATA_DEBUG

#ifdef _WRITE_DATA_DEBUG
#define wdprintk( s, args... )	printk( "[DPRAM] %s:%d - " s, __func__, __LINE__,  ##args )
#else
#define wdprintk( s, args... )	do {} while(0);
#endif // _WRITE_DATA_DEBUG

#ifdef _INTERRUPT_DEBUG
#define idprintk( s, args... )	printk( "[DPRAM] %s:%d - " s, __func__, __LINE__,  ##args )
#else
#define idprintk( s, args... )	do {} while(0);
#endif // _INTERRUPT_DEBUG

#ifdef _LOCK_DEBUG
#define ldprintk( s, args... )	printk( "[DPRAM] %s:%d - " s, __func__, __LINE__,  ##args )
#else
#define ldprintk( s, args... )	do {} while(0);
#endif // _LOCK_DEBUG

#ifdef _SEMAPHORE_DEBUG
#define sdprintk( s, args... )	printk( "[DPRAM] %s:%d - " s, __func__, __LINE__,  ##args )
#else
#define sdprintk( s, args... )	do {} while(0);
#endif // _SEMAPHORE_DEBUG


// OMAP GPMC
#define OMAP_GPMC_CLK_REG		0x480020BE
#define OMAP_GPMC_CLK_MODE		0x00000000

#define OMAP_GPMC_NCS4				0x480020B6
#define OMAP_GPMC_NCS_REG		0x00000018

#define OMAP_GPMC_BASE_ADDR		0x6E000000
#define OMAP_GPMC_CS_BASE_ADDR	0x00000060
#define OMAP_GPMC_CS_SIZE			0x00000030
#define OMAP_GPMC_CS_NUM			4

#define OMAP_GPMC_CONFIG_1		0x00401200
#define OMAP_GPMC_CONFIG_2		0x00101001
#define OMAP_GPMC_CONFIG_3		0x00050501
#define OMAP_GPMC_CONFIG_4		0x0F061006
#define OMAP_GPMC_CONFIG_5		0x010A1414
#define OMAP_GPMC_CONFIG_6		0x13070000
#define OMAP_GPMC_CONFIG_7		0x00000C44 // Dpram Physical Address


// Dpram Memory Map

#define DPRAM_PHYSICAL_ADDR				0x04000000 // Dual port ram
#define DPRAM_SIZE							0x4000 // 16KB
#define DPRAM_SHARED_BANK_SIZE			0x4000 - 0x0004 // 16KB - 4B (APInt, BPInt)

#define DPRAM_START_ADDR					0x0000
#define DPRAM_MAGIC_CODE_ADDR			DPRAM_START_ADDR
#define DPRAM_ACCESS_ENABLE_ADDR		DPRAM_START_ADDR + 0x0002

#define DPRAM_IN_FORMAT_HEAD_ADDR		DPRAM_START_ADDR + 0x1FF8 // In-Format Area
#define DPRAM_IN_FORMAT_TAIL_ADDR		DPRAM_IN_FORMAT_HEAD_ADDR + 0x0002
#define DPRAM_IN_FORMAT_BUFF_ADDR		DPRAM_IN_FORMAT_HEAD_ADDR + 0x0004
#define DPRAM_IN_FORMAT_SIZE				1020

#define DPRAM_IN_RAW_HEAD_ADDR			DPRAM_START_ADDR + 0x23F8 // In-Raw Area
#define DPRAM_IN_RAW_TAIL_ADDR			DPRAM_IN_RAW_HEAD_ADDR + 0x0002
#define DPRAM_IN_RAW_BUFF_ADDR			DPRAM_IN_RAW_HEAD_ADDR + 0x0004
#define DPRAM_IN_RAW_SIZE					7152

#define DPRAM_OUT_FORMAT_HEAD_ADDR	DPRAM_START_ADDR + 0x0004 // Out-Format Area
#define DPRAM_OUT_FORMAT_TAIL_ADDR	DPRAM_OUT_FORMAT_HEAD_ADDR + 0x0002
#define DPRAM_OUT_FORMAT_BUFF_ADDR	DPRAM_OUT_FORMAT_HEAD_ADDR + 0x0004
#define DPRAM_OUT_FORMAT_SIZE			1020

#define DPRAM_OUT_RAW_HEAD_ADDR		DPRAM_START_ADDR + 0x404 // Out-Raw Area
#define DPRAM_OUT_RAW_TAIL_ADDR			DPRAM_OUT_RAW_HEAD_ADDR + 0x0002
#define DPRAM_OUT_RAW_BUFF_ADDR		DPRAM_OUT_RAW_HEAD_ADDR + 0x0004
#define DPRAM_OUT_RAW_SIZE				7152

#define DRPAM_MODEM_DEBUG_INFO_ADDR	DPRAM_START_ADDR + 0x3FEC
#define DRPAM_MODEM_DEBUG_INFO_SIZE	16

#define DPRAM_PDA_2_PHONE_INT_ADDR		DPRAM_START_ADDR + 0X3FFE
#define DPRAM_PHONE_2_PDA_INT_ADDR		DPRAM_START_ADDR + 0X3FFC
#define DPRAM_INT_PORT_SIZE				2


// IOCTL Command
#define IOC_SEC_MAGIC						0xF0
#define DPRAM_DGS_INFO_BLOCK_SIZE		0x100

#define DPRAM_PHONE_ON						_IO( IOC_SEC_MAGIC, 0xC0 )
#define DPRAM_PHONE_OFF					_IO( IOC_SEC_MAGIC, 0xC1 )
#define DPRAM_PHONE_GETSTATUS			_IOR( IOC_SEC_MAGIC, 0XC2, unsigned int )
#define DPRAM_PHONE_MDUMP				_IO( IOC_SEC_MAGIC, 0xC3 )
#define DPRAM_PHONE_BATTERY				_IO( IOC_SEC_MAGIC, 0xC4 )
#define DPRAM_PHONE_RESET					_IO( IOC_SEC_MAGIC, 0xC5 )
#define DPRAM_PHONE_RAMDUMP_ON		_IO( IOC_SEC_MAGIC, 0xC6 )
#define DPRAM_PHONE_RAMDUMP_OFF		_IO( IOC_SEC_MAGIC, 0xC7 )
#define DPRAM_GET_DGS_INFO          			_IOR(IOC_SEC_MAGIC, 0xc8, unsigned char [DPRAM_DGS_INFO_BLOCK_SIZE])
#define DPRAM_NVPACKET_DATAREAD		_IOR(IOC_SEC_MAGIC, 0xc9, unsigned int)
#define DPRAM_EXTRA_MEM_RW				_IOWR(IOC_SEC_MAGIC, 0xca, unsigned long)
#define HN_DPRAM_WAKELOCK				_IO(IOC_SEC_MAGIC, 0xcb)

#define DPRAM_ALL_STOP						_IO( IOC_SEC_MAGIC, 0xD0 )	// For Oneway D/L


// Interrupt Masks
#define INT_MASK_VALID					0x0080
#define INT_MASK_COMMAND				0x0040
#define INT_MASK_REQ_ACK_FORMAT		0x0020
#define INT_MASK_REQ_ACK_RAW			0x0010
#define INT_MASK_RES_ACK_FORMAT		0x0008
#define INT_MASK_RES_ACK_RAW			0x0004
#define INT_MASK_DATA_FORMAT			0x0002
#define INT_MASK_DATA_RAW				0x0001

// Interrut Command
#define INT_CMD_INIT_START				0x0001
#define INT_CMD_INIT_END				0x0002
#define INT_CMD_REQ_ACTIVE				0x0003
#define INT_CMD_RES_ACTIVE				0x0004
#define INT_CMD_REQ_TIME_SYNC		0x0005
#define INT_CMD_PHONE_START			0x0008
#define INT_CMD_ERR_DISPLAY			0x0009
#define INT_CMD_PHONE_DEEP_SLEEP	0x000A
#define INT_CMD_NV_REBUILDING			0x000B
#define INT_CMD_EMER_DOWN			0x000C
#define INT_CMD_SMP_REQ				0x000D
#define INT_CMD_SMP_REP					0x000E

#define INT_COMMAND( x )					( INT_MASK_VALID | INT_MASK_COMMAND | x )
#define INT_NON_COMMAND( x )			( INT_MASK_VALID | x )


// Structure Definitions

typedef struct dpram_serial {
	struct tty_struct *tty;		// Pointer to the tty for this device

	int open_count;			// Number of times this port has been opened

	struct semaphore sem;		// Locks this structure
} dpram_serial_t;

typedef struct dpram_device {
	// Dpram memory addresses - in buffer
	unsigned long in_head_addr;
	unsigned long in_tail_addr;
	unsigned long in_buff_addr;
	unsigned long in_buff_size;

	// Dpram memory addresses - out buffer
	unsigned long out_head_addr;
	unsigned long out_tail_addr;
	unsigned long out_buff_addr;
	unsigned long out_buff_size;

	unsigned int in_head;
	unsigned int in_tail;
	unsigned int out_head;
	unsigned int out_tail;

	u_int16_t mask_req_ack;
	u_int16_t mask_res_ack;
	u_int16_t mask_send;

	dpram_serial_t serial;
} dpram_device_t;

// For access extra memory
struct _param_external_mem {
	unsigned int offset;
	unsigned char* addr;
	unsigned int size;
	int rw;
};


typedef struct dpram_read_workqueue_data {
	dpram_device_t * device;
	u_int16_t irq_cmd;
	
	struct work_struct read_w;
} dpram_read_workqueue_data_t;

typedef struct dpram_res_ack_workqueue_data {
	dpram_device_t * device;
	
	struct work_struct res_ack_w;
} dpram_res_ack_workqueue_data_t;

#endif // __DPRAM_H__

