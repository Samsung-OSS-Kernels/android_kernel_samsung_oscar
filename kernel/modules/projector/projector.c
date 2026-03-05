/*
 * projector.c  --  projector module driver
 *
 * Copyright (C) 2010 Samsung Electronics Co.Ltd
 * Author: Heetae Ahn <heetae82.ahn@samsung.com>
 *
 *  This program is free software; you can redistribute  it and/or modify it
 *  under  the terms of  the GNU General  Public License as published by the
 *  Free Software Foundation;  either version 2 of the  License, or (at your
 *  option) any later version.
 *
 */

#include <linux/module.h>
#include <linux/init.h>
#include <linux/i2c.h>
#include <linux/delay.h>
#include <linux/err.h>
#include <linux/fs.h>
#include <linux/miscdevice.h>
#include <linux/earlysuspend.h>
#include <mach/gpio.h>
#include <mach/mux.h>

#include "projector.h"
#include "PRJ_Data.h"

#define Macro_DPPDataInitializer(DataSetArray)	(DPPDataInitializer(DataSetArray, sizeof(DataSetArray)/sizeof(DataSetArray[0])))

static struct i2c_client *dpp2600_i2c;
static struct i2c_client *lm3529_i2c;
static struct i2c_client *cmc622_i2c;

#ifdef PRJ_DEFAULT_LANDSCAPE
static unsigned int g_bLandscape = true;
#else
static unsigned int g_bLandscape = false;
#endif
static struct ProjectorFunction g_ProjectorFunction;
static unsigned int g_prevProjectorStatus;
static unsigned int g_enProjectorStatus = PRJ_OFF;
static unsigned int g_enBrightnessLevel = 0;
static unsigned int is_calibrated = 0;
unsigned char g_ReadBuffer[MAX_LENGTH] = {0};
static unsigned char FlashData[10][2] =
{ // Default Calibration Value
	{0x01,0x18},
	{0x01,0x7C},
	{0x01,0x18},
	{0x00,0xB4},
	{0x01,0x18},
	{0x00,0xB4},
	{0x00,0x50},
	{0x00,0xB4},
	{0x00,0x50},
	{0x00,0x00}
};
static unsigned char SequnceNumberForInit;
static const unsigned char LM3529_PREINIT_REG_ADDR = 0x19;

#ifdef CONFIG_HAS_EARLYSUSPEND
static struct early_suspend early_suspend = {
	.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN,
	.suspend = projector_module_early_suspend,
	.resume = projector_module_late_resume
};
#endif

int DPPDataInitializer(unsigned char* DataSetArray, int iNumArray)
{
	int i = 0;
	int CurrentDataIndex = 0;
	int Bytes = 0;

	for(i = 0 ; i < iNumArray ; i =CurrentDataIndex + Bytes)
	{
		msleep(1);		//temp 091201 , to prevent from abnormal operation like nosie screen
		Bytes =  DataSetArray[i + OFFSET_I2C_NUM_BYTES];
		CurrentDataIndex = i + OFFSET_I2C_DATA_START;

		if(DataSetArray[i + OFFSET_I2C_DIRECTION] == PRJ_WRITE){
			i2c_master_send(dpp2600_i2c, &DataSetArray[CurrentDataIndex], Bytes);
		}
		else if(DataSetArray[i + OFFSET_I2C_DIRECTION] == PRJ_READ){
			memset(g_ReadBuffer, 0x0, sizeof(g_ReadBuffer));
			i2c_master_recv(dpp2600_i2c, g_ReadBuffer, Bytes);
		}
		else if(DataSetArray[i + OFFSET_I2C_DIRECTION] == WRITE_NOT_FIXED1){
			i2c_master_send(dpp2600_i2c, &InitData_SequenceNumberLoading_Fixed1[SequnceNumberForInit][OFFSET_I2C_DATA_START], 5);
		}
		else if(DataSetArray[i + OFFSET_I2C_DIRECTION] == WRITE_NOT_FIXED2){
			i2c_master_send(dpp2600_i2c, &InitData_SequenceNumberLoading_Fixed2[SequnceNumberForInit][OFFSET_I2C_DATA_START], 5);
		}
		else{
			printk("[PRJ] : DPPDataInitializer : data is invalid !!\n");
			return -EINVAL;
		}
	}
	return 0;
}

