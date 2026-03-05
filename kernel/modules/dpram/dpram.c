/**********************************************************
* DPRAM SOURCE
* Samsung Electronic CO.LTD
* Wonhee Seo, wonhee48.seo@samsung.com
**********************************************************/

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/platform_device.h>

#include <linux/tty.h>
#include <linux/tty_driver.h>
#include <linux/tty_flip.h>
#include <linux/irq.h>
#include <linux/rtc.h>

#include <linux/workqueue.h>

#include <linux/miscdevice.h>
#include <linux/netdevice.h>
#include <linux/if_arp.h>

#include <linux/gpio.h>
#include <linux/autoconf.h>
#include <linux/wakelock.h>

// For Omap Specific Header
#include <mach/hardware.h>
#include <mach/mux.h>
#include <mach/board.h>
#include <mach/irqs.h>
#include <mach/microusbic.h> 

// Proc
#include <linux/proc_fs.h>

#include "dpram.h"

#define DRIVER_NAME								"DPRAM"
#define DRIVER_MAJOR_NUM						255
#define DRIVER_MINORS							2		// number of devices allocated
															// dpram0 : access fomatted area
															// dpram1 : access raw area
#define FORMAT_INDEX							0
#define RAW_INDEX									1

#define DPRAM_ERR_DRIVER_NAME				"DPRAM_ERR"
#define DPRAM_ERR_DEVICE_NAME				"dpramerr"

#define DPRAM_ERR_MSG_LEN						( DRPAM_MODEM_DEBUG_INFO_SIZE + 2 )

#define READ_WRITE_VERIFY_RETRY_COUNT		10

#define DPRAM_WAKELOCK_TIME_UNIT			HZ


/* Multipdp Device node name for application interface */
#define APP_DEVNAME								"multipdp"

/* Multipdp Device major & minor number */
#define CSD_MAJOR_NUM							240
#define CSD_MINOR_NUM							0

/* Maximum number of PDP context */
#define MAX_PDP_CONTEXT						12

// Multipdp
#define NUM_PDP_CONTEXT						8

/* Multipdp Device types */
#define DEV_TYPE_NET								0 /* network device for IP data */
#define DEV_TYPE_SERIAL							1 /* serial device for CSD */

/* Multipdp Device flags */
#define DEV_FLAG_STICKY							0x1 /* Sticky */

/* Multipdp Maximum PDP data length */
#define MAX_PDP_HEADER_LEN					6 // bof(1) + length(2) + id(1) + control(1) + eof(1)
#define MAX_PDP_DATA_LEN						1500

/* Multipdp Maximum PDP packet length including header and start/stop bytes */
#define MAX_PDP_PACKET_LEN					( MAX_PDP_DATA_LEN + MAX_PDP_HEADER_LEN )

static DEFINE_MUTEX( pdp_lock );

// Driver data
static struct tty_driver *dpram_tty_driver;

// Dpram Err Message Data
static unsigned int dpram_err_msg_len;
static char dpram_err_msg_buff[ DPRAM_ERR_MSG_LEN ];
struct class* dpram_err_class;
static struct fasync_struct* dpram_err_async_q;
static DECLARE_WAIT_QUEUE_HEAD( dpram_err_wait_q );

// Dpram Virtual Address
void *dpram_virtual_address;

// tty data structures
static struct tty_struct *dpram_tty[ DRIVER_MINORS ];
static struct ktermios *dpram_termios[ DRIVER_MINORS ];
static struct ktermios *dpram_termios_locked[ DRIVER_MINORS ];

// WorkQueue
struct workqueue_struct* dpram_wq;
struct dpram_read_workqueue_data* read_workqueue_data;
struct dpram_res_ack_workqueue_data* res_ack_workqueue_data;

// Raw unread data size
static long unread_raw_data_size = 0;
static unsigned char hdr_id;
static u16 re_tail = 0;

// Interrupt Handler
static unsigned int mailbox_irq, phone_active_irq;

// Mailbox Pointer
static u16* g_pDpramMailboxAB;
static u16* g_pDpramMailboxBA;

// Proc
static unsigned long pdaToPhone_formatData = 0;
static unsigned long phoneToPda_formatData = 0;
static unsigned long pdaToPhone_rawData = 0;
static unsigned long phoneToPda_rawData = 0;

static int loga_on = 0;
static int logb_on = 0;
static int logc_on = 0;

// Check serial device open
static int fp_vsCSD = 0;
static int fp_vsAUDIO = 0;
static int fp_vsCMD = 0;
static int fp_vsCDMA = 0;
static int fp_vsTRFB = 0;
static int fp_vsDUNATC = 0;
static int fp_vsDUNDATA = 0;
static int fp_vsCIQ = 0;

// Dpram Wake Lock
struct wake_lock dpram_wake_lock;


// Mutiple PDP data
typedef struct pdp_arg {
	unsigned char id;
	char ifname[ 16 ];
} __attribute__( ( packed ) ) pdp_arg_t;

// IOCTL Command for MultiPdp
#define IOC_MZ2_MAGIC						( 0xC1 )
#define HN_PDP_ACTIVATE						_IOWR( IOC_MZ2_MAGIC, 0xe0, pdp_arg_t )
#define HN_PDP_DEACTIVATE					_IOW( IOC_MZ2_MAGIC, 0xe1, pdp_arg_t )
#define HN_PDP_ADJUST						_IOW( IOC_MZ2_MAGIC, 0xe2, int )
#define HN_PDP_TXSTART						_IO( IOC_MZ2_MAGIC, 0xe3 )
#define HN_PDP_TXSTOP						_IO( IOC_MZ2_MAGIC, 0xe4 )
#define HN_PDP_CSDSTART						_IO( IOC_MZ2_MAGIC, 0xe5 )
#define HN_PDP_CSDSTOP						_IO( IOC_MZ2_MAGIC, 0xe6 )

/* Mutipdp PDP information type */
struct pdp_info {
	u8 id; // PDP context ID
	unsigned type; // Device type
	unsigned flags; // Device flags
	u8* tx_buf; // Tx packet buffer

	/* App device interface */
	union {
		/* Virtual network interface */
		struct {
			struct net_device* net;
			struct net_device_stats stats;
			struct work_struct xmit_task;
		} vnet_u;

		/* Virtual serial interface */
		struct {
			struct tty_driver tty_driver[ NUM_PDP_CONTEXT ];
			struct tty_struct* tty_table[ 1 ];
			struct ktermios* termios[ 1 ];
			struct ktermios* termios_locked[ 1 ];
			char tty_name[ 16 ];
			struct tty_struct	* tty;
			struct semaphore write_lock;
		} vs_u;
	} dev_u;
	
#define vn_dev	dev_u.vnet_u
#define vs_dev	dev_u.vs_u
};

/* Mutipdp PDP data packet header format */
struct pdp_hdr {
	u16 len; // Data length
	u8 id; // Channel ID
	u8 control; // Control field
} __attribute__( ( packed ) );

/* Mutipdp PDP information table */
static struct pdp_info* pdp_table[ MAX_PDP_CONTEXT ];

/* Multipdp PDP Net data */
static int g_adjust = 9;
static int pdp_tx_flag = 0;
static int pdp_csd_flag = 0;
int vnet_start_xmit_flag = 0;
static unsigned long workqueue_data = 0;


// Address Table
static dpram_device_t dpram_table[ DRIVER_MINORS ] = {
	// Fomatted Area
	{
		// In-Buffer info. Phone -> PDA
		.in_head_addr = DPRAM_IN_FORMAT_HEAD_ADDR,
		.in_tail_addr = DPRAM_IN_FORMAT_TAIL_ADDR,
		.in_buff_addr = DPRAM_IN_FORMAT_BUFF_ADDR,
		.in_buff_size = DPRAM_IN_FORMAT_SIZE,
		
		// Out-Buffer info. PDA -> Phone
		.out_head_addr = DPRAM_OUT_FORMAT_HEAD_ADDR,
		.out_tail_addr = DPRAM_OUT_FORMAT_TAIL_ADDR,
		.out_buff_addr = DPRAM_OUT_FORMAT_BUFF_ADDR,
		.out_buff_size = DPRAM_OUT_FORMAT_SIZE,

		.in_head = 0,
		.in_tail = 0,
		.out_head = 0,
		.out_tail = 0,

		// Interrupt Mask
		.mask_req_ack = INT_MASK_REQ_ACK_FORMAT,
		.mask_res_ack = INT_MASK_RES_ACK_FORMAT,
		.mask_send = INT_MASK_DATA_FORMAT,
	},
	// Raw Area
	{
		// In-Buffer info. Phone -> PDA
		.in_head_addr = DPRAM_IN_RAW_HEAD_ADDR,
		.in_tail_addr = DPRAM_IN_RAW_TAIL_ADDR,
		.in_buff_addr = DPRAM_IN_RAW_BUFF_ADDR,
		.in_buff_size = DPRAM_IN_RAW_SIZE,
	
		// Out-Buffer info. PDA -> Phone
		
		.out_head_addr = DPRAM_OUT_RAW_HEAD_ADDR,
		.out_tail_addr = DPRAM_OUT_RAW_TAIL_ADDR,
		.out_buff_addr = DPRAM_OUT_RAW_BUFF_ADDR,
		.out_buff_size = DPRAM_OUT_RAW_SIZE,

		.in_head = 0,
		.in_tail = 0,
		.out_head = 0,
		.out_tail = 0,
		
		// Interrupt Mask
		.mask_req_ack = INT_MASK_REQ_ACK_RAW,
		.mask_res_ack = INT_MASK_RES_ACK_RAW,
		.mask_send = INT_MASK_DATA_RAW,
	},
};


// Define grobal val.
static struct timer_list phone_power_reset_timer;
static struct timer_list check_phone_active_timer;

int phone_on = 0;
int dump_on = 0;
int phone_initializing = 0;
int oneway_dl_mode = 0;
int modem_init_done = 0;
int phone_off_count = 0;
int modem_reset_check = 0;
int modem_fatal_check = 0;
int shutdown_check = 0;


// Define Func.
static inline struct pdp_info* pdp_get_dev( u8 id );
static void dpram_driver_all_stop( void );
#ifdef _AUTO_MODEM_FATAL
static void dpram_int_cmd_error_display( void );
#endif

static void dpram_phone_reset( struct work_struct *unused );
static void dpram_check_phone_active( struct work_struct *unused );
static DECLARE_WORK( modem_reset, dpram_phone_reset );
static DECLARE_WORK( check_phone_active, dpram_check_phone_active );


// Dpram GPIO Setting
static int dpram_GPIO_setting( void ) // 0 : ok, -1 : fault
{
	int ret = 0;

	gdprintk( "\n" );

	ret = gpio_request( OMAP_GPIO_INT_ONEDRAM_AP, "Dpram Mailbox INT");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_INT_ONEDRAM_AP, ret );

		return -1;
	}
	gpio_direction_input( OMAP_GPIO_INT_ONEDRAM_AP ); // interrup to pda : high -> low
	
	ret = gpio_request( OMAP_GPIO_PDA_ACTIVE, "PDA Active");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_PDA_ACTIVE, ret );

		return -1;
	}
	gpio_direction_output( OMAP_GPIO_PDA_ACTIVE, 1 ); // active : high

	ret = gpio_request( OMAP_GPIO_FONE_ON, "Phone On");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_FONE_ON, ret );

		return -1;
	}
	gpio_direction_output( OMAP_GPIO_FONE_ON, 0 );

	ret = gpio_request( OMAP_GPIO_PHONE_ACTIVE, "Phone Active");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_PHONE_ACTIVE, ret );

		return -1;
	}
	gpio_direction_input( OMAP_GPIO_PHONE_ACTIVE ); // active : high

	ret = gpio_request( OMAP_GPIO_MSM_RST18_N, "Phone Reset");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_MSM_RST18_N, ret );

		return -1;
	}
	gpio_direction_output( OMAP_GPIO_MSM_RST18_N, 0 );

	ret = gpio_request( OMAP_GPIO_UART_SEL, "Uart Select");
	if (ret < 0) {
		gdprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_UART_SEL, ret );

		return 0;
	}

	// Setting Direction
//	gpio_direction_input( OMAP_GPIO_INT_ONEDRAM_AP ); // interrup to pda : high -> low
//	gpio_direction_output( OMAP_GPIO_PDA_ACTIVE, 1 ); // active : high
//	gpio_direction_output( OMAP_GPIO_FONE_ON, 0 );
//	gpio_direction_input( OMAP_GPIO_PHONE_ACTIVE ); // active : high
//	gpio_direction_output( OMAP_GPIO_MSM_RST18_N, 0 );

	return ret;
}

// Dpram GPMC Setting
static void dpram_GPMC_setting( void )
{	
	void __iomem *gpio_reg_addr;
	void __iomem *config_reg_base_addr;
	u32 reg_temp;

	gdprintk( "\n" );
	
	// GPIO Setting for GPMC
//	gpio_reg_addr = ( void __iomem * )IO_ADDRESS( OMAP_GPMC_CLK_REG );
//	__raw_writel( OMAP_GPMC_CLK_MODE, gpio_reg_addr );
	gpio_reg_addr = ( void __iomem * )IO_ADDRESS( OMAP_GPMC_NCS4 );
	reg_temp = __raw_readl( gpio_reg_addr );
	reg_temp |= OMAP_GPMC_NCS_REG;
	__raw_writel( reg_temp, gpio_reg_addr );
	
	config_reg_base_addr = ( void __iomem * )IO_ADDRESS( OMAP_GPMC_BASE_ADDR ) 
		+ ( OMAP_GPMC_CS_BASE_ADDR + OMAP_GPMC_CS_SIZE * OMAP_GPMC_CS_NUM );
	
	// GPMC Config Setting
	__raw_writel( OMAP_GPMC_CONFIG_1, config_reg_base_addr );
	__raw_writel( OMAP_GPMC_CONFIG_2, config_reg_base_addr + 0x04 );
	__raw_writel( OMAP_GPMC_CONFIG_3, config_reg_base_addr + 0x08 );
	__raw_writel( OMAP_GPMC_CONFIG_4, config_reg_base_addr + 0x0C );
	__raw_writel( OMAP_GPMC_CONFIG_5, config_reg_base_addr + 0x10 );
	__raw_writel( OMAP_GPMC_CONFIG_6, config_reg_base_addr + 0x14 );
	__raw_writel( OMAP_GPMC_CONFIG_7, config_reg_base_addr + 0x18 );
}


