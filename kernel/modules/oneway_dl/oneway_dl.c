/**********************************************************
* ONEWAY D/L SOURCE
* Samsung Electronic CO.LTD
* Wonhee Seo, wonhee48.seo@samsung.com
**********************************************************/

#include <linux/module.h>
#include <linux/moduleparam.h>
#include <linux/init.h>
#include <linux/interrupt.h>
#include <linux/delay.h>
#include <linux/platform_device.h>

#include <linux/irq.h>
#include <linux/rtc.h>
#include <linux/workqueue.h>
#include <linux/gpio.h>
#include <linux/autoconf.h>

// For Omap Specific Header
#include <mach/hardware.h>
#include <mach/mux.h>
#include <mach/board.h>
#include <mach/irqs.h>
#include <mach/microusbic.h> 

#include "oneway_dl.h"


#define ONEWAY_DRIVER_NAME					"ONEWAY_DL"
#define ONEWAY_DEVICE_NAME					"oneway_dl"
#define DRIVER_MAJOR_NUM						248

#define READ_WRITE_VERIFY_RETRY_COUNT		10


struct class* oneway_dl_class;

// Dpram Virtual Address
void *dpram_virtual_address;

volatile static u16* g_pDpramMailboxAB;
volatile static u16* g_pDpramMailboxBA;

unsigned int oneway_dl_fail_count = 0;


// Dpram GPIO Setting
static int dpram_GPIO_setting( void ) // 0 : ok, -1 : fault
{
	int ret = 0;

	gdprintk( "dpram_GPIO_setting\n" );

	ret = gpio_request( OMAP_GPIO_INT_ONEDRAM_AP, "Dpram Mailbox INT");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_INT_ONEDRAM_AP, ret );

		//return -1;
	}
	gpio_direction_input( OMAP_GPIO_INT_ONEDRAM_AP ); // interrup to pda : high -> low

	ret = gpio_request( OMAP_GPIO_PDA_ACTIVE, "PDA Active");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_PDA_ACTIVE, ret );

		//return -1;
	}
	gpio_direction_output( OMAP_GPIO_PDA_ACTIVE, 1 ); // active : high

	ret = gpio_request( OMAP_GPIO_FONE_ON, "Phone On");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_FONE_ON, ret );

		//return -1;
	}
	gpio_direction_output( OMAP_GPIO_FONE_ON, 0 );

	ret = gpio_request( OMAP_GPIO_PHONE_ACTIVE, "Phone Active");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_PHONE_ACTIVE, ret );

		//return -1;
	}
	gpio_direction_input( OMAP_GPIO_PHONE_ACTIVE ); // active : high

	ret = gpio_request( OMAP_GPIO_MSM_RST18_N, "Phone Reset");
	if (ret < 0) {
		dprintk( "fail to get gpio : %d, res : %d\n", OMAP_GPIO_MSM_RST18_N, ret );

		//return -1;
	}
	gpio_direction_output( OMAP_GPIO_MSM_RST18_N, 0 );

	gdprintk( "dpram_GPIO_setting Done : %d\n", ret );

	return ret;
}

// Dpram GPMC Setting
static void dpram_GPMC_setting( void )
{	
	void __iomem *gpio_reg_addr;
	void __iomem *config_reg_base_addr;
	u32 reg_temp;

	gdprintk( "dpram_GPMC_setting\n" );
	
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

	gdprintk( "dpram_GPMC_setting done.\n" );
}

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
	int i;
	unsigned long dest = ( unsigned long ) p_dest;
	unsigned long src = ( unsigned long ) p_src;
	
	for( i = 0 ; i < size ; i++ ) {
		if( *( ( u8 * )dest + i ) != *( ( u8 * )src + i ) ) {
			dprintk( " memcmp error : %d\n", i );
			
			return 1;	
		}	
	}
	
	return 0;	
}