void CMCDataInitializer(unsigned char* DataSetArray, int iNumArray)
{
	int i = 0;
	for(i = 0; i < iNumArray; i+=CMCTransactionNum){
		i2c_master_send(cmc622_i2c, &DataSetArray[i], CMCTransactionNum);
	}
}

void SetProjectorStatus(unsigned int enProjectorStatus)
{
	g_prevProjectorStatus = g_enProjectorStatus;
	g_enProjectorStatus = enProjectorStatus;
#ifdef CONFIG_HAS_EARLYSUSPEND
	if(g_enProjectorStatus==PRJ_ON_RGB_LCD) {
		register_early_suspend(&early_suspend);
	}
	else if(g_prevProjectorStatus==PRJ_ON_RGB_LCD) {
		unregister_early_suspend(&early_suspend);
	}
#endif // temporal policy for flash light on earlysuspend mode
}

unsigned int GetProjectorStatus()
{
	return g_enProjectorStatus;
}

void ProjectorPowerOnSequence()
{
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV >= HALO_REV02)
	gpio_set_value(OMAP_GPIO_MP_ON0, 1);
	msleep(1);
#endif
	gpio_set_value(OMAP_GPIO_MP_ON, 1);
	msleep(1);
	CMCPowerOnSequence();
#if BYPASS_CMC
	printk("[PRJ] %s : CMC Bypass\n", __func__);
#else
	printk("[PRJ] %s : NO CMC Bypass\n", __func__);
	CMCInitialization();
	msleep(1);
#endif
	gpio_set_value(OMAP_GPIO_EMURESET, 1);
	gpio_set_value(OMAP_GPIO_SYS_PWRGOOD, 1);
#ifdef USE_DPP2601
	msleep(100);		// TI guide for initializing DPP2601 from flash
#else
	msleep(500);		// DMC guide for initializing DPP2600 from flash
#endif
	Macro_DPPDataInitializer(InitData_RGBLedDisable);
	Macro_DPPDataInitializer(Output_Curtain_Enable);
	gpio_set_value(OMAP_GPIO_LEDDRV_ON, 1);
	msleep(4);
#if ENABLE_CMC_CABC
	printk("[PRJ] %s : ENABLE_CMC_CABC Enable\n", __func__);
	LEDFromPWM(0x01);
#endif

}

void ProjectorPowerOffSequence()
{
	gpio_set_value(OMAP_GPIO_LEDDRV_ON, 0);
	gpio_set_value(OMAP_GPIO_SYS_PWRGOOD, 0);
	msleep(1);
	gpio_set_value(OMAP_GPIO_EMURESET, 0);
	msleep(100);		// TI guide for DMD parking
	CMCPowerOffSequence();
	gpio_set_value(OMAP_GPIO_MP_ON, 0);
#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV >= HALO_REV02)
	msleep(1);
	gpio_set_value(OMAP_GPIO_MP_ON0, 0);
#endif

}

void CMCPowerOnSequence()
{
	gpio_set_value(OMAP_GPIO_CMC_RST, 1);
	gpio_set_value(OMAP_GPIO_CMC_SHDN, 1);
	gpio_set_value(OMAP_GPIO_CMC_BYPASS, 1);
	msleep(1);
	gpio_set_value(OMAP_GPIO_CMC_RST, 0);
	msleep(4);
	gpio_set_value(OMAP_GPIO_CMC_RST, 1);
	msleep(1);
#if BYPASS_CMC
	gpio_set_value(OMAP_GPIO_CMC_BYPASS, 0);
#endif
}

void CMCPowerOffSequence()
{
#if !BYPASS_CMC
	CMCDataInitializer(cmc622_edram_power_off, sizeof(cmc622_edram_power_off)/sizeof(cmc622_edram_power_off[0]));
	msleep(1);
#endif
	gpio_set_value(OMAP_GPIO_CMC_SHDN, 0);
	gpio_set_value(OMAP_GPIO_CMC_BYPASS, 0);
}