// Dpram operations

static inline void dpram_memcpy( void *p_dest, const void *p_src, int size )
{
	int i;
	unsigned long dest = ( unsigned long ) p_dest;
	unsigned long src = ( unsigned long ) p_src;

	if( size <= 0 ) {
		return;
	}

	if( !( size % 2 ) && !( dest % 2 ) && !( src % 2 ) ) {
		for( i = 0; i < ( size / 2 ); i++ )
			*( ( ( u16* )dest ) + i ) = *( ( ( u16* )src ) + i );
	}
	else {
		for( i = 0 ; i < size ; i++ ) {
			*( ( u8 * )dest + i ) = *( ( u8 * )src + i );
		}
	}
}

static inline int dpram_memcmp( const void *p_dest, const void *p_src, int size ) // return 0 : equal
{
	int i, countN = 0;
	unsigned long dest = ( unsigned long ) p_dest;
	unsigned long src = ( unsigned long ) p_src;
	
	for( i = 0 ; i < size ; i++ ) {
		while( 1 ) {
			if( *( ( u8 * )dest + i ) != *( ( u8 * )src + i ) ) {
				countN++;

				if( countN >= 10 ) {
					gdprintk( " memcmp error : %d\n", i );
				
					return 1;
				}	
			}
			else
				break;
		}
	}
	
	return 0;	
}

static void dpram_memclr( void )
{
	unsigned long flags, i;

	gdprintk( "\n" );
	
	local_irq_save( flags ); // Clear Dpram except interrupt area
	
	for( i = DPRAM_OUT_FORMAT_HEAD_ADDR ; i < DPRAM_SHARED_BANK_SIZE ; i++ ) {
		*( ( u8 * )dpram_virtual_address + i ) = 0;	
	}
	
	local_irq_restore( flags );
}

static inline void read_without_verify( void *dest, u32 src, int size ) // u32 = unsigned int
{
	dpram_memcpy( ( void * )dest, ( void * )( dpram_virtual_address + src ), size );
}

static inline void write_without_verify( u32 dest, void *src, int size ) // u32 = unsigned int
{
	dpram_memcpy( ( void * )( dpram_virtual_address + dest ), ( void * )src, size );
}

static inline void read_with_verify( void *dest, u32 src, int size ) // u32 = unsigned int
{
	int retry_count = 0;

	while( retry_count < READ_WRITE_VERIFY_RETRY_COUNT ) {
		dpram_memcpy( ( void * )dest, ( void * )( dpram_virtual_address + src ), size );
		
		if( !dpram_memcmp( ( void * )dest, ( void * )( dpram_virtual_address + src ), size ) ) { // 0 : Ok
			return;
		}
		else {
			// Dpram read error
			gdprintk( "read error ; %d\n", retry_count );
			
			retry_count++;
		}
	}
	
	//panic
	dprintk( "read error ; %d\n", retry_count );
}

static inline void write_with_verify( u32 dest, void *src, int size ) // u32 = unsigned int
{
	int retry_count = 0;

	while( retry_count < READ_WRITE_VERIFY_RETRY_COUNT ) {
		dpram_memcpy( ( void * )( dpram_virtual_address + dest ), ( void * )src, size );
		
		if( !dpram_memcmp( ( void * )( dpram_virtual_address + dest ), ( void * )src, size ) ) { // 0 : Ok
			return;
		}
		else {
			// Dpram read error
			gdprintk( "write error : %d, %d\n", retry_count, dest );
			
			retry_count++;
		}
	}
	
	//panic
	dprintk( "write error : %d, %d\n", retry_count, dest );
}

static void phone_power_reset_pin_control( unsigned long step )
{
	unsigned long phone_power_reset_step = 0;
	int time_value = 0;

	gdprintk( "step : %lu\n", step );
	
	switch( step ) {
		case 0:
			gpio_set_value( OMAP_GPIO_MSM_RST18_N, 1 );

			time_value = 48; // 0.4 sec
			phone_power_reset_step = 1;

			break;

		case 1:
			gpio_set_value( OMAP_GPIO_FONE_ON, 0 );

			dprintk( "Oscar Modem Power On.\n" );

			time_value = 1440; // 12 sec

#if ( CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV05 )
			phone_power_reset_step = 2; // => After Modify HW(Diod)
#else
			phone_power_reset_step = 5; // => Before Modify HW(Diod)
#endif

			break;

		case 2:
			if( !modem_init_done ) {
				dprintk( "Modem NOT Ready yet! : %d\n", modem_init_done );

				modem_init_done = 0;

				dprintk( "Oscar Modem Reset...\n" );
		
				gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );
				gpio_set_value( OMAP_GPIO_FONE_ON, 1 );
				
				time_value = 12; // 100 msec
				phone_power_reset_step = 3;
			}
			else {
				
#ifdef _AUTO_MODEM_FATAL
				time_value = 7680 * 2; // 2 min
				phone_power_reset_step = 10;

				//dprintk( "Auto Modem Fatal Start\n" );
				//dprintk( "Auto Reset Start\n" );

				break;
#else
				del_timer( &phone_power_reset_timer );
#endif

				dprintk( "Modem Ready Done. : %d\n", modem_init_done );

				return;
			} 

			break;

		case 3:
			gpio_set_value( OMAP_GPIO_MSM_RST18_N, 1 );

			time_value = 21;
			phone_power_reset_step = 4;

			break;

		case 4:
			gpio_set_value( OMAP_GPIO_FONE_ON, 0 );

			dprintk( "Oscar Modem Reset Done.\n" );

			time_value = 1440; // 12 sec

			phone_power_reset_step = 5;

			break;
			
		case 5:
			if( !modem_init_done ) {
				dprintk( "Modem NOT Ready yet! : %d\n", modem_init_done );

				phone_on = 0;
				modem_init_done = 0;

				dprintk( "Oscar Modem Shutting Down....wait 8 sec..\n" );

				gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );
				gpio_set_value( OMAP_GPIO_FONE_ON, 1 );

				time_value = 180; // 1.5s
				phone_power_reset_step = 6;
			}
			else {
				del_timer( &phone_power_reset_timer );
				
				dprintk( "Modem Ready Done. : %d\n", modem_init_done );

				return;
			} 

			break;

		case 6:
			gpio_set_value( OMAP_GPIO_FONE_ON, 0 );

			time_value = 972; // 8.1s
			phone_power_reset_step = 7;

			break;

		case 7:
			dprintk( "Oscar Modem Power Off.\n" );

			gpio_set_value( OMAP_GPIO_FONE_ON, 1 );

			phone_on = 1;

			time_value = 12; // 0.1s
			phone_power_reset_step = 0;

			break;

#ifdef _AUTO_MODEM_FATAL
		case 10:
			del_timer( &phone_power_reset_timer );
			
			//dprintk( "phone force crash\n" );

			//dpram_int_cmd_error_display();
			//schedule_work( &modem_reset );

			return;
#endif

	}

	phone_power_reset_timer.expires = get_jiffies_64() + time_value;
	phone_power_reset_timer.data = phone_power_reset_step;
	phone_power_reset_timer.function = phone_power_reset_pin_control;
	add_timer( &phone_power_reset_timer );
}

static void check_phone_active_pin_control( unsigned long step )
{
	del_timer( &check_phone_active_timer );

	dprintk( "check_phone_active_pin_control.\n" );

	if( !gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) && !shutdown_check ) {
		dprintk( "phone active pin still low. phone reset.\n" );

		schedule_work( &modem_reset );
	}
	else {
		dprintk( "phone active pin : %d, shutdown_check : %d.\n", gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ), shutdown_check );
	}
}

static void dpram_phone_on( void )
{
	unsigned long phone_power_reset_step = 0;
	int time_value = 0;

	if( oneway_dl_mode ) {
		return;
	}

	dprintk( "phone on\n" );

	gpio_set_value( OMAP_GPIO_FONE_ON, 1 );

	phone_on = 1;

	time_value = 12; // 100 msec
	phone_power_reset_step = 0;
	
	init_timer( &phone_power_reset_timer );
	
	phone_power_reset_timer.expires = get_jiffies_64() + time_value;

	phone_power_reset_timer.data = phone_power_reset_step;
	phone_power_reset_timer.function = phone_power_reset_pin_control;
	add_timer( &phone_power_reset_timer );

	gdprintk( "phone power on\n" );
}

static void dpram_phone_reset( struct work_struct *unused )
{
	unsigned long phone_power_reset_step = 0;
	int time_value = 0;
	u64 endtime;

	if( oneway_dl_mode ) {
		return;
	}

	gdprintk( "phone reset\n" );

	modem_init_done = 0;

	gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );
	gpio_set_value( OMAP_GPIO_FONE_ON, 0 );
	
	endtime = get_jiffies_64() + ( 5 * HZ / 100 ); // delay 50 ms
	while( jiffies < endtime );

	dprintk( "Oscar Modem Reset...\n" );

	gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );
	gpio_set_value( OMAP_GPIO_FONE_ON, 1 );
	
	time_value = 12; // 100 msec
	phone_power_reset_step = 0;
	
	//time_value = 180; // 1.5s
	//phone_power_reset_step = 6;

	init_timer( &phone_power_reset_timer );
	
	phone_power_reset_timer.expires = get_jiffies_64() + time_value;

	phone_power_reset_timer.data = phone_power_reset_step;
	phone_power_reset_timer.function = phone_power_reset_pin_control;
	add_timer( &phone_power_reset_timer );
}

static void dpram_check_phone_active( struct work_struct *unused )
{
	int time_value = 0;

	if( oneway_dl_mode ) {
		return;
	}

	dprintk( "dpram_check_phone_active ...\n" );

	time_value = 1800; // 15 sec

	init_timer( &check_phone_active_timer );
	
	check_phone_active_timer.expires = get_jiffies_64() + time_value;

	check_phone_active_timer.data = 0;
	check_phone_active_timer.function = check_phone_active_pin_control;
	add_timer( &check_phone_active_timer );
}

static int dpram_phone_ramdump_on( void )
{
	u16 irq_mask = 0;
	
	if( oneway_dl_mode ) {
		return 0;
	}
	
	dprintk( "Ramdump ON.\n" );

	dump_on = 1;

	if( !modem_fatal_check ) {
		irq_mask = INT_MASK_VALID | INT_MASK_COMMAND | 0x000C;
		write_without_verify( DPRAM_PDA_2_PHONE_INT_ADDR, &irq_mask, sizeof( irq_mask ) );
		
		dprintk( "Send interrupt Cmd : 0x%x\n", irq_mask );
	}

	dprintk( "Uart switch to Modem.\n" );
	
	gpio_set_value( OMAP_GPIO_UART_SEL, 1 );
	
	return 0;
}

static int dpram_phone_ramdump_off( void )
{
	u16 irq_mask = 0;
	
	if( oneway_dl_mode ) {
		return 0;
	}
	
	gpio_set_value( OMAP_GPIO_UART_SEL, 0 );
	dprintk( "Uart switch to AP.\n" );

	dprintk( "Ramdump OFF.\n" );

	dump_on = 0;

	if( !modem_fatal_check ) {
		irq_mask = INT_MASK_VALID | INT_MASK_COMMAND | 0x000D;
		write_without_verify( DPRAM_PDA_2_PHONE_INT_ADDR, &irq_mask, sizeof( irq_mask ) );
		
		dprintk( "Send interrupt Cmd : 0x%x\n", irq_mask );
	}
	
	//schedule_work( &modem_reset );
	
	return 0;
}

static int dpram_clear( const char* func ) // 0 : ok, -1 : fault
{
	int ret = 0;

	if( oneway_dl_mode ) {
		return 0;
	}

	gdprintk( "%s\n", func );

	dpram_memclr();
	
	return ret;
}

static int dpram_is_remain_read_data( dpram_device_t *device ) // 1 : remain, 0 : empty
{
	u16 head, tail;

	if( oneway_dl_mode ) {
		return 0;
	}

	// Get in-out pointer
	read_with_verify( &head, device->in_head_addr, sizeof( head ) );
	read_with_verify( &tail, device->in_tail_addr, sizeof( tail ) );

	device->in_head = head;
	device->in_tail = tail;

	return ( head != tail );
}

