
/*
 *  USB2611 Sideloading support
 *
 *
 * This program is free software; you can redisttribute it and/or modify it
 * under the terms of the GNU General Public License version 2 as published by
 * the Free Software Foundataion
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANETY; without even the implied warranty of MERCHANTABILITY or 
 * FITNESS FOR A PARTICUALR PURPOSE. See the GNU General Public License for 
 * more details
 *
 * You should have received a copy of the GNU General Public License along with
 * this program. If not, see <http://www.gnu.org/licenses/>
 *
 */

#include <linux/module.h>
#include <linux/delay.h>
#include <linux/platform_device.h>
#include <linux/spi/spi.h>
#include <linux/gpio.h>

#include <mach/gpio.h>
#include <mach/mux.h>
#include <mach/hardware.h>
#include <asm/mach-types.h>
//#include <mach/board-zeus.h>

#include "sideload.h"

static struct spi_device *usb2611_spi;

void usb2611_powerup(void);
void usb2611_powerdown(void);
void sideload_loadbinary(void);
int load_ums_binary(void);

extern int usbsel;
static int current_state = SOC_BOOT_FLASH_MODE;
//static int current_state = SOC_UMS_MODE;

// prototype

static int usb2611_spi_probe(struct spi_device *spi);
static int usb2611_spi_remove(struct spi_device *spi);
static int usb2611_spi_suspend(struct spi_device *spi);
static int usb2611_spi_resume( struct spi_device *spi);

void sideload_loadbinary(void)
{

	printk("[SLOAD] sideload_loadbinary \n");
	

	//! read the SOC_CTL reg
	volatile unsigned char tbuf[2];	
	tbuf[0] = READ_SOC_IREG(SOC_CTL); 
	tbuf[1] = READ_SOC_IREG(SOC_CTL);
	unsigned char rbuf[2] = {0x0, 0x0};
	int err =  spi_write_then_read( usb2611_spi, tbuf, 2, rbuf, 2);
	printk("[RANJ]  write_then_read SOC_CTL returns %d with value 0x%02x \n", err, rbuf[0]);

	//! Clear the 8051_EN bit
	volatile unsigned short cmd_data  = WRITE_SOC_IREG(SOC_CTL);
	rbuf[0] &= ~(1);
	cmd_data |= rbuf[0];
	printk("[RANJ] 8051_EN write cmd  0x%04x \n", cmd_data);
	spi_write(usb2611_spi, ( unsigned char*)&cmd_data, 2);
	udelay(100);

	//! Read the product ID Low
	tbuf[0] = 0x01;
	tbuf[1] = 0x01;
	err =  spi_write_then_read( usb2611_spi, tbuf, 2, rbuf,2);
	printk("[RANJ]  Product ID low returns %d with value 0x%02x\n", err, rbuf[0]);

	//! Read the Product ID high
	tbuf[0] = 0x02;
	tbuf[1] = 0x02;
	err =  spi_write_then_read( usb2611_spi, tbuf, 2, rbuf,2);
	printk("[RANJ] Product ID high returns %d with value 0x%02x \n", err, rbuf[0]);

	//! Read SOC ID revision
	tbuf[0] = 0x03;
	tbuf[1] = 0x03;
	err =  spi_write_then_read( usb2611_spi, tbuf, 2, rbuf,2);
	printk("[RANJ] Rivision ID high returns %d with value 0x%02x \n", err, rbuf[0]);

	//! Set soc acess control
	cmd_data = 0;
	cmd_data = WRITE_SOC_IREG(SOC_ACCESS_CTL);
	cmd_data |= 0x60;
	printk("[RANJ]  Write to SOC_ACCESS_CTL cmd =  0x%04x \n",cmd_data);
	spi_write(usb2611_spi, ( unsigned char*)&cmd_data, 2);

	//! Read the access control registe
	tbuf[0] = 0x0a;
	tbuf[1] = 0x0a;
	err =  spi_write_then_read( usb2611_spi, tbuf, 2, rbuf, 2);
	printk("[RANJ]  SOC_ACCESS_CTL returns %d with value 0x%02x\n", err, rbuf[0]);

	//! load the binary
	int ret = load_ums_binary();
	printk("[SLOAD] load_ums_binary returns %d", ret);

	//! Let set the 8051_EN bit
	volatile unsigned short tcmd  = WRITE_SOC_IREG(SOC_CTL);
	tcmd |= 0x61;
	//tcmd |= 0x01;
	printk("[RANJ] ******** 8051_EN set cmd  0x%04x \n", tcmd);
	spi_write(usb2611_spi, ( unsigned char*)&tcmd, 2);

}