void Flash_LM3529_LoadData()
{
	int i;
	Macro_DPPDataInitializer(InitData_FlashDataLoading);
	msleep(3);
	Macro_DPPDataInitializer(InitData_ReadFlashData);
	if(g_ReadBuffer[2]!=0xFF)
	{
		FlashData[0][0] = g_ReadBuffer[3];
		FlashData[0][1] = g_ReadBuffer[2];
		for(i=1;i<10;i++)
		{
			Macro_DPPDataInitializer(InitData_ReadFlashData);
			FlashData[i][0] = g_ReadBuffer[3];
			FlashData[i][1] = g_ReadBuffer[2];
		}
		Macro_DPPDataInitializer(InitData_TransferCtrlToI2C);
		Write_LM3529_Calibration_Value();
		is_calibrated = 1;
		printk("[PRJ] Calibration setting is loaded from flash\n");
	}
	else
	{
		Macro_DPPDataInitializer(InitData_TransferCtrlToI2C);
		printk("[PRJ] Calibration value is NOT exist in flash\n");
		PreInitSequenceNumberLoading();
	}
}

void Write_LM3529_Calibration_Value()
{
	unsigned char LM_I2CData[2] = {0};
	int i;
	for(i=0;i<9;i++)
	{
		LM_I2CData[0] = (i*2)+1;
		LM_I2CData[1] = FlashData[i][0];
		i2c_master_send(lm3529_i2c, LM_I2CData, 2);
		LM_I2CData[0] = (i*2)+2;
		LM_I2CData[1] = FlashData[i][1];
		i2c_master_send(lm3529_i2c, LM_I2CData, 2);
	}
	LM_I2CData[0] = 0x19;
	LM_I2CData[1] = FlashData[9][0];
	i2c_master_send(lm3529_i2c, LM_I2CData, 2);
	SequnceNumberForInit = FlashData[9][0];
	printk("[PRJ] PreInitSequenceNumber from flash: %d\n", SequnceNumberForInit);
}

unsigned char Read_LM3529_Register(unsigned char reg_addr)
{
	struct i2c_msg xfer_msg[2];
	struct i2c_msg *msg;
	unsigned char ReadBuffer = 0;
	msg = &xfer_msg[0];
	msg->addr = lm3529_i2c->addr;
	msg->len = 1;
	msg->flags = 0;	/* Read the register value */
	msg->buf = &reg_addr;
	/* [MSG2] fill the data rx buffer */
	msg = &xfer_msg[1];
	msg->addr = lm3529_i2c->addr;
	msg->flags = I2C_M_RD;	/* Read the register value */
	msg->len = 1;	/* only 1 byte */
	msg->buf = &ReadBuffer;
	i2c_transfer(lm3529_i2c->adapter, xfer_msg, 2);
	return ReadBuffer;
}

void PreInitSequenceNumberLoading()
{
	int i;
	int cal_value[3];
	for(i=0;i<3;i++) {
		cal_value[i] = 256*Read_LM3529_Register((unsigned char)(i*2+2)) + Read_LM3529_Register((unsigned char)(i*2+1));
	}
	if(cal_value[0] != 385 || cal_value[1] !=385 || cal_value[2] != 385)
	{
		if(cal_value[0] > 1 && cal_value[0] < 800 && cal_value[1] > 1 && cal_value[1] < 800 && cal_value[2] > 1 && cal_value[2] < 800)
		{
			is_calibrated = 2;
		}
	}
	// Read High RGB Calibration value, if it is not written then default calibration value will be used

	if(is_calibrated)
	{
		SequnceNumberForInit = Read_LM3529_Register(LM3529_PREINIT_REG_ADDR);
		if(SequnceNumberForInit == 9)
		{
			SequnceNumberForInit = 1;
		}
		printk("[PRJ] PreInitSequenceNumber from LM3529: %d\n", SequnceNumberForInit);
	}
	else
	{
		Write_LM3529_Calibration_Value(); // Write default calibration value
		printk("[PRJ] Projector is NOT Calibrated!\n");
	}	
}