static int dpram_read( dpram_device_t *device, u16 irq_command ) // Return num of read bytes
{
	int read_bytes = 0, indata_size = 0, read_raw_bytes = 0;
	u16 head, tail, new_tail; // unsigned short
	u16 send_cmd;
	
	u8 bof = 0, eof = 0;
	u8 packet_len_h, packet_len_l, id, control;
	struct pdp_hdr hdr;
	struct pdp_info* dev = NULL;
	struct sk_buff* skb = NULL;

	int print_step;

	if( oneway_dl_mode ) {
		return read_bytes;
	}

	gdprintk( "\n" );
	
	// Get in-out pointer
	read_with_verify( &head, device->in_head_addr, sizeof( head ) );
	read_with_verify( &tail, device->in_tail_addr, sizeof( tail ) );
	new_tail = tail;

	device->in_head = head;
	device->in_tail = tail;

	if( ( head < device->in_buff_size ) && ( tail < device->in_buff_size ) ) {
		indata_size = ( head >= tail ) ? head - tail : device->in_buff_size - tail + head;
		gdprintk( "indata size : %d, head : %d, tail : %d\n", indata_size, head, tail );
	}
	else {
		dprintk( "in-out point error ( modem error ). buff_addr : %lu, head : %d, tail : %d\n", device->in_head_addr, head, tail );

		// Discard Invalid data
		write_with_verify( device->in_tail_addr, &head, sizeof( head ) );

		device->in_tail = head;

		return read_bytes;
	}
	
	if( indata_size ) {
		if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {

			if( loga_on ) {
				printk( "[DPRAM] R-FMT-%d: ", indata_size );
			}

			// Readable data exist in Dpram
			if( device->serial.tty ){
				if( head > tail ) { // ---- tail +++ head ----
					read_bytes = tty_insert_flip_string( device->serial.tty, 
						( unsigned char * )( dpram_virtual_address + device->in_buff_addr + tail ), indata_size );
					
					if( loga_on ) {
						for( print_step = 0 ; print_step < read_bytes ; print_step++ )
							printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + tail + print_step ) );
					}

				}
				else if( head < tail ) { // ++ head ---- tail ++
					read_bytes = tty_insert_flip_string( device->serial.tty, 
						( unsigned char * )( dpram_virtual_address + device->in_buff_addr + tail ), device->in_buff_size - tail );

					if( loga_on ) {
						for( print_step = 0 ; print_step < read_bytes ; print_step++ )
							printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + tail + print_step ) );
					}
					
					if( read_bytes == device->in_buff_size - tail ) {
						read_bytes += tty_insert_flip_string( device->serial.tty, 
							( unsigned char * )( dpram_virtual_address + device->in_buff_addr ), head );

						if( loga_on ) {
							for( print_step = 0 ; print_step < ( read_bytes - ( device->in_buff_size - tail ) ) ; print_step++ )
								printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + print_step ) );
						}

					}
				}
			}
			else {
				dprintk( "get device serial fail\n");

				return 0;
			}

			if( read_bytes > 0 ) {
				// Write in-out pointer
				new_tail = ( tail + ( u16 )read_bytes ) % device->in_buff_size;
				write_with_verify( device->in_tail_addr, &new_tail, sizeof( new_tail ) );

				device->in_tail = new_tail;

				tty_flip_buffer_push( device->serial.tty );
				
				if( loga_on ) {
					printk( "<=%d\n", read_bytes );
				}
			}
		}
		else { // Raw Data
			gdprintk( "unread raw data size : %lu, %d, %d\n", unread_raw_data_size, tail, head );

			if( logb_on || logc_on ) {
				printk( "[DPRAM] R-RAW-%d: ", indata_size );
			}
			
			if( unread_raw_data_size == 0 ) {
				// BOF ( 0x7F ) Check
				read_with_verify( &bof, device->in_buff_addr + tail, sizeof( bof ) );
				if( bof != 0x7F ) {
					dprintk( "data BOF fault. BOF : %d, buff addr : %lu, tail : %d, head : %d\n", 
													bof, device->in_buff_addr, tail, head );

					// Discard Invalid data
					write_with_verify( device->in_tail_addr, &head, sizeof( head ) );

					device->in_tail = head;

					return read_bytes;
				}

				if( logb_on || logc_on ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + tail ) );
				}
				read_bytes++;

				// Read Packet Length
				read_with_verify( &packet_len_l, device->in_buff_addr 
					+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ), sizeof( packet_len_l ) );

				if( logb_on || logc_on ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr 
							+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ) ) );
				}
				read_bytes++;
				
				read_with_verify( &packet_len_h, device->in_buff_addr 
					+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ), sizeof( packet_len_h ) );

				if( logb_on || logc_on ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr 
							+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ) ) );
				}
				read_bytes++;
				
				read_with_verify( &id, device->in_buff_addr 
					+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ), sizeof( id ) );

				if( logb_on || logc_on ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr 
							+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ) ) );
				}
				read_bytes++;
				
				read_with_verify( &control, device->in_buff_addr 
					+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ), sizeof( control ) );

				if( logb_on || logc_on ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr 
							+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ) ) );
				}
				read_bytes++;

				hdr.len = packet_len_h << 8 | packet_len_l;
				hdr.id = id;
				hdr.control = control;

				hdr_id = id;
				unread_raw_data_size = hdr.len - sizeof( struct pdp_hdr );
				if( ( unread_raw_data_size <= 0 ) || ( unread_raw_data_size > MAX_PDP_DATA_LEN ) ) {
				//if( unread_raw_data_size <= 0 ) {
					dprintk( "wrong raw data in buff. id : %d, buff addr : %lu, tail point : %d, packet size : %lu\n", 
													hdr.id, device->in_buff_addr, tail, unread_raw_data_size );

					// Discard Invalid data
					write_with_verify( device->in_tail_addr, &head, sizeof( head ) );

					device->in_tail = head;

					unread_raw_data_size = 0;

					return 0;
				}

				// EOF ( 0x7E ) Check
				read_with_verify( &eof, device->in_buff_addr 
					+ ( ( tail + ( u16 )( read_bytes + unread_raw_data_size ) ) % device->in_buff_size ), sizeof( eof ) );
				
				if( eof != 0x7E ) {
					dprintk( "data EOF fault. EOF : %d, buff addr : %lu, tail : %d, head : %d\n", 
													eof, device->in_buff_addr, tail, head );

					// Discard Invalid data
					write_with_verify( device->in_tail_addr, &head, sizeof( head ) );
	
					device->in_tail = head;

					unread_raw_data_size = 0;
					re_tail = 0;

					return 0;
				}

				// Write in-out pointer
				new_tail = ( tail + ( u16 )read_bytes ) % device->in_buff_size;
			}
			else {
				new_tail = re_tail;
			}

			dev = pdp_get_dev( hdr_id );
			if( dev ==  NULL ) {
				dprintk( "dev is NULL, Discard raw data.\n" );

				// Discard Invalid data
				write_with_verify( device->in_tail_addr, &head, sizeof( head ) );

				device->in_tail = head;

				unread_raw_data_size = 0;
				re_tail = 0;

				return 0;
			}

			gdprintk( "raw data. id : %d, type : %d\n", hdr_id, dev->type );
			
			if( dev->type == DEV_TYPE_SERIAL ) {
				//if( dev->vs_dev.tty != NULL && ( atomic_read( &dev->vs_dev.tty->kref.refcount ) > 1 ) ) {
				if( ( hdr_id == 1 && fp_vsCSD ) || ( hdr_id == 2 && fp_vsAUDIO ) || ( hdr_id == 3 && fp_vsCMD ) || ( hdr_id == 7 && fp_vsCDMA ) 
					|| ( hdr_id == 9 && fp_vsTRFB ) || ( hdr_id == 25 && fp_vsDUNATC ) || ( hdr_id == 26 && fp_vsDUNDATA ) || ( hdr_id == 27 && fp_vsCIQ ) ) {
					if( ( new_tail + unread_raw_data_size ) <= device->in_buff_size ) { // ---- new_tail +++ len ----
						read_raw_bytes = tty_insert_flip_string( dev->vs_dev.tty, 
							( unsigned char * )( dpram_virtual_address + device->in_buff_addr + new_tail ), unread_raw_data_size );

						if( logc_on ) {
							for( print_step = 0 ; print_step < read_raw_bytes ; print_step++ )
								printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + new_tail + print_step ) );
						}
						
					}
					else { // ++ len ---- new_tail ++
						// ---- new_tail ++
						read_raw_bytes = tty_insert_flip_string( dev->vs_dev.tty, 
							( unsigned char * )( dpram_virtual_address + device->in_buff_addr + new_tail ), device->in_buff_size - new_tail );

						if( logc_on ) {
							for( print_step = 0 ; print_step < read_raw_bytes ; print_step++ )
								printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + new_tail + print_step ) );
						}
							
							
						if( read_raw_bytes == device->in_buff_size - new_tail ) {
							read_raw_bytes += tty_insert_flip_string( dev->vs_dev.tty, 
								( unsigned char * )( dpram_virtual_address + device->in_buff_addr ), unread_raw_data_size -( device->in_buff_size - new_tail ) );

							if( logc_on ) {
								for( print_step = 0 ; print_step < ( unread_raw_data_size - ( device->in_buff_size - new_tail ) ) ; print_step++ )
									printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + print_step ) );
							}								
						}
					}

					unread_raw_data_size -= read_raw_bytes;
					read_bytes += read_raw_bytes;
				}
				else {
					dprintk( "tty channel is not opened. id : %d\n", dev->id );

					// Discard Invalid data
					write_with_verify( device->in_tail_addr, &head, sizeof( head ) );
	
					device->in_tail = head;	

					unread_raw_data_size = 0;
					re_tail = 0;

					return 0;
				}
			}
			else if( dev->type == DEV_TYPE_NET ) {
				if( netif_running( dev->vn_dev.net ) ) {
					skb = alloc_skb( unread_raw_data_size, GFP_KERNEL );
					if( skb == NULL ) {
						dprintk( "alloc_skb() failed\n" );

						unread_raw_data_size = 0;
						re_tail = 0;

						return 0;
					}

					if( ( new_tail + unread_raw_data_size ) <= device->in_buff_size ) { // ---- new_tail +++ len ----
						dpram_memcpy( ( void* )skb->data, ( void* )( dpram_virtual_address + device->in_buff_addr + new_tail ), unread_raw_data_size );
						read_raw_bytes = unread_raw_data_size;

						if( logc_on ) {
							for( print_step = 0 ; print_step < read_raw_bytes ; print_step++ )
								printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + new_tail + print_step ) );
						}
						
					}
					else { // ++ len ---- new_tail ++
						//---- new_tail ++
						dpram_memcpy( ( void* )skb->data, ( void* )( dpram_virtual_address + device->in_buff_addr + new_tail ), device->in_buff_size - new_tail );
						read_raw_bytes = device->in_buff_size - new_tail;

						if( logc_on ) {
							for( print_step = 0 ; print_step < read_raw_bytes ; print_step++ )
								printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + new_tail + print_step ) );
						}
						
						// ++ len ----
						if( read_raw_bytes == device->in_buff_size - new_tail ) {
							dpram_memcpy( ( void* )( skb->data + read_raw_bytes ), ( void* )( dpram_virtual_address + device->in_buff_addr ), unread_raw_data_size -( device->in_buff_size - new_tail ) );
							read_raw_bytes += unread_raw_data_size -( device->in_buff_size - new_tail );

							if( logc_on ) {
								for( print_step = 0 ; print_step < ( unread_raw_data_size - ( device->in_buff_size - new_tail ) ) ; print_step++ )
									printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr + print_step ) );
							}
						}
					}

					unread_raw_data_size -= read_raw_bytes;
					read_bytes += read_raw_bytes;
				}
				else {
					dprintk( "%s(id: %u) is not running\n", dev->vn_dev.net->name, dev->id);

					return 0;
				}
			}

			if( unread_raw_data_size == 0 ) {
				gdprintk( "read 1 packet. tail : %d, read bytes : %d\n", tail, read_bytes );
				
				// EOF ( 0x7E ) Check
				read_with_verify( &eof, device->in_buff_addr 
					+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ), sizeof( eof ) );

				if( logb_on || logc_on ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->in_buff_addr 
							+ ( ( tail + ( u16 )read_bytes ) % device->in_buff_size ) ) );
				}
				
				if( eof != 0x7E ) {
					dprintk( "data 2nd EOF fault. EOF : %d, buff addr : %lu, tail : %d, head : %d\n", 
													eof, device->in_buff_addr, tail, head );

#if 0
					// Discard Invalid data
					write_with_verify( device->in_tail_addr, &head, sizeof( head ) );
	
					device->in_tail = head;

					if( dev->type == DEV_TYPE_SERIAL ) {
						//tty_buffer_free_all( dev->vs_dev.tty );
					}
					else if( dev->type == DEV_TYPE_NET ) {
						//kfree_skb( skb );
					}

					re_tail = 0;

					return 0;
#endif

				}

				re_tail = 0;

				read_bytes++;
			}
			else if( unread_raw_data_size < 0 ) {
				dprintk( "raw data read operations fault. unread raw : %lu, read raw : %d\n", 
													unread_raw_data_size, read_raw_bytes );

				unread_raw_data_size = 0;
				re_tail = 0;
			}
			else {
				dprintk( "cp -> ap buffer full. channel id : %d, raw data unread : %lu, read raw : %d\n", 
													hdr_id, unread_raw_data_size, read_raw_bytes );

				re_tail = tail + 5 + read_raw_bytes;
			}

			if( read_bytes > 0 ) {
				// Write in-out pointer
				new_tail = ( tail + ( u16 )read_bytes ) % device->in_buff_size;
				write_with_verify( device->in_tail_addr, &new_tail, sizeof( new_tail ) );

				if( logb_on || logc_on ) {
					printk( "<=%d\n", read_bytes );
				}

				device->in_tail = new_tail;

				if( dev->type == DEV_TYPE_SERIAL ) {
					tty_flip_buffer_push( dev->vs_dev.tty );
				}
				else if( dev->type == DEV_TYPE_NET ) {
					skb_put( skb, read_raw_bytes );

					skb->dev = dev->vn_dev.net;
					skb->protocol = __constant_htons( ETH_P_IP );

					netif_rx( skb );

					dev->vn_dev.stats.rx_packets++;
					dev->vn_dev.stats.rx_bytes += skb->len;
				}
			}
		}
	}
	
	//send interrupt mask
	if( irq_command & device->mask_req_ack ) {
		idprintk( "get request ack : 0x%x\n", irq_command );
			
		send_cmd = INT_NON_COMMAND( device->mask_res_ack );
		*g_pDpramMailboxBA = send_cmd;
	}

	return read_bytes;	
}