int load_ums_binary(void)
{
	printk("[SLOAD] load_ums_binray \n");
	//unsigned int size = SIZE_OF_ARRAY(sideload_ums_data);
	unsigned int size = sizeZ();
	printk("[SLOAD] size of the binray is %d \n", size);
	usb2611_spi->bits_per_word = 8;
	spi_setup(usb2611_spi);
	spi_write(usb2611_spi, sideload_ums_data, size);

	//! Read the checksum bit;
	usb2611_spi->bits_per_word = 16;
	spi_setup(usb2611_spi);
	volatile unsigned char tbuf[2];	
	tbuf[0] = 5; 
	tbuf[1] = 5;
	unsigned char rbuf[2] = {0x0, 0x0};
	int err =  spi_write_then_read( usb2611_spi, tbuf, 2, rbuf, 2);
	printk("[RANJ] SOC_STATUS CRC  returns %d with value 0x%02x\n", err, rbuf[0]);
 	if(!(rbuf[0] & 0x80)){
		printk(KERN_ERR " CRC Check Error while shadowing sideload RAM \n");
		return -1;
	}
	return 0;
}

int enable_sideload(void)
{
	//! Set the 8051_bit 
	//! read the SOC_CTL reg
	volatile unsigned char cmd = READ_SOC_IREG(SOC_CTL);
	
	ssize_t val  = spi_w8r8(usb2611_spi, cmd);
	if(val < 0){
		printk(KERN_ERR " failed to read the SOC_CTL register \n");
		return;
	}
	
	//! Set the 8051_EN bit
	volatile unsigned short cmd_data  = WRITE_SOC_IREG(SOC_CTL);
	val |= 0x1;
	cmd_data |= val;
	spi_write(usb2611_spi, ( unsigned char*)&cmd, 2);
	udelay(100);
}

EXPORT_SYMBOL(enable_sideload);

