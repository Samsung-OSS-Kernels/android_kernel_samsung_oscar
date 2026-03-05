#ifndef __HALO_HEADER__
#define __HALO_HEADER__

/* HALO config definition */

#define HALO_REV00		0	/* EMUL_REV00, REAL_REV00 */
#define HALO_REV01		1	/* REAL_REV01 */
#define HALO_REV02		2	/* REAL_REV02 */
#define HALO_REV03		3	/* REAL_REV03 */
#define HALO_REV04		4	/* REAL_REV04 */
#define HALO_REV05		5	/* REAL_REV04 */


#define CONFIG_HALO_REV			CONFIG_HALO_HW_REV

#if (CONFIG_HALO_REV == HALO_REV00)
#define CONFIG_REV_STR				"REV 00-REAL"
#elif (CONFIG_HALO_REV == HALO_REV01)
#define CONFIG_REV_STR				"REV 01-REAL"
#elif (CONFIG_HALO_REV == HALO_REV02)
#define CONFIG_REV_STR				"REV 02-REAL"
#elif (CONFIG_HALO_REV == HALO_REV03)
#define CONFIG_REV_STR				"REV 03-REAL"
#elif (CONFIG_HALO_REV == HALO_REV04)		
#define CONFIG_REV_STR				"REV 04-REAL"
#elif (CONFIG_HALO_REV == HALO_REV05)		
#define CONFIG_REV_STR				"REV 05-REAL"
#else
#error "Not Suport HALO REVISION"
#endif

/*
 * Partition Information
 */
#define COUNT_PARAM_FILE1		7
#define COUNT_PARAM_FILE2   (MAX_PARAM - COUNT_PARAM_FILE1)
#define MAX_PARAM			      50
#define MAX_INTEGER_PARAM   40
#define MAX_STRING_PARAM		10
 
typedef enum {
	__LCD_LEVEL		      = 0,
	__SWITCH_SEL		    = 1,
	__SET_DEFAULT_PARAM	= 2,
	__NATION_SEL		    = 3,
	__DOWNLOAD_MODE 	  = 4,
	__FLAG_EFS_CLEAR	  = 5, 
	__LANG_SEL		      = 6, 
	__SERIAL_SPEED		  = 7,
	__LOAD_RAMDISK		  = 8,
	__BOOT_DELAY		    = 9,
	__PHONE_DEBUG_ON	  = 10,
	__BL_DIM_TIME		    = 11,
	__MELODY_MODE		    = 12,
	__PARAM_INT_11		  = 13,
	__RECOVERY_STATE		= 14,
	__CONSOLE_MODE		  = 15,
	__STR_PARAM_START	  = MAX_INTEGER_PARAM,
	__VERSION		        = __STR_PARAM_START,
	__CMDLINE		        = __STR_PARAM_START + 1,
	__DELTA_LOCATION	  = __STR_PARAM_START + 2,
	__PARAM_STR_3		    = __STR_PARAM_START + 3,	
	__PARAM_STR_4		    = __STR_PARAM_START + 4,
} param_idx;

/*
 * Parameter Values
 */
#define PARAM_PART_BML_ID	4

#define LCD_LEVEL			6	/* lcd level */
#define BOOT_DELAY			0	/* wait 0 second */
#define LOAD_RAMDISK			0	/* do not load ramdisk into ram */
#define SWITCH_SEL			3	/* set uart and usb path to pda */
#define PHONE_DEBUG_ON			0	/* set phone debug mode */
#define BL_DIM_TIME			6	/* set backlight dimming time */
#define MELODY_MODE			1	/* set melody mode (sound -> 0, slient -> 1) */
#define DOWNLOAD_MODE			0	/* set download mode */
#define NATION_SEL			0	/* set nation specific configuration */
#define SET_DEFAULT_PARAM		0	/* set default param */
#define FLAG_EFS_CLEAR			0
#define LANG_SEL			0
#define VERSION_LINE			"I8320BUIC1"	/* set image version info */
#define RECOVERY_STATE		0	/* set recovery state (0:done, 1:on-going */
#define CONSOLE_MODE			0	/* console mode (0:off, 1:on) */
#define TERMINAL_SPEED                  baud_115200

#define COMMAND_LINE			"root=/dev/tfsr5 rw console=ttyS2,115200n8 init=/init "\
					"videoout=omap_vout omap_vout.video1_numbuffers=6 omap_vout.vid1_static_vrfb_alloc=y "\
					"omap_vout.video2_numbuffers=6 omap_vout.vid2_static_vrfb_alloc=y omapfb.vram=\"0:4M\" "\
					"vram=4M,0x%08x"

/* REBOOT_MODE */
#define REBOOT_MODE_NONE                0
#define REBOOT_MODE_DOWNLOAD            1
#define REBOOT_MODE_CHARGING            3
#define REBOOT_MODE_RECOVERY            4
#define REBOOT_MODE_ARM11_FOTA          5
#define REBOOT_MODE_ARM9_FOTA           6

typedef enum {
	baud_1200,
	baud_2400,
	baud_4800,
	baud_9600,
	baud_19200,
	baud_38400,
	baud_57600,
	baud_115200,
	baud_230400,
	baud_380400,
	baud_460800,
	baud_921600
} serial_baud_t;

#endif