static int dpram_write( dpram_device_t *device, const unsigned char *buf, int len )  // Return num of written bytes
{
	int written_bytes = 0;
	u16 head, tail, next_head; // unsigned short
	int available = 0;
	u16 irq_mask = 0;
	u8 packet_len_h, packet_len_l;
	u16 packet_len;

	int print_step;

	if( oneway_dl_mode ) {
		return written_bytes;
	}

	if( !modem_init_done ) {
		return written_bytes;
	}

	gdprintk( "length : %d\n", len );
	
	// Get in-out pointer
	read_with_verify( &head, device->out_head_addr, sizeof( head ) );
	read_with_verify( &tail, device->out_tail_addr, sizeof( tail ) );
	
	available = ( head < tail ) ? tail - head : device->out_buff_size + tail - head;
	gdprintk( "head : %d, tail : %d, avail : %d\n", head, tail, available );
	
	if( available >= len ) {
		if( loga_on ) {
			if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
				printk( "[DPRAM] W-FMT-%d: ", len );
			}
		}
		if( logb_on || logc_on ) {
			if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
				printk( "[DPRAM] W-RAW-%d: ", len );
			}
		}
		
		if( ( head + len ) <= device->out_buff_size ) { // --- head ++++ len ---
			if( *buf == 0x7F ) {
				if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
					write_with_verify( device->out_buff_addr + head, ( void * )buf, 3 );
					write_without_verify( device->out_buff_addr + head + 3, ( void * )( buf + 3 ), len - 3 );
				}
				else {
					write_with_verify( device->out_buff_addr + head, ( void * )buf, 5 );
					write_without_verify( device->out_buff_addr + head + 5, ( void * )( buf + 5 ), len - 5 );
				}
			}
			else {
				write_without_verify( device->out_buff_addr + head, ( void * )buf, len );
			}
			written_bytes = len;

			if( *( buf + len - 1 ) == 0x7E ) {
				write_with_verify( device->out_buff_addr + head + written_bytes - 1, ( void * )( buf + len - 1 ), 1 );
			}
			else {
				dprintk( "End of patket is not 0x7E. EOF : %d\n", *( u8* )( buf + len - 1 ) );
			}

			if( loga_on ) {
				if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < written_bytes ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
				}
			}
			if( logb_on ) {
				if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < 5 ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
				}
			}
			if( logc_on ) {
				if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < written_bytes ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
				}
			}
		}
		else { // +++ len ---- head +++
			if( *buf == 0x7F ) {
				if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
					if( ( device->out_buff_size - head ) > 3 ) {
						write_with_verify( device->out_buff_addr + head, ( void * )buf, 3 );
						write_without_verify( device->out_buff_addr + head + 3, ( void * )( buf + 3 ), device->out_buff_size - head - 3 );
					}
					else {
						write_with_verify( device->out_buff_addr + head, ( void * )buf, device->out_buff_size - head );
					}
				}
				else {
					if( ( device->out_buff_size - head ) > 5 ) {
						write_with_verify( device->out_buff_addr + head, ( void * )buf, 5 );
						write_without_verify( device->out_buff_addr + head + 5, ( void * )( buf + 5 ), device->out_buff_size - head - 5 );
					}
					else {
						write_with_verify( device->out_buff_addr + head, ( void * )buf, device->out_buff_size - head );
					}
				}
			}
			else {
				write_without_verify( device->out_buff_addr + head, ( void * )buf, device->out_buff_size - head );
			}
			written_bytes = device->out_buff_size - head;

			if( loga_on ) {
				if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < written_bytes ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
				}
			}
			if( logb_on ) {
				if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
					if( written_bytes < 5 ) {
						for( print_step = 0 ; print_step < written_bytes ; print_step++ )
							printk( "%02x ...", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
					}
					else {
						for( print_step = 0 ; print_step < 5 ; print_step++ )
							printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
					}
				}
			}
			if( logc_on ) {
				if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < written_bytes ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + head + print_step ) );
				}
			}

			if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
				if( written_bytes < 3 ) {
					write_with_verify( device->out_buff_addr, ( void * )buf + written_bytes, 3 - written_bytes );
					write_without_verify( device->out_buff_addr + ( 3 - written_bytes ), ( void * )( buf + 3 ), len - 3 );
				}
				else {
					write_without_verify( device->out_buff_addr, ( void * )buf + written_bytes, len - written_bytes );
				}
			}
			else {
				if( written_bytes < 5 ) {
					write_with_verify( device->out_buff_addr, ( void * )buf + written_bytes, 5 - written_bytes );
					write_without_verify( device->out_buff_addr + ( 5 - written_bytes ), ( void * )( buf + 5 ), len - 5 );
				}
				else {
					write_without_verify( device->out_buff_addr, ( void * )buf + written_bytes, len - written_bytes );
				}
			}
			
			if( *( buf + len - 1 ) == 0x7E ) {
				write_with_verify( device->out_buff_addr +  len - written_bytes - 1, ( void * )( buf + len - 1 ), 1 );
			}
			else {
				dprintk( "End of patket is not 0x7E. EOF : %d\n", *( u8* )( buf + len - 1 ) );
			}
			
			written_bytes += len - written_bytes;

			if( loga_on ) {
				if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < ( written_bytes - ( device->out_buff_size - head ) ) ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + print_step ) );
				}
			}
			if( logc_on ) {
				if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
					for( print_step = 0 ; print_step < ( written_bytes - ( device->out_buff_size - head ) ) ; print_step++ )
						printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + print_step ) );
				}
			}
		}
		
		// Write in-out pointer		
		next_head = ( head + ( u16 )written_bytes ) % device->out_buff_size;

		packet_len_l = *( u8* )( dpram_virtual_address + device->out_buff_addr + ( ( head + 1 ) % device->out_buff_size ) );
		packet_len_h = *( u8* )( dpram_virtual_address + device->out_buff_addr + ( ( head + 2 ) % device->out_buff_size ) );
		packet_len = packet_len_h << 8 | packet_len_l;
		
		if( ( ( head + packet_len + 2 ) % device->out_buff_size ) != next_head ) {
			dprintk( "packet length is wrong. packet_len : %d, length : %d, head : %d, next_head : %d\n", packet_len, len, head, next_head );
		}
		
		write_with_verify( device->out_head_addr, &next_head, sizeof( next_head ) );

		device->out_head = next_head;
		device->out_tail = tail;

		if( loga_on ) {
			if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
				printk( "<=%d\n", written_bytes );
			}
		}
		if( logb_on ) {
			if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
				if( next_head == 0 ) {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + device->out_buff_size ) );
				}
				else {
					printk( "%02x ", *( u8* )( dpram_virtual_address + device->out_buff_addr + next_head - 1 ) );
				}
				printk( "<=%d\n", written_bytes );
			}
		}
		if( logc_on ) {
			if( device->in_head_addr == DPRAM_IN_RAW_HEAD_ADDR ) {
				printk( "<=%d\n", written_bytes );
			}
		}
		
		
#ifdef _LOOP_BACK
		// Write in-out pointer, modem read
		write_with_verify( device->out_tail_addr, &next_head, sizeof( next_head ) );

		// Modem read
		device->out_tail = next_head;
#endif
	}
	else {
		dprintk( "ap -> cp buffer full. addr : %lu, space : %d, data : %d\n", device->out_buff_addr, available, len );

		written_bytes = 0;
	}
	
#ifdef _LOOP_BACK
	gdprintk( "write loop back\n" );

	// Get in-out pointer
	read_with_verify( &head, device->in_head_addr, sizeof( head ) );
	read_with_verify( &tail, device->in_tail_addr, sizeof( tail ) );
	
	available = ( head < tail ) ? tail - head : device->in_buff_size + tail - head;
	
	if( available >= len ) {
		if( ( head + len ) <= device->in_buff_size ) { // --- head ++++ len ---
			write_without_verify( device->in_buff_addr + head, ( void * )buf, len );
		}
		else { // +++ len ---- head +++
			write_without_verify( device->in_buff_addr + head, ( void * )buf, device->in_buff_size - head );
			write_without_verify( device->in_buff_addr, ( void * )buf + ( device->in_buff_size - head ), len - ( device->in_buff_size - head ) );
		}
		
		// Write in-out pointer
		next_head = ( head + ( u16 )len ) % device->in_buff_size;
		write_with_verify( device->in_head_addr, &next_head, sizeof( next_head ) );
	}
#endif		
	//send interrupt mask
	irq_mask = INT_MASK_VALID;

	if( written_bytes > 0 ) irq_mask |= device->mask_send;
	if( written_bytes < len ) irq_mask |= device->mask_req_ack;

	write_without_verify( DPRAM_PDA_2_PHONE_INT_ADDR, &irq_mask, sizeof( irq_mask ) );
	
#ifdef _LOOP_BACK
	// Enque work queue
	if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
		read_workqueue_data->device = &dpram_table[ FORMAT_INDEX ];
		read_workqueue_data->irq_cmd = INT_MASK_VALID;
		if( !queue_work( dpram_wq, &read_workqueue_data->read_w ) ) { // enqueue work
			gdprintk( "already exist w-q\n" );
		}
	}
	else {
		read_workqueue_data->device = &dpram_table[ RAW_INDEX ];
		read_workqueue_data->irq_cmd = INT_MASK_VALID;
		if( !queue_work( dpram_wq, &read_workqueue_data->read_w ) ) { // enqueue work
			gdprintk( "already exist w-q\n" );
		}
	}
#endif
	
	//gdprintk( "finish written : %d, out head : %d, out tail ; %d\n", written_bytes, device->out_head, device->out_tail );

	return written_bytes;
}

static int dpram_access_external_mem( struct _param_external_mem* param )
{
	int ret = 0;

	if( oneway_dl_mode ) {
		return 0;
	}

	if( ( param->offset + param->size ) > DPRAM_SHARED_BANK_SIZE ) {
		dprintk( "wrong args offset : %d, size : %d\n", param->offset, param->size );

		return -1;
	}

	if( param->rw ) { // write
		write_without_verify( param->offset, param->addr, param->size );
	}
	else { // read
		read_without_verify( param->addr, param->offset, param->size );
	}

	return ret;
}

static int dpram_write_room( dpram_device_t *device )  // Return num of free size in write buffer
{
	int available = 0;
	u16 head, tail; //unsigned short

	gdprintk( "\n" );

	head = device->out_head;
	tail = device->out_tail;

	available = ( head < tail ) ? tail - head : device->out_buff_size + tail - head;

	return available;
}

static int dpram_chars_in_buffer( dpram_device_t *device )  // Return num of unread data size in write buffer
{
	int full = 0;
	u16 head, tail; // unsigned short

	gdprintk( "\n" );

	head = device->out_head;
	tail = device->out_tail;
	
	full = ( head >= tail ) ? head - tail : device->out_buff_size - tail + head;

	return full;
}


// Interrupt command

static void dpram_int_cmd_req_active( void )
{
	u16 int_command = INT_COMMAND( INT_CMD_RES_ACTIVE );

	gdprintk( "\n" );

	*g_pDpramMailboxBA = int_command;
}

static void dpram_int_cmd_error_display( void )
{
	char buf[ DPRAM_ERR_MSG_LEN ];
	unsigned long flags;
	int i;

	gdprintk( "\n" );

	modem_fatal_check = 1;
	
	memset( ( void * )buf, 0, sizeof( buf ) );
	buf[ 0 ] = '1';
	buf[ 1 ] = ' ';
	
	read_without_verify( ( buf + 2 ), DRPAM_MODEM_DEBUG_INFO_ADDR, DRPAM_MODEM_DEBUG_INFO_SIZE );

	dprintk( "[PHONE ERROR] ->> %s : ", buf );
	
	for( i = 0 ; i < DPRAM_ERR_MSG_LEN ; i++ )
		printk( "%02x ", *( u8* )( buf + i ) );
	printk( "\n" );

	local_irq_save( flags );
	memcpy( dpram_err_msg_buff, buf, DPRAM_ERR_MSG_LEN );
	dpram_err_msg_len = DPRAM_ERR_MSG_LEN;
	local_irq_restore( flags );

	wake_up_interruptible( &dpram_err_wait_q );
	kill_fasync( &dpram_err_async_q, SIGIO, POLL_IN );
}


// work queue

static void read_work_func( struct work_struct* read_w )
{
	int read_bytes = 0;
	u16 irq_cmd;
	
	struct dpram_read_workqueue_data* rwd 
		= container_of( read_w, struct dpram_read_workqueue_data, read_w );
	
	dpram_device_t *device = rwd->device;
	if( !device ) {
		dprintk( "get device fail" );

		return;
	}

	irq_cmd = rwd->irq_cmd;
	
	gdprintk( "\n" );

	gdprintk( "1. read data remain : %d\n", dpram_is_remain_read_data( device ) );

	read_bytes = dpram_read( device, irq_cmd );
	while( dpram_is_remain_read_data( device ) ) {
		read_bytes += dpram_read( device, irq_cmd );
	}
	
	gdprintk( "2. read data remain : %d\n", dpram_is_remain_read_data( device ) );

	if( device->in_head_addr == DPRAM_IN_FORMAT_HEAD_ADDR ) {
		phoneToPda_formatData += read_bytes;
		
		gdprintk( "format read : %d\n", read_bytes );
	}
	else {
		phoneToPda_rawData += read_bytes;
		
		gdprintk( "raw read : %d\n", read_bytes );
	}
}

static void res_ack_work_func( struct work_struct* res_ack_w )
{	
	struct dpram_res_ack_workqueue_data* reswd 
		= container_of( res_ack_w, struct dpram_res_ack_workqueue_data, res_ack_w );
	
	dpram_device_t *device = reswd->device;
	if( !device ) {
		dprintk( "get device fail" );

		return;
	}

	if( device && device->serial.tty ) {
		struct tty_struct* tty = device->serial.tty;

		if( ( tty->flags & ( 1 << TTY_DO_WRITE_WAKEUP ) ) && tty->ldisc.ops->write_wakeup ) {
			( tty->ldisc.ops->write_wakeup )( tty );
		}

		wake_up_interruptible( &tty->write_wait );
	}
}

static void dpram_noncommand( u16 irq_command  )
{
	u16 head, tail;
	u16 send_cmd;
	
	idprintk( "interrupt : 0x%04x\n", irq_command );

	irq_command &= ~INT_MASK_VALID;
	idprintk( "non command : 0x%04x\n", irq_command );

	read_without_verify( &head, DPRAM_IN_FORMAT_HEAD_ADDR, sizeof( head ) );
	read_without_verify( &tail, DPRAM_IN_FORMAT_TAIL_ADDR, sizeof( tail ) );
	if( head != tail ) {
		irq_command |= INT_MASK_DATA_FORMAT;
	}

	if( irq_command & INT_MASK_REQ_ACK_FORMAT ) {
		gdprintk( "got req ack format. tail : %d, head : %d\n", tail, head );

		if( tail == head ) {
			gdprintk( "got req ack format. but it's empty. tail : %d, head : %d\n", tail, head );
			
			send_cmd = INT_NON_COMMAND( INT_MASK_RES_ACK_FORMAT );
			*g_pDpramMailboxBA = send_cmd;
		}
	}

	read_without_verify( &head, DPRAM_IN_RAW_HEAD_ADDR, sizeof( head ) );
	read_without_verify( &tail, DPRAM_IN_RAW_TAIL_ADDR, sizeof( tail ) );
	if( head != tail ) {
		irq_command |= INT_MASK_DATA_RAW;
	}

	if( irq_command & INT_MASK_REQ_ACK_RAW ) {
		gdprintk( "got req ack raw. tail : %d, head : %d\n", tail, head );

		if( tail == head ) {
			gdprintk( "got req ack raw. but it's empty. tail : %d, head : %d\n", tail, head );
			
			send_cmd = INT_NON_COMMAND( INT_MASK_RES_ACK_RAW );
			*g_pDpramMailboxBA = send_cmd;
		}
	}

	if( irq_command & INT_MASK_DATA_FORMAT ) {
		wake_lock_timeout( &dpram_wake_lock, DPRAM_WAKELOCK_TIME_UNIT / 2 );
		
		read_workqueue_data->device = &dpram_table[ FORMAT_INDEX ];
		read_workqueue_data->irq_cmd = irq_command;
		if( !queue_work( dpram_wq, &read_workqueue_data->read_w ) ) { // enqueue work
			//gdprintk( "already exist w-q\n" );
		}
	}

	if( irq_command & INT_MASK_DATA_RAW ) {
		wake_lock_timeout( &dpram_wake_lock, 4 * DPRAM_WAKELOCK_TIME_UNIT );
		
		read_workqueue_data->device = &dpram_table[ RAW_INDEX ];
		read_workqueue_data->irq_cmd = irq_command;
		if( !queue_work( dpram_wq, &read_workqueue_data->read_w ) ) { // enqueue work
			//gdprintk( "already exist w-q\n" );
		}
	}

	if( irq_command & INT_MASK_RES_ACK_FORMAT ) {
		wake_lock_timeout( &dpram_wake_lock, DPRAM_WAKELOCK_TIME_UNIT / 2 );
		
		res_ack_workqueue_data->device = &dpram_table[ FORMAT_INDEX ];
		if( !queue_work( dpram_wq, &res_ack_workqueue_data->res_ack_w ) ) { // enqueue work
			//gdprintk( "already exist w-q\n" );
		}
	}

	if( irq_command & INT_MASK_RES_ACK_RAW ) {
		wake_lock_timeout( &dpram_wake_lock, 4 * DPRAM_WAKELOCK_TIME_UNIT );
		
		res_ack_workqueue_data->device = &dpram_table[ RAW_INDEX ];
		if( !queue_work( dpram_wq, &res_ack_workqueue_data->res_ack_w ) ) { // enqueue work
			//gdprintk( "already exist w-q\n" );
		}
	}
}