static void dpram_memclr( void )
{
	unsigned long i;

	gdprintk( "dpram_memclr\n" );
	
	for( i = DPRAM_START_ADDR ; i < DPRAM_SHARED_BANK_SIZE ; i++ ) {
		*( ( u8 * )dpram_virtual_address + i ) = 0;
	}

	gdprintk( "dpram_memclr done.\n" );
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
			dprintk( "read error ; %d\n", retry_count );
			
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
			dprintk( "write error : %d, %d\n", retry_count, dest );
			
			retry_count++;
		}
	}
	
	//panic
	dprintk( "write error : %d, %d\n", retry_count, dest );
}

static u32 wait_for_dpram_int( u32 wait_ms, u32 count )
{
	u32 waitTime = 0, waitCount = 0;
	u32 dpram_int = 1;
	u32 time_out = count? ( count * wait_ms ) : 5 * 1000; // 5 sec

	dpram_int = gpio_get_value( OMAP_GPIO_INT_ONEDRAM_AP );

	while( dpram_int == 1 ) {
		waitTime = wait_ms * waitCount;
		waitCount++;

		if( waitTime > time_out ) {
			gdprintk( "DPRAM INT time out!\n" );
			
			return 0;           
		}
		msleep( wait_ms );

		dpram_int = gpio_get_value( OMAP_GPIO_INT_ONEDRAM_AP );
	}

	return 1;
}

static void oneway_phone_on( void )
{
	u64 endtime;
	
	dprintk( "phone on\n" );

	gdprintk( "phone active : %d\n", gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) );
	gdprintk( "phone on : %d\n", gpio_get_value( OMAP_GPIO_FONE_ON ) );

	gpio_set_value( OMAP_GPIO_FONE_ON, 0 );
	gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );

	endtime = get_jiffies_64() + ( 5 * HZ / 100 ); // delay 50 ms
	while( jiffies < endtime );

	gpio_set_value( OMAP_GPIO_FONE_ON, 1 );
	endtime = get_jiffies_64() + ( HZ / 10 ); // delay 100 ms
	while( jiffies < endtime );

	gpio_set_value( OMAP_GPIO_MSM_RST18_N, 1 );
	endtime = get_jiffies_64() + ( 18 * HZ / 100 ); // delay 180 ms
	while( jiffies < endtime );
	
	gpio_set_value( OMAP_GPIO_FONE_ON, 0 );
	
	gdprintk( "phone on : %d\n", gpio_get_value( OMAP_GPIO_FONE_ON ) );
	dprintk( "phone power on\n" );
}