void usb2611_powerup(void)
{
	int state  = -1;

	if ( gpio_request(OMAP_GPIO_USB_SW_SEL, "softselect" ) < 0 ){
		printk(KERN_ERR " Failed to get USB_SW_SEL GPIO \n");
		return;
	}
    if(gpio_request( OMAP_GPIO_SIDE_RST_N, "Sideload reset" ) <0 ) {
		printk(KERN_ERR" Failed to get SIDE_RST_N_GPIO \n");
		return;
	}
	if(gpio_request(OMAP_GPIO_HUB_EN, "Hub enable") < 0) {
		printk(KERN_ERR "Failed to get HUB_EN GPIO \n");
		return;
	}	
	if ( gpio_request(OMAP_GPIO_SIDE_PWR_N, "Power on") < 0 ) {
		printk(KERN_ERR "Failed to get SIDE_PWR_N_GPIO \n");
		return;
	}
	//! Set direction
	gpio_direction_output(OMAP_GPIO_SIDE_PWR_N, 1);
	//gpio_direction_output(OMAP_GPIO_USB_SW_SEL, 1);
	gpio_direction_output(OMAP_GPIO_SIDE_RST_N, 1);
	gpio_direction_output(OMAP_GPIO_HUB_EN, 0);	

	// For testing different mode	
	int val = gpio_get_value(OMAP_GPIO_USB_SW_SEL);
	if(val)
	{
		printk("RANJ : PHONE USB mode is set \n");
		state = SOC_PHONE_USB_MODE;
		gpio_direction_output(OMAP_GPIO_USB_SW_SEL, 1);
		usbsel = 0;
	}
	else
	{
		gpio_direction_output(OMAP_GPIO_USB_SW_SEL, 0 );
		state = current_state;
	}
	//state = current_state;	
	gpio_set_value(OMAP_GPIO_SIDE_PWR_N, 1);
	gpio_set_value(OMAP_GPIO_SIDE_RST_N, 1);

	if (state == SOC_BOOT_FLASH_MODE)	{
		printk("[RANJ] sideload in Bypass mode to PDA \n \n");
		gpio_set_value(OMAP_GPIO_HUB_EN,1);
		gpio_set_value(OMAP_GPIO_USB_SW_SEL, 0);
		udelay(500);
		sideload_loadbinary();
		//gpio_set_valu1(OMAP_GPIO_HUB_EN,0);
	}
	else if ( state == SOC_UMS_MODE) {
		printk("[RANJ] sideload in UMS mode \n");
		gpio_set_value(OMAP_GPIO_HUB_EN, 1);
		gpio_set_value(OMAP_GPIO_USB_SW_SEL, 0);
		udelay(500);
		sideload_loadbinary();
	}
	else if ( state == SOC_MTP_MODE) {
		printk("[RANJ] sidelpad in MTP mode \n");
		gpio_set_value(OMAP_GPIO_HUB_EN, 1);
		gpio_set_value(OMAP_GPIO_USB_SW_SEL, 0);
	}
	else if(state == SOC_PHONE_USB_MODE) {
		printk("[RANJ] sideload in Bypass mode to Phone \n");
		gpio_set_value(OMAP_GPIO_HUB_EN, 0);
		gpio_set_value(OMAP_GPIO_USB_SW_SEL, 1);
		//! Ranjit temporary add
		udelay(500);
		sideload_loadbinary();
		usbsel = 0;
	}

}


static int usb2611_spi_probe(struct spi_device *spi)
{
	printk("[SLOAD] ************usb2611_spi_probe************************ \n");
	//omap_cfg_reg(AB2_34XX_GPIO177);
	//	omap_cfg_reg(AB3_34XX_MCSP1_CLK);
	//  omap_cfg_reg(AA4_34XX_MCSP1_SOMI);
	
	usb2611_spi = spi;
	usb2611_spi->mode = SPI_MODE_0;
	usb2611_spi->bits_per_word = 16;
	spi_setup(usb2611_spi);

	usb2611_powerup();
	return 0;
}

static int usb2611_spi_remove(struct spi_device *spi)
{
	//omap_dss_unregister_driver(&usb2611_spi);
	int ret = 0;
	return ret;
}

static int usb2611_spi_suspend(struct spi_device *spi)
{
	//! need to check what can be added
	return 0;

}

static int usb2611_spi_resume( struct spi_device *spi)
{
	//! need to check what can be addec
	return 0;
}


/******************************************************************************/
static struct spi_driver usb2611_spi_driver ={
	.probe		=	usb2611_spi_probe,
	.remove 	= __devexit_p(usb2611_spi_remove),
	.suspend	=	usb2611_spi_suspend,
	.resume 	=	usb2611_spi_resume,
	.driver		=	{
		.name 	=	"usb2611_sideload_spi",
		.bus	=	&spi_bus_type,
		.owner	= 	THIS_MODULE,
	},
};


static int __init usb2611_sideload_init(void)
{
	printk("[RANJ] usb2611_sideload_init *** \n");
	return spi_register_driver(&usb2611_spi_driver);
}

static void __exit usb2611_sideload_exit(void)
{
	spi_unregister_driver(&usb2611_spi_driver);
}


module_init(usb2611_sideload_init);
module_exit(usb2611_sideload_exit);
MODULE_LICENSE("GPL");