static void dpram_int_cmd_phone_start( void )
{
	u16 magic_code = 0x00aa;
	u16 init_end = INT_COMMAND( INT_CMD_INIT_END );
	u16 ac_code = 0;
	char buf[ DPRAM_ERR_MSG_LEN ];
	unsigned long flags;

	if( !phone_on ) {
		gdprintk( "phone not on yet\n" );

		return;
	}

	phone_initializing = 1;

	write_without_verify( DPRAM_ACCESS_ENABLE_ADDR, &ac_code, sizeof( ac_code ) );

	write_without_verify( DPRAM_MAGIC_CODE_ADDR, &magic_code, sizeof( magic_code ) );

	ac_code = 0x0001;
	write_without_verify( DPRAM_ACCESS_ENABLE_ADDR, &ac_code, sizeof( ac_code ) );

	*g_pDpramMailboxBA = init_end;
	dprintk( "send to onedram init end int : 0x%x\n", init_end );

	if( modem_reset_check ) {
		dprintk( "Phone already init. => Phone Self-Reset\n" );

		memset( ( void * )buf, 0, sizeof( buf ) );
		strcpy( buf, "9 $PHONE-RESET" );

		local_irq_save( flags );
		memcpy( dpram_err_msg_buff, buf, DPRAM_ERR_MSG_LEN );
		dpram_err_msg_len = DPRAM_ERR_MSG_LEN - 1;
		local_irq_restore( flags );

		wake_up_interruptible( &dpram_err_wait_q );
		kill_fasync( &dpram_err_async_q, SIGIO, POLL_IN );

		dprintk( "[PHONE ERROR] ->> %s : ", buf );
	}

	phone_initializing = 0;
	modem_init_done = 1;
	modem_reset_check = 1;
	phone_off_count = 0;
	modem_fatal_check = 0;
}


// Proc. Func.

static int dpram_proc( char* page, char** start, off_t off, int count, int* eof, void* data )
{
	char* p = page;
	int len;

	u16 in_interrupt = 0, out_interrupt = 0;

	int fih, fit, foh, fot;
	int rih, rit, roh, rot;
	int sem = modem_init_done;

	char buf[ DPRAM_ERR_MSG_LEN ];
	unsigned long flags;

	if( oneway_dl_mode ) {
		return 0;
	}

	gdprintk( "\n" );

	fih = dpram_table[ FORMAT_INDEX ].in_head;
	fit = dpram_table[ FORMAT_INDEX ].in_tail;
	foh = dpram_table[ FORMAT_INDEX ].out_head;
	fot = dpram_table[ FORMAT_INDEX ].out_tail;
	rih = dpram_table[ RAW_INDEX ].in_head;
	rit = dpram_table[ RAW_INDEX ].in_tail;
	roh = dpram_table[ RAW_INDEX ].out_head;
	rot = dpram_table[ RAW_INDEX ].out_tail;

	in_interrupt = *g_pDpramMailboxAB;
	out_interrupt = *g_pDpramMailboxBA;

	memset( ( void* )buf, '\0', DPRAM_ERR_MSG_LEN );
	local_irq_save( flags );
	memcpy( buf, dpram_err_msg_buff, DPRAM_ERR_MSG_LEN - 1 );
	local_irq_restore( flags );
	
	p += sprintf( p,
			"-------------------------------------\n"
			"| NAME\t\t\t| VALUE\n"
			"-------------------------------------\n"
			"| Modem Init\t\t| %d\n"
			"-------------------------------------\n"
			"| FMT PHONE->PDA HEAD\t| %d\n"
			"| FMT PHONE->PDA TAIL\t| %d\n"
			"| FMT PDA->PHONE HEAD\t| %d\n"
			"| FMT PDA->PHONE TAIL\t| %d\n"
			"-------------------------------------\n"
			"| RAW PHONE->PDA HEAD\t| %d\n"
			"| RAW PHONE->PDA TAIL\t| %d\n"
			"| RAW PDA->PHONE HEAD\t| %d\n"
			"| RAW PDA->PHONE TAIL\t| %d\n"
			"-------------------------------------\n"
			"| PDA->PHONE FMT   \t| %lu\n"
			"| PHONE->PDA FMT   \t| %lu\n"
			"| PDA->PHONE RAW   \t| %lu\n"
			"| PHONE->PDA RAW   \t| %lu\n"
			"-------------------------------------\n"
			"| PHONE->PDA MAILBOX\t| 0x%04x\n"
			"| PDA->PHONE MAILBOX\t| 0x%04x\n"
			"-------------------------------------\n"
			"| LAST PHONE ERR MSG\t| %s\n"
			"| PHONE ACTIVE\t\t| %s\n"
			"| DPRAM INT Level\t| %d\n"
			"-------------------------------------\n",
			sem,
			fih, fit, foh, fot,
			rih, rit, roh, rot,
			pdaToPhone_formatData, phoneToPda_formatData,
			pdaToPhone_rawData, phoneToPda_rawData,
			in_interrupt, out_interrupt,
			( buf[ 0 ] != '\0' ? buf : "NONE" ),
			( gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) ? "ACTIVE" : "INACTIVE"),
			gpio_get_value( OMAP_GPIO_INT_ONEDRAM_AP )
	);

	len = (p - page) - off;
	if (len < 0) {
		len = 0;
	}

	*eof = (len <= count) ? 1 : 0;
	*start = page + off;

	return len;
}

static int dpram_loga_proc( char* page, char** start, off_t off, int count, int* eof, void* data )
{
	char* p = page;
	int len;
	
	gdprintk( "\n" );

	if( loga_on ) loga_on = 0;
	else loga_on = 1;

	dprintk( "loga : %d\n", loga_on );

	len = (p - page) - off;
	if (len < 0) {
		len = 0;
	}

	*eof = (len <= count) ? 1 : 0;
	*start = page + off;

	return len;
}

static int dpram_logb_proc( char* page, char** start, off_t off, int count, int* eof, void* data )
{
	char* p = page;
	int len;
	
	gdprintk( "\n" );

	if( logb_on ) logb_on = 0;
	else logb_on = 1;

	dprintk( "logb : %d\n", logb_on );

	len = (p - page) - off;
	if (len < 0) {
		len = 0;
	}

	*eof = (len <= count) ? 1 : 0;
	*start = page + off;

	return len;
}

static int dpram_logc_proc( char* page, char** start, off_t off, int count, int* eof, void* data )
{
	char* p = page;
	int len;
	
	gdprintk( "\n" );

	if( logc_on ) logc_on = 0;
	else logc_on = 1;

	dprintk( "logc : %d\n", logc_on );

	len = (p - page) - off;
	if (len < 0) {
		len = 0;
	}

	*eof = (len <= count) ? 1 : 0;
	*start = page + off;

	return len;
}


//Multipdp Func.

static inline struct pdp_info* pdp_get_serdev( const char* name )
{
	int slot;
	struct pdp_info* dev;

	gdprintk( "\n" );

	for( slot = 0 ; slot < MAX_PDP_CONTEXT ; slot++ ) {
		dev = pdp_table[ slot ];
		if( dev && dev->type == DEV_TYPE_SERIAL && strcmp( name, dev->vs_dev.tty_name ) == 0 ) {
			return dev;
		}
	}

	return NULL;
}

static inline struct pdp_info* pdp_remove_dev( u8 id )
{
	int slot;
	struct pdp_info* dev;

	gdprintk( "\n" );

	for( slot = 0 ; slot < MAX_PDP_CONTEXT ; slot++ ) {
		if( pdp_table[ slot ] && pdp_table[ slot ]->id == id ) {
			dev = pdp_table[ slot ];
			pdp_table[ slot ] = NULL;

			return dev;
		}
	}

	return NULL;
}

static int pdp_mux( struct pdp_info* dev, const void* data, size_t len )
{
	int ret;
	size_t nbytes;
	u8* tx_buf;
	struct pdp_hdr* hdr;
	const u8* buf;

	gdprintk( "\n" );

	tx_buf = dev->tx_buf;
	hdr = ( struct pdp_hdr* )( tx_buf + 1 );
	buf = data;

	hdr->id = dev->id;
	hdr->control = 0;

	while( len ) {
		if( len > MAX_PDP_DATA_LEN ) {
			nbytes = MAX_PDP_DATA_LEN;
		} else {
			nbytes = len;
		}
		hdr->len = nbytes + sizeof( struct pdp_hdr );

		tx_buf[ 0 ] = 0x7F;

		memcpy( tx_buf + 1 + sizeof( struct pdp_hdr ), buf, nbytes );

		tx_buf[ 1 + hdr->len ] = 0x7E;

		wake_lock_timeout( &dpram_wake_lock, 4 * DPRAM_WAKELOCK_TIME_UNIT );
		
		ret = dpram_write( &dpram_table[ RAW_INDEX ], tx_buf, hdr->len + 2 );
		gdprintk( "raw written : %d\n", ret );
		if( ret < 0 ) {
			dprintk( "dpram write fail : %d\n", ret );

			return ret;
		}
		else if( ret == 0 ) {
			gdprintk( "dpram write nothing : %d\n", ret );
			
			nbytes = 0;
		}

		pdaToPhone_rawData += ret;

		buf += nbytes;
		len -= nbytes;
	}

	return 0;
}

static int vs_open( struct tty_struct* tty, struct file* flip )
{
	struct pdp_info* dev;

	gdprintk( "\n" );

	dev = pdp_get_serdev( tty->driver->name );
	if( dev == NULL ) {
		dprintk( "pdp get serdev fault\n" );
		
		return -ENODEV;
	}

	switch( dev->id ) {
		case 1:
			fp_vsCSD = 1;
			break;
		case 2:
			fp_vsAUDIO = 1;
			break;
		case 3:
			fp_vsCMD = 1;
			break;
		case 7:
			fp_vsCDMA = 1;
			break;
		case 9:
			fp_vsTRFB = 1;
			break;
		case 25:
			fp_vsDUNATC = 1;
			break;
		case 26:
			fp_vsDUNDATA = 1;
			break;
		case 27:
			fp_vsCIQ = 1;
			break;
	}

	tty->driver_data = ( void* )dev;
	tty->low_latency = 1;
	//dev->vs_dev.tty = tty;
	dev->vs_dev.tty = tty_kref_get( tty );
	
	dprintk( "%s, refcount : %d\n", tty->driver->name, atomic_read( &tty->kref.refcount ) ); 
	//dprintk( "%s, open\n", tty->driver->name ); 

	return 0;
}

static void vs_close( struct tty_struct* tty, struct file* flip)
{
	struct pdp_info* dev;

	gdprintk( "\n" );

	dev = pdp_get_serdev( tty->driver->name );
	if( !dev ) {
		dprintk( "pdp get serdev fail\n" );
		
		return;
	}

	switch( dev->id ) {
		case 1:
			fp_vsCSD = 0;
			break;
		case 2:
			fp_vsAUDIO = 0;
			break;
		case 3:
			fp_vsCMD = 0;
			break;
		case 7:
			fp_vsCDMA = 0;
			break;
		case 9:
			fp_vsTRFB = 0;
			break;
		case 25:
			fp_vsDUNATC = 0;
			break;
		case 26:
			fp_vsDUNDATA = 0;
			break;
		case 27:
			fp_vsCIQ = 0;
			break;
	}

	tty_kref_put( tty );

	dprintk( "%s, refcount : %d\n", tty->driver->name, atomic_read( &tty->kref.refcount ) ); 
	//dprintk( "%s, close\n", tty->driver->name );
}

static int vs_write( struct tty_struct* tty, const unsigned char* buf, int count )
{
	int ret;

	struct pdp_info* dev = ( struct pdp_info* )tty->driver_data;

	gdprintk( "\n" );

	ret = pdp_mux( dev, buf, count );
	if( ret == 0 ) {
		ret = count;
	}

	return ret;
}

static int vs_write_room( struct tty_struct* tty )
{
	gdprintk( "\n" );
	
	return 8192 * 2;
}

static int vs_ioctl( struct tty_struct* tty, struct file* file, unsigned int cmd, unsigned long arg )
{
	gdprintk("cmd : %d\n", cmd );
	
	return -ENOIOCTLCMD;
}

static int vs_chars_in_buffer( struct tty_struct* tty )
{
	gdprintk( "\n" );
	
	return 0;
}

static struct tty_operations multipdp_tty_ops = {
	.open = vs_open,
	.close = vs_close,
	.write = vs_write,
	.write_room = vs_write_room,
	.ioctl = vs_ioctl,
	.chars_in_buffer = vs_chars_in_buffer,

	// Add more operations
};

static struct tty_driver* get_tty_driver_by_id( struct pdp_info* dev )
{
	int index = 0;

	switch( dev->id ) {
		case 1:
			index = 0;
			break;
		case 7:
			index = 1;
			break;
		case 9:
			index = 2;
			break;
		case 27:
			index = 3;
			break;
		case 2:			// VT Audio
			index = 4;
			break;
		case 3:			// VT Command
			index = 5;
			break;
		case 25:			// DUN ATC
			index = 6;
			break;
		case 26:			// DUN Data
			index = 7;
			break;
		default:
			index = 0;
	}