static int oneway_init_setting( void )
{
	int ret = 0;

	gdprintk( "oneway dl init\n" );
	
	// init. gpio setting
	if( dpram_GPIO_setting() < 0 ) {
		dprintk( "GPIO Setting fail\n" );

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

	// Dpram memory Clear
	dpram_memclr();

	gdprintk( "phone active : %d\n", gpio_get_value( OMAP_GPIO_PHONE_ACTIVE ) );
	gdprintk( "phone on : %d\n", gpio_get_value( OMAP_GPIO_FONE_ON ) );

	gdprintk( "oneway dl init done : %d\n", ret );

	return ret;
}


static int oneway_open( struct inode* pInode, struct file* pFile )
{
	int ret = 0;

	return ret;
}

static int oneway_release( struct inode* pInode, struct file* pFile )
{
	int ret = 0;

	return ret;
}

static ssize_t oneway_write( struct file* pFile, const char __user* pData, size_t nSize, loff_t* pOffset )
{
	write_without_verify( DPRAM_START_ADDR, ( void* )pData, nSize );

	return nSize;
}

static int oneway_ioctl( struct inode* pInode, struct file* pFile, unsigned int nCmd, unsigned long nArg )
{
	int ret = 0;
	u32 magic_code = 0x444C444D;
	u32 check_magic = 0x0;
	int cnt = 0;
	u16 intCmd = 0x0; 

	switch( nCmd ) {
		case ONEWAY_DL_INIT :
			gdprintk("oneway dl init : %d\n", nCmd );

			oneway_init_setting();

			break;
			
		case ENTER_ONEWAY_DL_MODE :
			gdprintk("enter oneway dl mode : %d\n", nCmd );

Enter_Oneway_DL_Mode_Retry :

			// magic code write
			write_with_verify( DPRAM_START_ADDR, ( void* )&magic_code, sizeof( magic_code ) );
			read_without_verify( ( void* )&check_magic, DPRAM_START_ADDR, sizeof( check_magic ) );
			while( magic_code != check_magic ) {
				msleep( 1 );

				write_with_verify( DPRAM_START_ADDR, ( void* )&magic_code, sizeof( magic_code ) );
				read_without_verify( ( void* )&check_magic, DPRAM_START_ADDR, sizeof( check_magic ) );

				cnt++;
				if( cnt > 5 ) {
					dprintk( "magic code write fail.\n" );

					return -EIO;
				}
			}

			// phone power on
			oneway_phone_on();

			if( wait_for_dpram_int( 1, 200 ) ) {
				intCmd = *g_pDpramMailboxAB;
				dprintk( "intCmd : 0x%x\n", intCmd );

				read_without_verify( ( void* )&magic_code, DPRAM_START_ADDR, sizeof( magic_code ) );
				dprintk( "magic code fail : 0x%x\n", magic_code );

				if( oneway_dl_fail_count > 5 ) {
					dprintk( "Enter Oneway DL Mode Fail.\n" );
					
					return -EIO;
				}

				dprintk( "Enter Oneway DL Mode Retry : %d\n", oneway_dl_fail_count );

				oneway_dl_fail_count++;
				goto Enter_Oneway_DL_Mode_Retry;
			}
			oneway_dl_fail_count = 0;
			
			gdprintk("enter down mode.\n" );

			break;

		case BOOT_SEND_REQEUST :
			*g_pDpramMailboxBA = 0x9100;
			while( *g_pDpramMailboxBA != 0x9100 ) {
				msleep( 1 );
				
				*g_pDpramMailboxBA = 0x9100;
			}
			gdprintk( "send intCmd 0x9100\n" );

			while( !wait_for_dpram_int( 1, 100 ) ) {
				msleep( 1 );

				if( oneway_dl_fail_count > 30 ) {
					dprintk( "0x9100 resend. no resp g_pDpramMailboxBA = 0x%x\n", *g_pDpramMailboxBA );
					
					return -EIO;
				}
				
				*g_pDpramMailboxBA = 0x9100;
				oneway_dl_fail_count++;

				dprintk( "resend intCmd 0x9100 : %d\n", oneway_dl_fail_count );
			}
			oneway_dl_fail_count = 0;

			intCmd = *g_pDpramMailboxAB;
			gdprintk( "intCmd : 0x%x\n", intCmd );

			if( intCmd != 0xA101 ) {
				dprintk( "boot send image resp error. intr = 0x%x\n", intCmd );

				return -EIO;
			}

			break;

		case CHECK_READY_NOTI :
			if( !wait_for_dpram_int( 1, 2000 ) ) {
				dprintk( "ready noti error. intr = 0x%x\n", *g_pDpramMailboxAB );

				return -EIO;
			}

			intCmd = *g_pDpramMailboxAB;
			gdprintk( "intCmd : 0x%x\n", intCmd );

			if( intCmd != 0xA200 ) {
				dprintk( "ready noti resp error. intr = 0x%x\n", intCmd );

				return -EIO;
			}

			break;

		case DOWNLOAD_START_REQEUST :
			*g_pDpramMailboxBA = 0x9200;
			while( *g_pDpramMailboxBA != 0x9200 ) {
				msleep( 1 );
				
				*g_pDpramMailboxBA = 0x9200;
			}
			gdprintk( "send intCmd 0x9200\n" );

			while( !wait_for_dpram_int( 1, 100 ) ) {
				msleep( 1 );

				if( oneway_dl_fail_count > 20 ) {
					dprintk( "0x9200 resend. no resp g_pDpramMailboxBA = 0x%x\n", *g_pDpramMailboxBA );
					
					return -EIO;
				}
				
				*g_pDpramMailboxBA = 0x9200;
				oneway_dl_fail_count++;

				dprintk( "resend intCmd 0x9200 : %d\n", oneway_dl_fail_count );
			}
			oneway_dl_fail_count = 0;

			intCmd = *g_pDpramMailboxAB;
			gdprintk( "intCmd : 0x%x\n", intCmd );

			if( intCmd != 0xA301 ) {
				dprintk( "download start resp error. intr = 0x%x\n", intCmd );

				return -EIO;
			}
	
			break;

		case MAIN_SEND_REQEUST :			
			*g_pDpramMailboxBA = 0x9400;
			while( *g_pDpramMailboxBA != 0x9400 ) {
				ndelay( 500 ); 
				
				*g_pDpramMailboxBA = 0x9400;
			}
			gdprintk( "send intCmd 0x9400\n" );

			while( !wait_for_dpram_int( 1, 100 ) ) {
				ndelay( 500 ); 

				if( oneway_dl_fail_count > 50 ) {
					dprintk( "0x9400 resend. no resp g_pDpramMailboxBA = 0x%x\n", *g_pDpramMailboxBA );
					
					return -EIO;
				}
				
				*g_pDpramMailboxBA = 0x9400;
				oneway_dl_fail_count++;

				gdprintk( "resend intCmd 0x9400 : %d\n", oneway_dl_fail_count );
			}
			oneway_dl_fail_count = 0;

			intCmd = *g_pDpramMailboxAB;
			gdprintk( "intCmd : 0x%x\n", intCmd );

			if( intCmd != 0xA501 ) {
				dprintk( "main send image resp error. intr = 0x%x\n", intCmd );

				return -EIO;
			}

			break;

		case DOWNLOAD_SEND_DONE_REQ :
			*g_pDpramMailboxBA = 0x9600;
			while( *g_pDpramMailboxBA != 0x9600 ) {
				msleep( 1 );
				
				*g_pDpramMailboxBA = 0x9600;
			}
			gdprintk( "send intCmd 0x9600\n" );

			while( !wait_for_dpram_int( 1, 100 ) ) {
				if( oneway_dl_fail_count > 100 ) {
					if( ( *g_pDpramMailboxAB == 0xA701 ) || ( *g_pDpramMailboxAB == 0xA800 ) ) {
						break;
					}
					
					dprintk( "0x9600 resend. no resp g_pDpramMailboxBA = 0x%x\n", *g_pDpramMailboxBA );
					
					return -EIO;
				}
				
				*g_pDpramMailboxBA = 0x9600;
				oneway_dl_fail_count++;

				dprintk( "resend intCmd 0x9600\n" );
			}
			oneway_dl_fail_count = 0;

			intCmd = *g_pDpramMailboxAB;
			gdprintk( "intCmd : 0x%x\n", intCmd );

			if( ( intCmd != 0xA701 ) && ( intCmd != 0xA800 ) ) {
				dprintk( "download send done resp error. intr = 0x%x\n", intCmd );

				return -EIO;
			}

#if 0
			gpio_set_value( OMAP_GPIO_FONE_ON, 1 );
			msleep( 1100 );
			gpio_set_value( OMAP_GPIO_FONE_ON, 0 );
			gpio_set_value( OMAP_GPIO_MSM_RST18_N, 0 );

			msleep( 5000 );
#endif

			break;
			
		default :
			dprintk("unknown cmd : %d\n", nCmd );
			
			ret = -ENOIOCTLCMD;
			break;
	}

	return ret;
}

static struct file_operations oneway_dl_operations = {
	.owner = THIS_MODULE,
	.open = oneway_open,
	.release = oneway_release,
	.write = oneway_write,
	.ioctl = oneway_ioctl,

	// Add more operations
};


static void unregister_oneway_dl_device( void )
{
	dprintk( "unregister_oneway_dl_device\n" );

	unregister_chrdev( DRIVER_MAJOR_NUM, ONEWAY_DEVICE_NAME );

	dprintk( "unregister_oneway_dl_device done.\n" );
}

static int register_oneway_dl_device( void )
{
	int ret = 0;
	struct device* oneway_dl_dev_t;

	ret = register_chrdev( DRIVER_MAJOR_NUM, ONEWAY_DEVICE_NAME, &oneway_dl_operations );
	if( ret < 0 ) {
		dprintk( "register oneway dl device fail : %d\n", ret );

		return ret;
	}

	oneway_dl_class = class_create( THIS_MODULE, "oneway_dl" );
	if( IS_ERR( oneway_dl_class ) ) {
		dprintk( "create oneway dl class fail\n" );

		unregister_oneway_dl_device();

		return -EFAULT;
	}

	oneway_dl_dev_t = device_create( oneway_dl_class, NULL, 
				MKDEV( DRIVER_MAJOR_NUM, 0 ), NULL, ONEWAY_DEVICE_NAME );
	if( IS_ERR( oneway_dl_dev_t ) ) {
		dprintk( "create oneway dl device create fail\n" );

		unregister_oneway_dl_device();

		return -EFAULT;
	}

	return 0;
}


// Register oneway dl device to platform device

static int __devinit oneway_dl_probe( struct platform_device *dev )
{
	int ret = 0;
	
	gdprintk( "device probe\n" );

	ret = register_oneway_dl_device();
	if( ret ) {
		dprintk( "oneway dl register fail : %d\n", ret );

		return -1;
	}

	gdprintk( "device probe done : %d\n", ret );	

	return ret;
}

static int __devexit oneway_dl_remove( struct platform_device *dev )
{
	int ret = 0;
	
	dprintk( "device remove\n" );

	unregister_oneway_dl_device();

	// Free GPIO
	gpio_free( OMAP_GPIO_INT_ONEDRAM_AP );
	gpio_free( OMAP_GPIO_PDA_ACTIVE );
	gpio_free( OMAP_GPIO_FONE_ON );
	gpio_free( OMAP_GPIO_PHONE_ACTIVE );
	gpio_free( OMAP_GPIO_MSM_RST18_N );

	if( dpram_virtual_address )
		iounmap( ( void* )dpram_virtual_address );

	dprintk( "device remove done.\n" );

	return ret;
}

static int oneway_dl_suspend( struct platform_device *dev, pm_message_t state )
{
	gdprintk( "\n" );

	return 0;
}

static int oneway_dl_resume( struct platform_device *dev )
{
	gdprintk( "\n" );

	return 0;
}

static struct platform_driver platform_oneway_dl_driver = {
	.probe = oneway_dl_probe,
	.remove = __devexit_p( oneway_dl_remove ),
	.suspend = oneway_dl_suspend,
	.resume = oneway_dl_resume,
	.driver = {
		.name = "oneway_dl",
	},
};

static int __init oneway_dl_init( void )
{
	int ret = 0;

	gdprintk( "device init.\n" );

	ret = platform_driver_register( &platform_oneway_dl_driver );
	if( ret ) {
		dprintk( "platform driver register fail : %d\n", ret );

		return ret;
	}

	platform_device_register_simple( "oneway_dl", -1, NULL, 0 );

	dprintk( "device init done : %d\n", ret );

	return ret;
}

static void __exit oneway_dl_exit( void )
{
	dprintk( "device exit\n" );

	platform_driver_unregister( &platform_oneway_dl_driver );

	dprintk( "device exit done.\n" );
}

module_init( oneway_dl_init );
module_exit( oneway_dl_exit );

MODULE_LICENSE( "GPL" );