void ProjectorInitialization(unsigned int enProjectorStatus)
{
	if(g_prevProjectorStatus == PRJ_OFF) {
#ifndef USE_DPP2601
		Macro_DPPDataInitializer(InitData_InitialSetting);
		Macro_DPPDataInitializer(InitData_GreenCMTLoading);
		Macro_DPPDataInitializer(InitData_RedCMTLoading);
		Macro_DPPDataInitializer(InitData_BlueCMTLoading);
#endif
#ifdef USE_DPP2601
		if(!is_calibrated) {
			Flash_LM3529_LoadData();
		}
		else if(is_calibrated == 1)
		{
			Write_LM3529_Calibration_Value();
		}
		else
		{
			printk("[PRJ] PreInitSequenceNumber from LM3529: %d\n", SequnceNumberForInit);
		}
#else
		if(!is_calibrated) {
			SequnceNumberForInit = Read_LM3529_Register(LM3529_PREINIT_REG_ADDR);
			printk("[PRJ] PreInitSequenceNumber from LM3529: %d\n", SequnceNumberForInit);
		}
#endif

		if(Macro_DPPDataInitializer(InitData_SequenceNumberLoading)) {
			printk("[PRJ] ProjectorInitialization : ERROR :  InitData_SequenceNumberLoading\n");
			return;
		}
#ifndef USE_DPP2601
		Macro_DPPDataInitializer(InitData_DRCSetting);
#endif
		Macro_DPPDataInitializer(InitData_ResSRCLedMisc);
	}
	switch(enProjectorStatus){
		case PRJ_ON_RGB_LCD:
			Macro_DPPDataInitializer(Output_LCD_Data);
			
			if(PRJ_GetRotation()==PRJ_ROTATE_270){
				Macro_DPPDataInitializer(Output_Rotate_270);
			}
			else if(PRJ_GetRotation()==PRJ_ROTATE_180){
				Macro_DPPDataInitializer(Output_Rotate_180);
			}
			else if(PRJ_GetRotation()==PRJ_ROTATE_90){
				Macro_DPPDataInitializer(Output_Rotate_90);
			}
			else {
				Macro_DPPDataInitializer(Output_Rotate_0);
			}
			break;
		case FLASHLIGHT_WHITE:
			Macro_DPPDataInitializer(Output_FlashLight_WHITE);
			break;
		case FLASHLIGHT_RED:
			Macro_DPPDataInitializer(Output_FlashLight_RED);
			break;
		case FLASHLIGHT_GREEN:
			Macro_DPPDataInitializer(Output_FlashLight_GREEN);
			break;
		case FLASHLIGHT_BLUE:
			Macro_DPPDataInitializer(Output_FlashLight_BLUE);
			break;
		case PRJ_CHECKERBOARD:
			Macro_DPPDataInitializer(Output_Checkerboard);
			break;
	}
	if(g_prevProjectorStatus == PRJ_OFF) {
		PRJ_SetBrightness(PRJ_GetBrightness());
		Macro_DPPDataInitializer(InitData_RGBLedEnable);
	}
	Macro_DPPDataInitializer(Output_Curtain_Disable);
}

void CMCInitialization()
{
	CMCDataInitializer(cmc622_init_common, sizeof(cmc622_init_common)/sizeof(cmc622_init_common[0]));
	if(g_ProjectorFunction.bHighAmbientLight)
	{
		CMCDataInitializer(cmc622_init_high_ambient_light, sizeof(cmc622_init_high_ambient_light)/sizeof(cmc622_init_high_ambient_light[0]));
	}
	else
	{
		CMCDataInitializer(cmc622_init_low_ambient_light, sizeof(cmc622_init_low_ambient_light)/sizeof(cmc622_init_low_ambient_light[0]));
	}
}

unsigned int BrightnessInit()
{
	return 0;
}