	return &dev->vs_dev.tty_driver[ index ];
}

static int get_minor_start_index( int id )
{
	int start = 0;

	switch( id ) {
		case 1:
			start = 0;
			break;
		case 7:
			start = 1;
			break;
		case 9:
			start = 2;
			break;
		case 27:
			start = 3;
			break;
		case 2:			// VT Audio
			start = 4;
			break;
		case 3:			// VT Command
			start = 5;
			break;
		case 25:			// DUN ATC
			start = 6;
			break;
		case 26:			// DUN Data
			start = 7;
			break;
		default:
			start = 0;
	}

	return start;
}

static int vs_add_dev( struct pdp_info* dev )
{
	struct tty_driver* tty_d;

	gdprintk( "\n" );

	tty_d = get_tty_driver_by_id( dev );
	if( !tty_d ) {
		dprintk( "tty driver is NULL\n" );

		return -1;
	}

	tty_d->magic = TTY_DRIVER_MAGIC;
	tty_d->driver_name = "multipdp";
	tty_d->name = dev->vs_dev.tty_name;
	tty_d->major = CSD_MAJOR_NUM;
	tty_d->minor_start = get_minor_start_index( dev->id );
	tty_d->num = 1;
	tty_d->type = TTY_DRIVER_TYPE_SERIAL;
	tty_d->subtype = SERIAL_TYPE_NORMAL;
	tty_d->flags = TTY_DRIVER_REAL_RAW;
	kref_init( &tty_d->kref );
	tty_d->ttys = dev->vs_dev.tty_table; // 2.6 kernel porting
	tty_d->termios	= dev->vs_dev.termios;
	tty_d->termios_locked = dev->vs_dev.termios_locked;

	tty_set_operations( tty_d, &multipdp_tty_ops );

	gdprintk( "%s, refcount : %d\n", tty_d->name, atomic_read( &tty_d->kref.refcount ) );

	return tty_register_driver( tty_d );
}

static void vs_del_dev( struct pdp_info* dev )
{
	struct tty_driver* tty_d = NULL;

	gdprintk( "\n" );

	tty_d = get_tty_driver_by_id( dev );
	tty_unregister_driver( tty_d );
}


 // Virtual Network Interface functions

static int vnet_open( struct net_device* net )
{
	int ret = 0;
	struct pdp_info* dev = ( struct pdp_info* )net->ml_priv;

	dprintk( "vnet open\n" );

	INIT_WORK( &dev->vn_dev.xmit_task, NULL );
	netif_start_queue( net );

	return ret;
}

static int vnet_stop( struct net_device* net )
{
	int ret = 0;
	struct pdp_info* dev = ( struct pdp_info*)net->ml_priv;

	dprintk( "vnet stop\n" );
	
	netif_stop_queue( net );
	cancel_work_sync( &dev->vn_dev.xmit_task );

	return ret;
}

static void vnet_defer_xmit( struct work_struct* data )
{
	int ret = 0;

	struct sk_buff* skb = ( struct sk_buff* )workqueue_data;
	struct net_device* net = ( struct net_device* )skb->dev;
	struct pdp_info *dev = ( struct pdp_info* )net->ml_priv;
	
	gdprintk( "vnet defer xmit\n" );

	mutex_lock( &pdp_lock );
    
	ret = pdp_mux( dev, skb->data, skb->len );

	if( ret < 0 ) {
		dev->vn_dev.stats.tx_dropped++;
	}
	
	else {
		net->trans_start = jiffies;
		dev->vn_dev.stats.tx_bytes += skb->len;
		dev->vn_dev.stats.tx_packets++;
	}

	dev_kfree_skb_any( skb );
	netif_wake_queue( net );

	vnet_start_xmit_flag = 0; 
	mutex_unlock( &pdp_lock );
}

static int vnet_start_xmit( struct sk_buff* skb, struct net_device* net )
{
	struct pdp_info *dev = (struct pdp_info *)net->ml_priv;

#ifdef USE_LOOPBACK_PING
	int ret;
	struct sk_buff* skb2;
	struct icmphdr* icmph;
	struct iphdr* iph;
#endif

	gdprintk( "vnet start xmit\n" );

#ifdef USE_LOOPBACK_PING
	dev->vn_dev.stats.tx_bytes += skb->len;
	dev->vn_dev.stats.tx_packets++;

	skb2 = alloc_skb( skb->len, GFP_ATOMIC );
	if( skb2 == NULL ) {
		dprintk( "alloc_skb() failed.\n" );
		dev_kfree_skb_any( skb );
		
		return -ENOMEM;
	}

	memcpy( skb2->data, skb->data, skb->len );
	skb_put( skb2, skb->len );
	dev_kfree_skb_any( skb );

	icmph = ( struct icmphdr* )( skb2->data + sizeof( struct iphdr ) );
	iph = ( struct iphdr* )skb2->data;

	icmph->type = __constant_htons( ICMP_ECHOREPLY );

	ret = iph->daddr;
	iph->daddr = iph->saddr;
	iph->saddr = ret;
	iph->check = 0;
	iph->check = ip_fast_csum( ( unsigned char* )iph, iph->ihl );

	skb2->dev = net;
	skb2->protocol = __constant_htons( ETH_P_IP );

	netif_rx( skb2 );

	dev->vn_dev.stats.rx_packets++;
	dev->vn_dev.stats.rx_bytes += skb->len;
#else
	if( vnet_start_xmit_flag != 0 ) {
		gdprintk( "vnet_start_xmit() return -EAGAIN \n" );
		
		return NETDEV_TX_BUSY;
	}
	vnet_start_xmit_flag = 1; 
	workqueue_data = ( unsigned long )skb;
	
	PREPARE_WORK( &dev->vn_dev.xmit_task, vnet_defer_xmit );
	schedule_work( &dev->vn_dev.xmit_task );
	netif_stop_queue( net );
#endif

	return NETDEV_TX_OK;
}

static struct net_device_stats *vnet_get_stats(struct net_device *net)
{
	struct pdp_info* dev = ( struct pdp_info* )net->ml_priv;

	return &dev->vn_dev.stats;
}

static void vnet_tx_timeout(struct net_device *net)
{
	struct pdp_info* dev = ( struct pdp_info* )net->ml_priv;

	net->trans_start = jiffies;
	dev->vn_dev.stats.tx_errors++;
	netif_wake_queue( net );
}

static void vnet_setup( struct net_device* dev )
{
	dev->open = vnet_open;
	dev->stop = vnet_stop;
	dev->hard_start_xmit = vnet_start_xmit;
	dev->get_stats = vnet_get_stats;
	dev->tx_timeout = vnet_tx_timeout;
	dev->type = ARPHRD_PPP;
	dev->hard_header_len 	= 0;
	dev->mtu = MAX_PDP_DATA_LEN;
	dev->addr_len = 0;
	dev->tx_queue_len = 1000;
	dev->flags = IFF_POINTOPOINT | IFF_NOARP | IFF_MULTICAST;
	dev->watchdog_timeo	= 40 * HZ;
}

static struct net_device *vnet_add_dev( void* priv )
{
	int ret;
	struct net_device* dev;

	gdprintk( "vnet add dev\n" );
   
	dev = alloc_netdev( 0, "pdp%d", vnet_setup );
	if( dev == NULL ) {
		dprintk( "out of memory\n" );
		
		return NULL;
	}
	
	dev->ml_priv	= priv;
	
	ret = register_netdev( dev );
	if( ret != 0 ) {
		dprintk( "register_netdevice failed: %d\n", ret );
		kfree( dev );
		
		return NULL;
	}

	return dev;
}

static void vnet_del_dev( struct net_device* net )
{
	unregister_netdev( net );
	kfree( net );
}

static inline struct pdp_info* pdp_get_dev( u8 id )
{
	int slot;

	gdprintk( "\n" );

	for( slot = 0 ; slot < MAX_PDP_CONTEXT ; slot++ ) {
		if( pdp_table[ slot ] && pdp_table[ slot ]->id == id ) {
			return pdp_table[ slot ];
		}
	}

	return NULL;
}

static inline int pdp_add_dev( struct pdp_info* dev )
{
	int slot;

	gdprintk( "\n" );

	if( pdp_get_dev( dev->id ) ) {
		dprintk( "pdp get dev fail\n" );
		
		return -EBUSY;
	}

	for( slot = 0 ; slot < MAX_PDP_CONTEXT ; slot++ ) {
		if( pdp_table[ slot ] == NULL ) {
			pdp_table[ slot ] = dev;

			return slot;
		}
	}

	return -ENOSPC;
}

static int pdp_activate( pdp_arg_t* pdp_arg, unsigned type, unsigned flags )
{
	int ret = 0;
	struct pdp_info* dev;
	struct net_device *net;
	struct tty_driver* tty_d;

	gdprintk( "id : %d\n", pdp_arg->id );

	dev = kmalloc( sizeof( struct pdp_info ) + MAX_PDP_PACKET_LEN, GFP_KERNEL );
	if( dev == NULL ) {
		dprintk( "out of memory\n" );

		return -ENOMEM;
	}

	memset( dev, 0, sizeof( struct pdp_info ) );

	if( type == DEV_TYPE_NET ) dev->id = pdp_arg->id + g_adjust;
	else dev->id = pdp_arg->id;

	gdprintk( "PDP ACTIVATE id : %d\n", dev->id );
	
	dev->type = type;
	dev->flags = flags;
	dev->tx_buf = ( u8* )( dev + 1 );

	if( type == DEV_TYPE_SERIAL ) {
		init_MUTEX( &dev->vs_dev.write_lock );

		strcpy( dev->vs_dev.tty_name, pdp_arg->ifname );

		ret = vs_add_dev( dev );
		if( ret < 0 ) {
			dprintk( "vs add device fail : %d\n", ret );
			
			kfree( dev );

			return ret;
		}

		mutex_lock( &pdp_lock );
		
		ret = pdp_add_dev( dev );
		if( ret < 0) {
			dprintk( "pdp add dev fail\n" );

			mutex_unlock( &pdp_lock );
			vs_del_dev( dev );
			kfree( dev );\
			
			return ret;
		}

		mutex_unlock( &pdp_lock );

		tty_d = get_tty_driver_by_id( dev );
		gdprintk( "%s ( id : %u ) serial device is created\n", tty_d->name, dev->id );
	}
	else if( type == DEV_TYPE_NET ) {
		gdprintk( "try to activate network.\n" );

		net = vnet_add_dev( ( void * )dev );
		if( net == NULL ) {
			dprintk( "vnet add dev fail\n" );

			kfree( dev );
			
			return -ENOMEM;
		}

		dev->vn_dev.net = net;
		strcpy( pdp_arg->ifname, net->name );

		mutex_lock( &pdp_lock );
		ret = pdp_add_dev( dev );
		if( ret < 0 ) {
			dprintk( "pdp add dev fail\n" );
			
			mutex_unlock( &pdp_lock );
			vnet_del_dev( dev->vn_dev.net );
			kfree( dev );
			
			return ret;
		}
		mutex_unlock( &pdp_lock );

		dprintk( "%s (id: %u) network device created\n", net->name, dev->id );
	}

	return 0;
}

static int pdp_deactivate( pdp_arg_t *pdp_arg, int force )
{
	int ret = 0;
	struct pdp_info* dev = NULL;

	dprintk( "PDP Deactivate id : %d\n", pdp_arg->id );

	mutex_lock( &pdp_lock );

	if( pdp_arg->id == 1 ) {
		dprintk( "Channel ID is 1, we will remove the network device (pdp) of channel ID: %d.\n", pdp_arg->id + g_adjust );
	}
	else {
		dprintk( "Channel ID: %d\n", pdp_arg->id );
	}

	pdp_arg->id = pdp_arg->id + g_adjust;
	dprintk( "ID is adjusted, new ID: %d\n", pdp_arg->id );

	dev = pdp_get_dev( pdp_arg->id );
	if( dev == NULL ) {
		dprintk( "not found id: %u\n", pdp_arg->id );
		mutex_unlock( &pdp_lock );
		
		return -EINVAL;
	}
	if( !force && dev->flags & DEV_FLAG_STICKY ) {
		dprintk( "sticky id: %u\n", pdp_arg->id );
		mutex_unlock( &pdp_lock );
		
		return -EACCES;
	}

	pdp_remove_dev( pdp_arg->id );
	mutex_unlock( &pdp_lock );

	if( dev->type == DEV_TYPE_NET ) {
		dprintk( "%s(id: %u) network device removed\n", dev->vn_dev.net->name, dev->id );
		vnet_del_dev( dev->vn_dev.net );
	}
	else if( dev->type == DEV_TYPE_SERIAL ) {
		struct tty_driver* tty_driver = get_tty_driver_by_id( dev );

		dprintk( "%s(id: %u) serial device removed\n",	tty_driver->name, dev->id );
		vs_del_dev( dev );
	}
	
	kfree(dev);

	return ret;
}

static int pdp_adjust( const int adjust )
{
	int ret = 0;
	
	gdprintk( "PDP ADJUST adjust : %d\n", adjust );
	
	g_adjust = adjust;
	
	return ret;
}

// Multipdp File Operations

static int multipdp_ioctl( struct inode* inode, struct file* file, unsigned int cmd, unsigned long arg )
{
	int ret, adjust;
	pdp_arg_t pdp_arg;

	gdprintk("cmd : 0x%x\n", cmd );

	switch( cmd ) {
		case HN_PDP_ACTIVATE :
			if( copy_from_user( &pdp_arg, ( void * )arg, sizeof( pdp_arg ) ) ) {
				dprintk("copy_from_user error\n" );
				
				return -EFAULT;
			}
			
			ret = pdp_activate( &pdp_arg, DEV_TYPE_NET, 0 );
			if( ret < 0 ) {
				dprintk("pdp activate error : %d\n", ret );
				
				return ret;
			}
			
			return copy_to_user( ( void * )arg, &pdp_arg, sizeof( pdp_arg ) );

		case HN_PDP_DEACTIVATE :
			if( copy_from_user( &pdp_arg, ( void * )arg, sizeof( pdp_arg ) ) ) {
				dprintk("copy_from_user error\n" );

				return -EFAULT;
			}
			
			return pdp_deactivate( &pdp_arg, 0 );

		case HN_PDP_ADJUST :
			if( copy_from_user( &adjust, ( void * )arg, sizeof( int ) ) ) {
				dprintk("copy_from_user error\n" );

				return -EFAULT;
			}
			
			return pdp_adjust( adjust );

		case HN_PDP_TXSTART :
			pdp_tx_flag = 0;

			return 0;
			
		case HN_PDP_TXSTOP :
			pdp_tx_flag = 1;

			return 0;

		case HN_PDP_CSDSTART :
			pdp_csd_flag = 0;

			return 0;
			
		case HN_PDP_CSDSTOP :
			pdp_csd_flag = 1;

			return 0;    
	}

	return -EINVAL;
}


