#ifndef	__PROJECTOR_H__
#define	__PROJECTOR_H__

#ifdef CONFIG_MACH_HALO
#if (CONFIG_HALO_REV == HALO_REV00)
#define BYPASS_CMC			(1)
#elif (CONFIG_HALO_REV >= HALO_REV01)
#define USE_DPP2601
#define BYPASS_CMC			(0)
#endif
#endif
#if (BYPASS_CMC)
#define ENABLE_CMC_CABC 	(0)
#else
#define ENABLE_CMC_CABC 	(1)
#endif
#define PRJ_DEFAULT_LANDSCAPE

enum {
	IOCTL_PROJECTOR_SET_STATE = 1,
	IOCTL_PROJECTOR_GET_STATE,
	IOCTL_PROJECTOR_SET_ROTATION,
	IOCTL_PROJECTOR_GET_ROTATION,
	IOCTL_PROJECTOR_SET_BRIGHTNESS,
	IOCTL_PROJECTOR_GET_BRIGHTNESS,
	IOCTL_PROJECTOR_SET_FUNCTION,
	IOCTL_PROJECTOR_GET_FUNCTION,
};

enum {
	PRJ_WRITE = 0,
	PRJ_READ,
	WRITE_NOT_FIXED1,
	WRITE_NOT_FIXED2
};

enum {
	PRJ_OFF = 0,
	PRJ_ON_RGB_LCD ,
	FLASHLIGHT_WHITE,
	FLASHLIGHT_RED,
	FLASHLIGHT_GREEN,
	FLASHLIGHT_BLUE,
	PRJ_CHECKERBOARD,
	PRJ_MAX_STATE
};

enum {
	PRJ_HIGH = 0,
	PRJ_MIDDLE,
	PRJ_LOW
};

enum {
	PRJ_ROTATE_0 = 0,
	PRJ_ROTATE_90,
	PRJ_ROTATE_180,
	PRJ_ROTATE_270,
	PRJ_MAX_ROTATE
};

enum {
	ROTATION_LOCK = 0,
	CURTAIN_ENABLE,
	HIGH_AMBIENT_LIGHT
};

struct ProjectorFunction {
	int bRotationLock;
	int bCurtainEnable;
	int bHighAmbientLight;
};

#ifdef CONFIG_HAS_EARLYSUSPEND
void projector_module_early_suspend(struct early_suspend *h);
void projector_module_late_resume(struct early_suspend *h);
#endif
int DPPDataInitializer(unsigned char* DataSetArray, int iNumArray);
void CMCDataInitializer(unsigned char* DataSetArray, int iNumArray);
void SetProjectorStatus(unsigned int enProjectorStatus);
unsigned int GetProjectorStatus(void);
void ProjectorPowerOnSequence(void);
void ProjectorPowerOffSequence(void);
void CMCPowerOnSequence(void);
void CMCPowerOffSequence(void);
void ReadDPPFlashData(void);
void Flash_LM3529_LoadData(void);
void Write_LM3529_Calibration_Value(void);
unsigned char Read_LM3529_Register(unsigned char reg_addr);
void PreInitSequenceNumberLoading(void);
void ProjectorInitialization(unsigned int enProjectorStatus);
void CMCInitialization(void);
void LEDFromPWM(unsigned char pwmon);
unsigned int BrightnessInit(void);
void PRJ_TurnOn(unsigned int enProjectorStatus);
void PRJ_TurnOff(void);
void PRJ_SetRotation(unsigned int bLandscape);
unsigned int PRJ_GetRotation(void);
void PRJ_SetBrightness(unsigned int enBrightnessLevel);
int PRJ_GetBrightness(void);
void PRJ_SetRotationLock(int bRotationLock);
int PRJ_GetRotationLock(void);
void PRJ_SetCurtainEnable(int bCurtainEnable);
int PRJ_GetCurtainEnable(void);
void PRJ_SetHighAmbientLight(int bHighAmbientLight);
int PRJ_GetHighAmbientLight(void);
static int __devinit dpp2600_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id);
static __devexit int dpp2600_i2c_remove(struct i2c_client *client);
static int __devinit lm3529_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id);
static __devexit int lm3529_i2c_remove(struct i2c_client *client);
static int __devinit cmc622_i2c_probe(struct i2c_client *client,
                const struct i2c_device_id *id);
static __devexit int cmc622_i2c_remove(struct i2c_client *client);
static int projector_module_open(struct inode *inode, struct file *file);
static int projector_module_release(struct inode *inode, struct file *file);
static int projector_module_ioctl(struct inode *inode, struct file *file,
		       unsigned int cmd, unsigned long arg);
static int __init projector_module_init(void);
static void __exit projector_module_exit(void);

#endif	//#ifndef	__PROJECTOR_H__