void LEDFromPWM(unsigned char pwmon)
{
	unsigned char LM_I2CData[2] = {0};
	//LM3529
	LM_I2CData[0] = 0x14;		//address
	LM_I2CData[1] = pwmon;		//data
	i2c_master_send(lm3529_i2c, LM_I2CData, 2);
}

void PRJ_TurnOn(unsigned int enProjectorStatus)
{
	if(g_prevProjectorStatus == PRJ_OFF) {
		ProjectorPowerOnSequence();
	}
	else {
		if (g_prevProjectorStatus == PRJ_ON_RGB_LCD) {
#if ENABLE_CMC_CABC
			LEDFromPWM(0x00); // Disable CABC Control
#endif
		}
		else if(GetProjectorStatus() == PRJ_ON_RGB_LCD) {
#if ENABLE_CMC_CABC
			LEDFromPWM(0x01); // Enable CABC Control
#endif
		}
		Macro_DPPDataInitializer(Output_Curtain_Enable);
	}
	ProjectorInitialization(enProjectorStatus);
}

void PRJ_TurnOff()
{
	ProjectorPowerOffSequence();
}

void PRJ_SetRotation(unsigned int bLandscape)
{
	if(bLandscape != PRJ_GetRotation() && GetProjectorStatus() == PRJ_ON_RGB_LCD){
		if(bLandscape == PRJ_ROTATE_270){
			Macro_DPPDataInitializer(Output_Curtain_Enable);
			Macro_DPPDataInitializer(Output_Rotate_270);
			msleep(100);
			Macro_DPPDataInitializer(Output_Curtain_Disable);
		}
		else if(bLandscape == PRJ_ROTATE_180){
			Macro_DPPDataInitializer(Output_Curtain_Enable);
			Macro_DPPDataInitializer(Output_Rotate_180);
			msleep(100);
			Macro_DPPDataInitializer(Output_Curtain_Disable);
		}
		else if(bLandscape == PRJ_ROTATE_90){
			Macro_DPPDataInitializer(Output_Curtain_Enable);
			Macro_DPPDataInitializer(Output_Rotate_90);
			msleep(100);
			Macro_DPPDataInitializer(Output_Curtain_Disable);
		}
		else{
			Macro_DPPDataInitializer(Output_Curtain_Enable);
			Macro_DPPDataInitializer(Output_Rotate_0);
			msleep(100);
			Macro_DPPDataInitializer(Output_Curtain_Disable);
		}
	}

	g_bLandscape = bLandscape;
}

unsigned int PRJ_GetRotation()
{
	return g_bLandscape;
}

void PRJ_SetBrightness(unsigned int enBrightnessLevel)
{
	unsigned char LM_Brightness[2] = {0};

	if(GetProjectorStatus() != PRJ_OFF){
		LM_Brightness[0] = 0x0;	//register address(00H : LM Bank_SEL)

		switch(enBrightnessLevel){
			case PRJ_HIGH:
				LM_Brightness[1] = 0x0;	//register data : High level(default)
				break;
			case PRJ_MIDDLE:
				LM_Brightness[1] = 0x1;	//register data : Middle level
				break;
			case PRJ_LOW:
				LM_Brightness[1] = 0x2;	//register data : Low level
				break;
			default:
				LM_Brightness[1] = 0x0;
				break;
		}
		i2c_master_send(lm3529_i2c, LM_Brightness, 2);
	}

	g_enBrightnessLevel = enBrightnessLevel;
}

int PRJ_GetBrightness()
{
	return g_enBrightnessLevel;
}

void PRJ_SetRotationLock(int bRotationLock)
{
	if(PRJ_GetRotationLock() != bRotationLock) {
		g_ProjectorFunction.bRotationLock = bRotationLock;
	}
}

int PRJ_GetRotationLock()
{
	return g_ProjectorFunction.bRotationLock;
}

void PRJ_SetCurtainEnable(int bCurtainEnable)
{
	if(PRJ_GetCurtainEnable() != bCurtainEnable) {
		if(GetProjectorStatus() != PRJ_OFF) {
			if(bCurtainEnable) {
				Macro_DPPDataInitializer(Output_Curtain_Enable);
			}
			else {
				Macro_DPPDataInitializer(Output_Curtain_Disable);
			}
		}
		g_ProjectorFunction.bCurtainEnable = bCurtainEnable;
	}
}