// Dpram Err Driver File Operations

static int dpram_err_read( struct file* flip, char* buf, size_t count, loff_t* ppos )
{
	DECLARE_WAITQUEUE( wait, current );

	unsigned long flags;
	ssize_t ret;
	size_t ncopy;

	gdprintk( "\n" );

	add_wait_queue( &dpram_err_wait_q, &wait );
	set_current_state( TASK_INTERRUPTIBLE );

	while( 1 ) {
		local_irq_save( flags );

		if( dpram_err_msg_len ) {
			ncopy = min( count, dpram_err_msg_len );

			if( copy_to_user( buf, dpram_err_msg_buff, ncopy ) ) {
				dprintk( "copy err msg to user fail\n" );

				ret = -EFAULT;
			}
			else {
				dprintk( "copy err msg to user done\n" );
				
				ret = ncopy;
			}

			dpram_err_msg_len = 0;

			local_irq_restore( flags );

			break;
		}
		
		local_irq_restore( flags );

		if( flip->f_flags & O_NONBLOCK ) {
			ret = -EAGAIN;

			break;
		}

		if( signal_pending( current ) ) {
			ret = -ERESTARTSYS;

			break;
		}

		schedule();
	}

	set_current_state( TASK_RUNNING );
	remove_wait_queue( &dpram_err_wait_q, &wait );

	return ret;
}

static int dpram_err_fasync( int fd, struct file* flip, int mode )
{
	gdprintk( "\n" );

	return fasync_helper( fd, flip, mode, &dpram_err_async_q );
}

static unsigned int dpram_err_poll( struct file* flip, struct poll_table_struct* wait )
{
	gdprintk( "\n" );

	poll_wait( flip, &dpram_err_wait_q, wait );

	return ( ( dpram_err_msg_len ) ? ( POLLIN | POLLRDNORM ) : 0 );
}


// tty driver file operations

static int dpram_tty_open( struct tty_struct *tty, struct file *file )
{
	int ret = 0;
	dpram_device_t *device = &dpram_table[ tty->index ];

	gdprintk( "\n" );

	down( &device->serial.sem ); // Try to get semaphore

	device->serial.tty = tty;
	device->serial.open_count++;

	if( device->serial.open_count > 1 ) { // Managing device open count
		device->serial.open_count--;

		up( &device->serial.sem );

		return -EBUSY;
	}

	up( &device->serial.sem );

	tty->driver_data = ( void * )device; // Register device to tty driver
	tty->low_latency = 1;
		// If the tty driver can accept data at very high rates, 
		//  the tty->low_latency flag should be set,
		//   which causes teh call to tty_flip_buffer_push 
		//    to be immediately executed when called.

	gdprintk( "Done index : %d\n", tty->index );

	gdprintk( "finish : %d\n", ret );

	return ret;
}

static void dpram_tty_close( struct tty_struct *tty, struct file *file )
{
	dpram_device_t *device = ( dpram_device_t * )tty->driver_data;

	gdprintk( "\n" );

	if( device && ( device == &dpram_table[ tty->index ] ) ) {
		down( &device->serial.sem ); // Try to get semaphore

		device->serial.open_count--; // Managing device count
		device->serial.tty = NULL;

		up( &device->serial.sem );

		gdprintk( "Done index : %d\n", tty->index );
	}
}

static int dpram_tty_write( struct tty_struct *tty, const unsigned char *buffer, int count ) // Return num of written bytes
{
	int written_bytes = 0;

	dpram_device_t *device = ( dpram_device_t * )tty->driver_data;
	if( !device ) {			// No device to write
		dprintk( "no device to write\n" );

		return 0;
	}

	written_bytes = dpram_write( device, buffer, count ); // Return num of written bytes
	if( written_bytes < 0 ) {
		dprintk( "dpram write fail : %d\n", written_bytes );

		return written_bytes;
	}

	pdaToPhone_formatData += written_bytes;

	gdprintk( "format written : %d\n", written_bytes );
	
	return written_bytes;
}

static int dpram_tty_write_room( struct tty_struct *tty ) // The function that indicates how much of the buffer is free
{
	int available = 0;

	dpram_device_t *device = ( dpram_device_t * )tty->driver_data;
	if( !device ) {			// No device to get avail.
		dprintk( "no device\n" );

		return 0;
	}

	available = dpram_write_room( device );

	gdprintk( "avail : %d\n", available );

	return available;
}

static int dpram_tty_ioctl( struct tty_struct *tty, struct file *file, unsigned int cmd, unsigned long arg )
{
	int ret = 0;
	unsigned int val;
	struct _param_external_mem param;

	dprintk( "dpram ioctl. cmd : 0x%04x\n", cmd );
	
	switch( cmd ) {
		case TCGETS :
			ret = -ENOIOCTLCMD;
			break;

		case TCSETS :
			ret = -ENOIOCTLCMD;
			break;
			
		case DPRAM_PHONE_ON :
			dpram_phone_on();
			break;

		case DPRAM_PHONE_OFF :
			dprintk( "Phone off command - not support\n" );
			break;

		case DPRAM_PHONE_RESET :
			schedule_work( &modem_reset );
			
			break;
			
		case DPRAM_PHONE_GETSTATUS :
			val = gpio_get_value( OMAP_GPIO_PHONE_ACTIVE );
			dprintk( "Phone get status : %d\n", val );

			ret = copy_to_user( ( unsigned int* )arg, &val, sizeof( val ) );
			break;

		case DPRAM_PHONE_RAMDUMP_ON :
			ret = dpram_phone_ramdump_on();
			
			break;

		case DPRAM_PHONE_RAMDUMP_OFF :
			ret = dpram_phone_ramdump_off();
			
			break;

		case DPRAM_EXTRA_MEM_RW :
			val = copy_from_user( ( void* )&param, ( void* )arg, sizeof( param ) );

			if( dpram_access_external_mem( &param ) < 0 ) {
				dprintk( "access external memory fail\n" );

				return -1;
			}

			if( !param.rw ) { // read
				ret = copy_to_user( ( unsigned long* )arg, &param, sizeof( param ) );
			}
			break;

		case DPRAM_ALL_STOP :
			if( oneway_dl_mode ) {
				return ret;
			}
			
			oneway_dl_mode = 1;

			wake_lock_timeout( &dpram_wake_lock, 10 * DPRAM_WAKELOCK_TIME_UNIT );
			
			gpio_set_value( OMAP_GPIO_FONE_ON, 1 );
			msleep( 1100 );
			gpio_set_value( OMAP_GPIO_FONE_ON, 0 );
			gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );

			msleep( 8000 );

			dpram_driver_all_stop();

			gdprintk("dpram all stop : %d\n", cmd );
			
			break;

		default :
			dprintk("unknown cmd : %d\n", cmd );
			
			ret = -ENOIOCTLCMD;
			break;
	}

	gdprintk( "finish : %d\n", ret );

	return ret;
}

static int dpram_tty_chars_in_buffer( struct tty_struct *tty ) // The function that indicates how much of the buffer is full of data
{
	int full = 0;

	dpram_device_t *device = ( dpram_device_t * )tty->driver_data;
	if( !device ) {			// No device to get full.
		dprintk( "no device\n" );

		return 0;
	}

	full = dpram_chars_in_buffer( device );
	
	gdprintk( "finish : %d\n", full );

	return full;
}

static void dpram_tty_set_termios( struct tty_struct *tty, struct ktermios *old_termios )
{
	gdprintk( "\n" );
}

static int dpram_tty_tiocmget(struct tty_struct *tty, struct file *file)
{
	gdprintk( "\n" );

	return 0;
}

static int dpram_tty_tiocmset(struct tty_struct *tty, struct file *file, unsigned int set, unsigned int clear)
{
	gdprintk( "\n" );

	return 0;
}

// Struct of file operations of drivers

static struct file_operations multipdp_fops = {
	.owner = THIS_MODULE,
	.ioctl = multipdp_ioctl,
	.llseek = no_llseek,

	// Add more operations
};

static struct file_operations dpram_err_operations = {
	.owner = THIS_MODULE,
	.read = dpram_err_read,
	.fasync = dpram_err_fasync,
	.poll = dpram_err_poll,
	.llseek = no_llseek,

	// Add more operations
};

static struct tty_operations dpram_tty_operations = { // tty driver operations
	.open = dpram_tty_open,
	.close = dpram_tty_close,
	.write = dpram_tty_write,
	.write_room = dpram_tty_write_room,
	.ioctl = dpram_tty_ioctl,
	.chars_in_buffer = dpram_tty_chars_in_buffer,
	.set_termios = dpram_tty_set_termios,
	.tiocmget = dpram_tty_tiocmget,
	.tiocmset = dpram_tty_tiocmset,

	// Add more operations
};

static struct miscdevice multipdp_dev = {
	.minor = 132,
	.name = APP_DEVNAME,
	.fops = &multipdp_fops,
};


static void unregister_dpram_err_device( void )
{
	gdprintk( "\n" );

	unregister_chrdev( DRIVER_MAJOR_NUM, DPRAM_ERR_DEVICE_NAME );

	class_destroy( dpram_err_class );
}

static int register_dpram_err_device( void )
{
	int ret = 0;
	struct device *dpram_err_dev_t;

	ret = register_chrdev( DRIVER_MAJOR_NUM, DPRAM_ERR_DEVICE_NAME, &dpram_err_operations );
	if( ret < 0 ) {
		dprintk( "register dpram err device fail : %d\n", ret );

		return ret;
	}

	dpram_err_class = class_create( THIS_MODULE, "err" );
	if( IS_ERR( dpram_err_class ) ) {
		dprintk( "create dpram err class fail\n" );

		unregister_dpram_err_device();

		return -EFAULT;
	}

	dpram_err_dev_t = device_create( dpram_err_class, NULL, 
		MKDEV( DRIVER_MAJOR_NUM, 0 ), NULL, DPRAM_ERR_DEVICE_NAME );
	if( IS_ERR( dpram_err_dev_t ) ) {
		dprintk( "create dpram err class fail\n" );

		unregister_dpram_err_device();

		return -EFAULT;
	}

	return 0;
}

static int register_dpram_driver( void )
{
	int ret = 0;

	gdprintk( "\n" );

	// Allocate tty driver with number of tty devices
	dpram_tty_driver = alloc_tty_driver( DRIVER_MINORS );
	if( !dpram_tty_driver ) {
		dprintk( "get tty driver fail\n" );
		return -ENOMEM;
	}

	// Initialize tty driver
	dpram_tty_driver->owner = THIS_MODULE;
	dpram_tty_driver->magic = TTY_DRIVER_MAGIC;
	dpram_tty_driver->driver_name = DRIVER_NAME;	// Name of the driver, used in /proc/tty and sysfs
	dpram_tty_driver->name = "dpram";		// Node name of the driver
	dpram_tty_driver->major = DRIVER_MAJOR_NUM;
	dpram_tty_driver->minor_start = 1;			// Start of minor device number
	dpram_tty_driver->num = 2;
	dpram_tty_driver->type = TTY_DRIVER_TYPE_SERIAL;	// Type of tty driver, Used by any serial type driver
	dpram_tty_driver->subtype = SERIAL_TYPE_NORMAL;	// Subtype of tty driver
	dpram_tty_driver->flags = TTY_DRIVER_REAL_RAW ;	// tty driver flags
	dpram_tty_driver->init_termios = tty_std_termios;	// Initial struct termios values with tty_std_termios
	dpram_tty_driver->init_termios.c_cflag = 
		( B115200 | CS8 | CREAD | CLOCAL | HUPCL );	// The control mode flags

	gdprintk( "set init. value tty driver done\n" );

	// Set tty operations
	tty_set_operations( dpram_tty_driver, &dpram_tty_operations );
	
	gdprintk( "set tty operations done\n" );

	// Pointed to the tty data structures
	dpram_tty_driver->ttys = dpram_tty;
	dpram_tty_driver->termios = dpram_termios;
	dpram_tty_driver->termios_locked = dpram_termios_locked;

	gdprintk( "pointed tty data structures done\n" );

	// Register tty driver
	ret = tty_register_driver( dpram_tty_driver );
	if( ret ) {
		dprintk( "register tty driver fail : %d\n", ret );

		put_tty_driver( dpram_tty_driver );	// Clean up a tty_driver structure

		return ret;
	}

	gdprintk( "dpram regist finish : %d\n", ret );

	return ret;
}

static void unregister_dpram_driver( void )
{
	gdprintk( "\n" );

	tty_unregister_driver( dpram_tty_driver  );
}


