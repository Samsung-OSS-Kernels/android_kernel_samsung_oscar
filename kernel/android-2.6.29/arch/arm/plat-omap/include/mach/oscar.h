#ifndef __OSCAR_HEADER__
#define __OSCAR_HEADER__

//#include "mux-omap3.h"

extern u32 hw_revision;


#define CONFIG_OSCAR_EMU00			10	/* EMUL00 */
#define CONFIG_OSCAR_EMU01			11	/* EMUL01 */
#define CONFIG_OSCAR_EMU02			12	/* EMUL02 */

#define CONFIG_OSCAR_REV00				20	/* REV00 */
#define CONFIG_OSCAR_REV00_EMUL		25	/* REV00 EMUL */
#define CONFIG_OSCAR_REV01				30	/* REV01 */
#define CONFIG_OSCAR_REV02				40	/* REV02 */
#define CONFIG_OSCAR_REV03				50	/* REV03 */
#define CONFIG_OSCAR_REV04				60	/* REV04 */
#define CONFIG_OSCAR_REV05				70	/* REV05 */


#define CONFIG_OSCAR_REV		CONFIG_OSCAR_HW_REV 

#define CONFIG_BOARD_NAME			"OSCAR"	

#if (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU00)
#define CONFIG_OSCAR_BOARD_REV			1
#define CONFIG_REV_STR				"EMUL 00"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU01)
#define CONFIG_OSCAR_BOARD_REV			2
#define CONFIG_REV_STR				"EMUL 01"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_EMU02)
#define CONFIG_OSCAR_BOARD_REV			3
#define CONFIG_REV_STR				"EMUL 02"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV00) || (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV00_EMUL)
#define CONFIG_OSCAR_BOARD_REV			4
#define CONFIG_REV_STR				"REV 00"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV01)
#define CONFIG_OSCAR_BOARD_REV			5
#define CONFIG_REV_STR				"REV 01"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV02)
#define CONFIG_OSCAR_BOARD_REV			6
#define CONFIG_REV_STR				"REV 02"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV03)
#define CONFIG_OSCAR_BOARD_REV			7
#define CONFIG_REV_STR				"REV 03"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV04)
#define CONFIG_OSCAR_BOARD_REV			8
#define CONFIG_REV_STR				"REV 04"
#elif (CONFIG_OSCAR_REV == CONFIG_OSCAR_REV05)
#define CONFIG_OSCAR_BOARD_REV			9
#define CONFIG_REV_STR				"REV 05"
#else
#error "Not Suport OSCAR REVISION"
#endif

/*
 * Parameter Item Enumerators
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

#define LCD_LEVEL			    6	/* lcd level */
#define BOOT_DELAY			  0	/* wait 0 second */
#define LOAD_RAMDISK			0	/* do not load ramdisk into ram */
#define SWITCH_SEL			  3	/* set uart and usb path to pda */
#define PHONE_DEBUG_ON		0	/* set phone debug mode */
#define BL_DIM_TIME			  6	/* set backlight dimming time */
#define MELODY_MODE			  1	/* set melody mode (sound -> 0, slient -> 1) */
#define DOWNLOAD_MODE			0	/* set download mode */
#define NATION_SEL			  0	/* set nation specific configuration */
#define SET_DEFAULT_PARAM	0	/* set default param */
#define FLAG_EFS_CLEAR		0
#define LANG_SEL			    0
#define VERSION_LINE			"I8320BUIC1"	/* set image version info */
#define RECOVERY_STATE		0	/* set recovery state (0:done, 1:on-going */
#define CONSOLE_MODE			0	/* console mode (0:off, 1:on) */
#define TERMINAL_SPEED                  baud_115200

#define COMMAND_LINE			"root=/dev/tfsr5 rw console=ttyS2,115200n8 init=/init "\
					"videoout=omap_vout omap_vout.video1_numbuffers=6 omap_vout.vid1_static_vrfb_alloc=y "\
					"omap_vout.video2_numbuffers=6 omap_vout.vid2_static_vrfb_alloc=y omapfb.vram=\"0:4M\" "\
					"vram=4M,0x%08x omap_version=\"3430\""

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