int PRJ_GetCurtainEnable()
{
	return g_ProjectorFunction.bCurtainEnable;
}

void PRJ_SetHighAmbientLight(int bHighAmbientLight)
{
	if(PRJ_GetHighAmbientLight() != bHighAmbientLight) {
		if(GetProjectorStatus() == PRJ_ON_RGB_LCD){
			Macro_DPPDataInitializer(Output_Curtain_Enable);
			if(bHighAmbientLight) {
				CMCDataInitializer(cmc622_init_high_ambient_light, sizeof(cmc622_init_high_ambient_light)/sizeof(cmc622_init_high_ambient_light[0]));
			}
			else {
				CMCDataInitializer(cmc622_init_low_ambient_light, sizeof(cmc622_init_low_ambient_light)/sizeof(cmc622_init_low_ambient_light[0]));
			}
			msleep(100);
			Macro_DPPDataInitializer(Output_Curtain_Disable);
		}
		g_ProjectorFunction.bHighAmbientLight = bHighAmbientLight;
	}
}

int PRJ_GetHighAmbientLight()
{
	return g_ProjectorFunction.bHighAmbientLight;
}

static int __devinit dpp2600_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id)
{
        dpp2600_i2c = client;
        return 0;
}

static __devexit int dpp2600_i2c_remove(struct i2c_client *client)
{
        dpp2600_i2c = NULL;
        return 0;
}

static const struct i2c_device_id dpp2600_i2c_id[] = {
        { "dpp2600", 0 },
        { }
};
MODULE_DEVICE_TABLE(dpp2600_i2c, dpp2600_i2c_id);

static struct i2c_driver dpp2600_i2c_driver = {
	.driver = {
		.name = "dpp2600",
		.owner = THIS_MODULE,
	},
	.probe = dpp2600_i2c_probe,
	.remove = __devexit_p(dpp2600_i2c_remove),
	.id_table = dpp2600_i2c_id,
};

static int __devinit lm3529_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id)
{
        lm3529_i2c = client;
        return 0;
}

static __devexit int lm3529_i2c_remove(struct i2c_client *client)
{
        lm3529_i2c = NULL;
        return 0;
}

static const struct i2c_device_id lm3529_i2c_id[] = {
        { "lm3529", 0 },
        { }
};
MODULE_DEVICE_TABLE(lm3529_i2c, lm3529_i2c_id);

static struct i2c_driver lm3529_i2c_driver = {
	.driver = {
		.name = "lm3529",
		.owner = THIS_MODULE,
	},
	.probe = lm3529_i2c_probe,
	.remove = __devexit_p(lm3529_i2c_remove),
	.id_table = lm3529_i2c_id,
};

static int __devinit cmc622_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id)
{
        cmc622_i2c = client;
        return 0;
}

static __devexit int cmc622_i2c_remove(struct i2c_client *client)
{
        cmc622_i2c = NULL;
        return 0;
}

static const struct i2c_device_id cmc622_i2c_id[] = {
        { "cmc622", 0 },
        { }
};
MODULE_DEVICE_TABLE(cmc622_i2c, cmc622_i2c_id);

static struct i2c_driver cmc622_i2c_driver = {
	.driver = {
		.name = "cmc622",
		.owner = THIS_MODULE,
	},
	.probe = cmc622_i2c_probe,
	.remove = __devexit_p(cmc622_i2c_remove),
	.id_table = cmc622_i2c_id,
};

static int projector_module_open(struct inode *inode, struct file *file)
{
	return 0;
}

static int projector_module_release(struct inode *inode, struct file *file)
{
	return 0;
}