// Mailbox Interrupt Handler
static irqreturn_t dpram_mailbox_irq_handler( int irq, void* dev_id )
{
	u16 int_command, dum; // unsigned short
	//int cnt = 0;

	if( oneway_dl_mode ) {
		return IRQ_NONE;
	}

	disable_irq( irq );

	read_without_verify( &int_command, DPRAM_PHONE_2_PDA_INT_ADDR, sizeof( int_command ) );
	idprintk( "interrupt : 0x%04x, pin : %d\n", int_command, gpio_get_value( OMAP_GPIO_INT_ONEDRAM_AP ) );

#if 0
	// check int pin high
	while( !gpio_get_value( OMAP_GPIO_INT_ONEDRAM_AP ) ) {
		idprintk( "mailbox int pin low\n" );

		read_without_verify( &dum, DPRAM_PHONE_2_PDA_INT_ADDR, sizeof( dum ) );

		cnt++;
		if( cnt > 5 ) {
			dprintk( "mailbox int pin error.\n" );
			break;
		}
	}
#endif

	if( !( int_command & INT_MASK_VALID ) ) {
		dprintk( "Invalid interrupt mask : 0x%04x\n", int_command );

		enable_irq( irq );

		return IRQ_NONE;
	}

	dum = int_command;

	if( int_command & INT_MASK_COMMAND ) { // Command
		wake_lock_timeout( &dpram_wake_lock, DPRAM_WAKELOCK_TIME_UNIT / 2 );
		
		int_command &= ~( INT_MASK_VALID | INT_MASK_COMMAND );

		switch( int_command ) {
			case INT_CMD_REQ_ACTIVE:
				dpram_int_cmd_req_active();
				break;
			case INT_CMD_REQ_TIME_SYNC:
				break;
			case INT_CMD_PHONE_START:
				if( !phone_initializing ) {
					dpram_int_cmd_phone_start();
				}
				else {
					dprintk( "phone already initializing....\n" );
				}
				break;
			case INT_CMD_ERR_DISPLAY:
				dpram_int_cmd_error_display();
				break;
			case INT_CMD_PHONE_DEEP_SLEEP:
				break;
			case INT_CMD_NV_REBUILDING:
				break;
			case INT_CMD_EMER_DOWN:
				break;
			default:
				dprintk( "Unknown command : 0x%04x, int command : 0x%04x\n", int_command, dum );
				
				dpram_noncommand( int_command );
		}
	}
	else {
		dpram_noncommand( int_command );
	}

	enable_irq( irq );

	//idprintk( "done\n" );
	
	return IRQ_HANDLED;
}

static irqreturn_t dpram_phone_active_irq_handler( int irq, void* dev_id )
{
	if( phone_on ) {
		dprintk( "Phone Active Detected. level : %s\n", gpio_get_value( OMAP_GPIO_PHONE_ACTIVE )?"HIGH":"LOW" );

		if( ( !gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) ) && modem_init_done && !shutdown_check ) {
			phone_off_count++;

			if( phone_off_count > 3 ) {
				dprintk( "Phone is Wrong!!!\n" );

				schedule_work( &modem_reset );

				phone_off_count = 0;
			}
			else {
				if( !gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) ) {
					dprintk( "check phone active pin start...\n" );

					schedule_work( &check_phone_active );
				}
			}
		}
	}
	
	return IRQ_HANDLED;
}

// Register dpram inetrrupt
static int dpram_interrupt_register( void )
{
	int ret = 0;
	
	idprintk( "\n" );

	mailbox_irq = OMAP_GPIO_IRQ( OMAP_GPIO_INT_ONEDRAM_AP );
	set_irq_type( OMAP_GPIO_IRQ( OMAP_GPIO_INT_ONEDRAM_AP ), IRQ_TYPE_LEVEL_LOW/*IRQ_TYPE_EDGE_FALLING*/ );
	ret = request_irq( mailbox_irq, dpram_mailbox_irq_handler, IRQF_DISABLED, DRIVER_NAME, NULL );
	if( ret ) {
		dprintk( " mailbox interrupt register fail : %d\n", ret );
		
		unregister_dpram_driver();
		
		return -1;
	}

	enable_irq_wake( mailbox_irq ); // keep wakeup attr in sleep state

	phone_active_irq = OMAP_GPIO_IRQ( OMAP_GPIO_PHONE_ACTIVE );
	set_irq_type( OMAP_GPIO_IRQ( OMAP_GPIO_PHONE_ACTIVE ), IRQ_TYPE_EDGE_BOTH );
	ret = request_irq( phone_active_irq, dpram_phone_active_irq_handler, IRQF_DISABLED, DRIVER_NAME, NULL );
	if( ret ) {
		dprintk( " mailbox interrupt register fail : %d\n", ret );

		free_irq( mailbox_irq, NULL );
		unregister_dpram_driver();
		
		return -1;
	}
	
	return ret;
}

// Init Work Queue Data
static int dpram_work_queue_data_init( void )
{
	int ret = 0;

	gdprintk( "\n" );
	
	// Init work structure
	read_workqueue_data = kmalloc( sizeof( struct dpram_read_workqueue_data ), GFP_ATOMIC );
	if( !read_workqueue_data ) {
		dprintk( "memory alloc fail\n" );
		
		return -ENOMEM;
	}
	INIT_WORK( &read_workqueue_data->read_w, read_work_func );

	res_ack_workqueue_data = kmalloc( sizeof( struct dpram_res_ack_workqueue_data ), GFP_ATOMIC );
	if( !res_ack_workqueue_data ) {
		dprintk( "memory alloc fail\n" );
		
		return -ENOMEM;
	}
	INIT_WORK( &res_ack_workqueue_data->res_ack_w, res_ack_work_func );

	return ret;
}

// Free Work Queue Data
static void dpram_work_queue_data_free( void )
{
	gdprintk( "\n" );
	
	// Free work queue data
	kfree( read_workqueue_data );
	kfree( res_ack_workqueue_data );
}


static void dpram_driver_all_stop( void )
{
	unregister_dpram_driver();

	// Error device unregister
	unregister_dpram_err_device();

	// Multipdp device deregister
	misc_deregister( &multipdp_dev );

	// free_irq, nDPRAM_INT, PHONE_ACTIVE
	free_irq( OMAP_GPIO_IRQ( OMAP_GPIO_INT_ONEDRAM_AP ), NULL );
	free_irq( OMAP_GPIO_IRQ( OMAP_GPIO_PHONE_ACTIVE ), NULL );

	// Free work queue data
	dpram_work_queue_data_free();

	// Free GPIO
	gpio_free( OMAP_GPIO_INT_ONEDRAM_AP );
	gpio_free( OMAP_GPIO_PDA_ACTIVE );
	gpio_free( OMAP_GPIO_FONE_ON );
	gpio_free( OMAP_GPIO_PHONE_ACTIVE );
	gpio_free( OMAP_GPIO_MSM_RST18_N );

	if( dpram_virtual_address )
		iounmap( ( void* )dpram_virtual_address );
}


// Register dpram device to platform device

static int __devinit dpram_probe( struct platform_device *dev )
{
	int ret = 0, i;
	u16 interrupt_cmd; // unsigned short

	// Mutipdp arguments
	pdp_arg_t pdp_args[ NUM_PDP_CONTEXT ] = {
			{ .id = 1, .ifname = "ttyCSD" },	// VT Video
			{ .id = 2, .ifname = "ttyAUDIO" },	// VT Audio
			{ .id = 3, .ifname = "ttyCMD" },	// VT Command
			{ .id = 7, .ifname = "ttyCDMA" },
			{ .id = 9, .ifname = "ttyTRFB" },
			{ .id = 25, .ifname = "ttyDUNATC" },
			{ .id = 26, .ifname = "ttyDUNDATA" },
			{ .id = 27, .ifname = "ttyCIQ" },
	};
	
	gdprintk( "device probe\n" );

	ret = register_dpram_driver();
	if( ret ) {
		dprintk( "dpram register fail : %d\n", ret );

		return -1;
	}

	// Error device register
	ret = register_dpram_err_device();
	if( ret ) {
		dprintk( "dpram err register fail : %d\n", ret );

		unregister_dpram_driver();

		return -1;
	}

	memset( ( void* )dpram_err_msg_buff, '\0', sizeof dpram_err_msg_buff );

	// Multipdp device register
	ret = misc_register( &multipdp_dev );
	if( ret < 0 ) {
		dprintk( "multipdp register fail ; %d\n", ret );

		unregister_dpram_driver();
		unregister_dpram_err_device();

		return -1;
	}

	// Multipdp Create serial device for circuit switched data
	for( i = 0 ; i < NUM_PDP_CONTEXT ; i++ ) {
		if( pdp_activate( &pdp_args[ i ], DEV_TYPE_SERIAL, DEV_FLAG_STICKY ) < 0 ) {
			dprintk( "create serial multipdp device fail : %s\n", pdp_args[ i ].ifname );

			//$$:error
		}
	}

	// init. gpio setting
	if( dpram_GPIO_setting() < 0 ) {
		dprintk( "GPIO Setting fail\n" );

		unregister_dpram_driver();
		unregister_dpram_err_device();
		misc_deregister( &multipdp_dev );

		return -1;
	}
	
	// GPMC Setting
	dpram_GPMC_setting(); // Device is Dual port ram
	
	// Map physical addr to virtual addr
	dpram_virtual_address = ioremap( DPRAM_PHYSICAL_ADDR, DPRAM_SIZE );
	if( dpram_virtual_address == NULL ) {
		dprintk( "get dpram virtual address fail\n" );
		
		return -1;	
	}
	else {
		gdprintk( "dpram virtual address : 0x%08lx\n", ( unsigned long )dpram_virtual_address );
	}

	g_pDpramMailboxAB = ( u16* )( dpram_virtual_address + DPRAM_PHONE_2_PDA_INT_ADDR );
	g_pDpramMailboxBA = ( u16* )( dpram_virtual_address + DPRAM_PDA_2_PHONE_INT_ADDR );

	// Init work queue data init
	if( ( ret = dpram_work_queue_data_init() ) ) {
		dprintk( "work queue data init fail : %d\n", ret );

		return ret;
	}

	// Init device table data
	for( i = 0 ; i < DRIVER_MINORS ; i++ ) {
		init_MUTEX( &dpram_table[i].serial.sem );

		dpram_table[ i ].serial.open_count = 0;
		dpram_table[ i ].serial.tty = NULL;
	}

	// Dpram memory Clear
	if( dpram_clear( __func__ ) ) {
		dprintk( "dpram clear fault\n" );
	}

	// create proc entry
	create_proc_read_entry( DRIVER_PROC_ENTRY, 0, 0, dpram_proc, NULL );
	create_proc_read_entry( DRIVER_PROC_LOGA_ENTRY, 0, 0, dpram_loga_proc, NULL );
	create_proc_read_entry( DRIVER_PROC_LOGB_ENTRY, 0, 0, dpram_logb_proc, NULL );
	create_proc_read_entry( DRIVER_PROC_LOGC_ENTRY, 0, 0, dpram_logc_proc, NULL );

	// Register interrrupt handler
	if( dpram_interrupt_register() < 0 ) { // Return 0 : Ok
		dprintk( "interrupt register fail\n" );
		
		return -1;
	}
	
	// Dpram interrupt pin clear
	read_without_verify( &interrupt_cmd, DPRAM_PHONE_2_PDA_INT_ADDR, sizeof( interrupt_cmd ) );

	dprintk( "Oscar device init done : %d\n", ret );

	return ret;
}

static int __devexit dpram_remove( struct platform_device *dev )
{
	int ret = 0;
	
	gdprintk( "device remove\n" );

	unregister_dpram_driver();

	// Error device unregister
	unregister_dpram_err_device();

	// Multipdp device deregister
	misc_deregister( &multipdp_dev );

	// free_irq, nDPRAM_INT, PHONE_ACTIVE
	free_irq( OMAP_GPIO_IRQ( OMAP_GPIO_INT_ONEDRAM_AP ), NULL );
	free_irq( OMAP_GPIO_IRQ( OMAP_GPIO_PHONE_ACTIVE ), NULL );

	// Free work queue data
	dpram_work_queue_data_free();

	// Free GPIO
	gpio_free( OMAP_GPIO_INT_ONEDRAM_AP );
	gpio_free( OMAP_GPIO_PDA_ACTIVE );
	gpio_free( OMAP_GPIO_FONE_ON );
	gpio_free( OMAP_GPIO_PHONE_ACTIVE );
	gpio_free( OMAP_GPIO_MSM_RST18_N );
	gpio_free( OMAP_GPIO_UART_SEL );

	if( dpram_virtual_address )
		iounmap( ( void* )dpram_virtual_address );

	return ret;
}

static int dpram_suspend( struct platform_device *dev, pm_message_t state )
{
	gdprintk( "\n" );

	gpio_set_value( OMAP_GPIO_PDA_ACTIVE, 0 );
	gdprintk( "dpram suspend, pda active low\n" );
	
	return 0;
}

static int dpram_resume( struct platform_device *dev )
{
	unsigned long flags;

	gdprintk( "\n" );

	gpio_set_value( OMAP_GPIO_PDA_ACTIVE, 1 );
	gdprintk( "dpram resume, pda active high\n" );

	// Check miss Interrupt
	if( gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) && ( !gpio_get_value( OMAP_GPIO_INT_ONEDRAM_AP ) ) ) {
		dprintk( "there is missed interrupt\n" );

		local_irq_save( flags );
		dpram_mailbox_irq_handler( mailbox_irq, NULL );
		local_irq_restore( flags );
	}

	if( ( !gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) ) && modem_init_done ) {
		dprintk( "check phone active pin start...\n" );

		schedule_work( &check_phone_active );
	}

	return 0;
}

static void dpram_shutdown( struct platform_device *dev )
{
	shutdown_check = 1;
	del_timer( &phone_power_reset_timer );
	del_timer( &check_phone_active_timer );
	
	gdprintk( "dpram_shutdown. Phone Active : %d\n", gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) );

	gpio_set_value( OMAP_GPIO_FONE_ON, 0 );
	gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );

	gdprintk( "dpram_shutdown Done. Phone Active : %d\n", gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) );
}

static struct platform_driver platform_dpram_driver = {
	.probe = dpram_probe,
	.remove = __devexit_p( dpram_remove ),
	.suspend = dpram_suspend,
	.resume = dpram_resume,
	.shutdown = dpram_shutdown,
	.driver = {
		.name = "dpram",
	},
};

static int __init dpram_init( void )
{
	int ret = 0;

	gdprintk( "device init.\n" );

	// creat work queue thread
	dpram_wq = create_singlethread_workqueue( "dpram_wq" );
	//dpram_wq = create_workqueue( "dpram_wq" );
	if( !dpram_wq ) {
		dprintk( "get workqueue thread fail\n" );

		return -ENOMEM;
	}

	// init wake lock
	wake_lock_init( &dpram_wake_lock, WAKE_LOCK_SUSPEND, "DPRAM" );

	ret = platform_driver_register( &platform_dpram_driver );
	if( ret ) {
		dprintk( "platform driver register fail : %d\n", ret );

		return ret;
	}

	platform_device_register_simple( "dpram", -1, NULL, 0 );

	return ret;
}

static void __exit dpram_exit( void )
{
	gdprintk( "device exit\n" );

	// destroy workqueue
	if( dpram_wq ) {
		destroy_workqueue( dpram_wq );
	}

	// destroy wake lock
	wake_lock_destroy( &dpram_wake_lock );

	platform_driver_unregister( &platform_dpram_driver );
}

module_init( dpram_init );
module_exit( dpram_exit );

MODULE_LICENSE( "GPL" );