static int projector_module_ioctl(struct inode *inode, struct file *file,
		       unsigned int cmd, unsigned long arg)
{
	int ret = 0;
	switch (cmd) {
	case IOCTL_PROJECTOR_SET_STATE:
		if(arg !=GetProjectorStatus() && arg < PRJ_MAX_STATE)
		{
			PRJ_SetCurtainEnable(false);
			SetProjectorStatus(arg);
			if(arg==PRJ_OFF) {
				PRJ_TurnOff();
			}
			else {
				PRJ_TurnOn(arg);
				if(!is_calibrated) {
					ret = -1;
				}
			}
		}
		break;
	case IOCTL_PROJECTOR_GET_STATE:
		ret = GetProjectorStatus();
		break;
	case IOCTL_PROJECTOR_SET_ROTATION:
		if(!g_ProjectorFunction.bRotationLock && arg < PRJ_MAX_ROTATE)
		{
			PRJ_SetRotation(arg);
		}
		break;
	case IOCTL_PROJECTOR_GET_ROTATION:
		ret = PRJ_GetRotation();
		break;
	case IOCTL_PROJECTOR_SET_BRIGHTNESS:
		PRJ_SetBrightness(arg);
		break;
	case IOCTL_PROJECTOR_GET_BRIGHTNESS:
		ret = PRJ_GetBrightness();
		break;
	case IOCTL_PROJECTOR_SET_FUNCTION:
		if(arg & (0x1 << ROTATION_LOCK)) {
			PRJ_SetRotationLock(true);
		}
		else {
			PRJ_SetRotationLock(false);
		}
		if (arg& (0x1 << CURTAIN_ENABLE)) {
			PRJ_SetCurtainEnable(true);
		}
		else {
			PRJ_SetCurtainEnable(false);
		}
		if(arg & (0x1 << HIGH_AMBIENT_LIGHT)) {
			PRJ_SetHighAmbientLight(true);
		}
		else {
			PRJ_SetHighAmbientLight(false);
		}
		break;
	case IOCTL_PROJECTOR_GET_FUNCTION:
		if(PRJ_GetRotationLock()) {
			ret |= (0x1 << ROTATION_LOCK);
		}
		if(PRJ_GetCurtainEnable()) {
			ret |= (0x1 << CURTAIN_ENABLE);
		}
		if(PRJ_GetHighAmbientLight()) {
			ret |= (0x1 << HIGH_AMBIENT_LIGHT);
		}
		break;
	default:
		printk("unknown cmd = %x\n", cmd);
		break;
	}
	return ret;
}

#ifdef CONFIG_HAS_EARLYSUSPEND
void projector_module_early_suspend(struct early_suspend *h)
{
	PRJ_TurnOff();
}

void projector_module_late_resume(struct early_suspend *h)
{
	PRJ_TurnOn(PRJ_ON_RGB_LCD);
}
#endif

static struct file_operations projector_module_fops = {
	.owner = THIS_MODULE,
	.open = projector_module_open,
	.ioctl = projector_module_ioctl,
	.release = projector_module_release,
};

static struct miscdevice projector_module_device = {
	.minor = MISC_DYNAMIC_MINOR,
	.name = "secProjector",
	.fops = &projector_module_fops,
};

static int __init projector_module_init(void)
{
	int ret;
	ret = i2c_add_driver(&dpp2600_i2c_driver);
	ret |= i2c_add_driver(&lm3529_i2c_driver);
	ret |= i2c_add_driver(&cmc622_i2c_driver);
	ret |= misc_register(&projector_module_device);
	if (ret) 
	{
		printk("Projector driver registration failed!\n");
	}
	SetProjectorStatus(PRJ_OFF);
	PRJ_SetRotationLock(false);
	PRJ_SetCurtainEnable(false);
	PRJ_SetHighAmbientLight(false);

	return ret;
}
module_init(projector_module_init);

static void __exit projector_module_exit(void)
{
	i2c_del_driver(&dpp2600_i2c_driver);
	i2c_del_driver(&lm3529_i2c_driver);
	i2c_del_driver(&cmc622_i2c_driver);
	misc_deregister(&projector_module_device);
}
module_exit(projector_module_exit);

MODULE_DESCRIPTION("Samsung projector module driver");
MODULE_AUTHOR("Heetae Ahn <heetae82.ahn@samsung.com>");
MODULE_LICENSE("GPL");
