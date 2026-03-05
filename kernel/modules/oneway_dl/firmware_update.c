#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <getopt.h>

#include <sys/ioctl.h>

#ifdef	_DEBUG
#ifdef	SEC_USE_KMSG_LOG
static int g_nLogFd = -1;
void debug_log_init(void)
{
	static const char *szName = "/dev/__kmsg__";
	if (mknod(szName, S_IFCHR | 0600, (1 << 8) | 11) == 0) {
		g_nLogFd = open(szName, O_WRONLY);
		fcntl(g_nLogFd, F_SETFD, O_WRONLY);
		unlink(szName);
	}
}				/* end function debug_log_init */

void debug_log_write(const char *ap_cFmt, ...)
{
	char szTmpBuf[2048];
	va_list vlMarker;

	if (g_nLogFd < 0)
		return;

	va_start(vlMarker, ap_cFmt);
	vsnprintf(szTmpBuf, 2048, ap_cFmt, vlMarker);
	szTmpBuf[2048 - 1] = '\0';
	va_end(vlMarker);
	write(g_nLogFd, szTmpBuf, strlen(szTmpBuf));
}				/* end function debug_log_write */

#define dprintf(s, args...)\
	debug_log_write( "[FIRMWARE_UPDATE] %d - " s, __LINE__,  ##args )
#else
#define dprintf(s, args...)\
	printf( "[FIRMWARE_UPDATE] %d - " s, __LINE__,  ##args )
#endif /* SEC_USE_KMSG_LOG */
#else
#define	dprintf(s, args...)
#endif /* _DEBUG */

#define DPRAM_DRIVER_FILE		"/dev/dpram0"
#define ONEWAY_DRIVER_FILE 		"/dev/oneway_dl"

#define FRAME_SIZE			0x2000	// 8K
#define BOOT_IMAGE_SIZE			0x20000	// 128K

#define MAX_IMAGE_SIZE			( 16 * 1024 * 1024 )	// 15M

// IOCTL Command
#define IOC_SEC_MAGIC		0xF0
#define DPRAM_ALL_STOP		_IO( IOC_SEC_MAGIC, 0xD0 )	// For Oneway D/L
#define ONEWAY_DL_INIT		_IO( IOC_SEC_MAGIC, 0xD1 )
#define ENTER_ONEWAY_DL_MODE	_IO( IOC_SEC_MAGIC, 0xD2 )
#define BOOT_SEND_REQEUST	_IO( IOC_SEC_MAGIC, 0xD3 )
#define CHECK_READY_NOTI	_IO( IOC_SEC_MAGIC, 0xD4 )
#define DOWNLOAD_START_REQEUST	_IO( IOC_SEC_MAGIC, 0xD5 )
#define MAIN_SEND_REQEUST	_IO( IOC_SEC_MAGIC, 0xD6 )
#define DOWNLOAD_SEND_DONE_REQ _IO( IOC_SEC_MAGIC, 0xD7 )

static char *g_RadioImage = NULL;
static FILE *g_CommandPipe = NULL;

static char *dpram_node_file;
static char *oneway_node_file;
int dpram_fp;
int oneway_fp;
int radioImage_fp;

static char radioImage[MAX_IMAGE_SIZE];

static inline void set_progress(float fraction)
{
	if (g_CommandPipe != NULL)
		fprintf(g_CommandPipe, "set_progress %f\n", fraction);
	else
		fprintf(stdout, "set_progress %f\n", fraction);
	dprintf("set_progress %f\n", fraction);
}

static inline void show_progress(float portion, int durations)
{
	if (g_CommandPipe != NULL)
		fprintf(g_CommandPipe, "progress %f %d\n", portion, durations);
	else
		fprintf(stdout, "progress %f %d\n", portion, durations);
	dprintf("progress %f %d\n", portion, durations);
}

static unsigned long calc_total_frame(unsigned long nDividend,
				      unsigned long nDivisor)
{
	unsigned long nCompVal1 = 0;
	unsigned long nCompVal2 = 0;

	dprintf( "%d %d\n", nDividend, nDivisor );

	nCompVal1 = (unsigned long)(nDividend / nDivisor);
	nCompVal2 = (unsigned long)(nDividend - (nCompVal1 * nDivisor));

	if (nCompVal2 > 0) {
		dprintf( "val2 : %d\n", nCompVal2 );

		nCompVal1++;
	}
	dprintf( "result %d\n", nCompVal1 );

	return nCompVal1;
}

int main(int argc, char **argv)
{
#ifdef	_DEBUG
	debug_log_init();
#endif	/* _DEBUG */
	const struct option options[] = {
		{"cmd_pipe", required_argument, NULL, 'p'},
		{"radio_image", required_argument, NULL, 'i'},
		{NULL, 0, NULL, 0},
	};

	unsigned long i = 0;
	float portion = 0.0;
	float nextportion = 0.0;
	float portionTemp = 0.0;
	int durations = 0;

	ssize_t nTotalSize = 0;
	unsigned long nTotalFrame = 0;
	unsigned long nBootFrame = 0;
	unsigned long nMainFrame = 0;
	ssize_t nWritenBytes = 0;

	int pImage = 0;

	unsigned int boot_send_retry_count = 0;
	unsigned int check_ready_retry_count = 0;
	unsigned int down_start_req_retry_count = 0;
	unsigned int main_send_req_retry_count = 0;
	unsigned int down_send_done_retry_count = 0;

	portion = 0.0;
	nextportion = 0.0;
	durations = 1;

	if (argc < 3) {
		fprintf(stderr,	"usage: firmware_updater"
				" --cmd_pipe=pipe"
				" --radio_image=/tmp/radio.img\n");
		return 0;
	}

	dprintf("Download Modem Binary, Start!\n");

	int arg = '?';
	while ((arg = getopt_long(argc, argv, "", options, NULL)) != -1) {
		switch (arg) {
		case 'p':
			g_CommandPipe = fdopen(atoi(optarg), "w");
			break;
		case 'i':
			g_RadioImage = optarg;
			break;
		case '?':
			dprintf("Unknown option: %s\n",
				optarg == NULL ? "NULL" : optarg);
			break;
		}
	}

	if (g_RadioImage == NULL) {
		dprintf("Argument invalid, radio image missed!\n");

		exit(-1);
	}

	portion = 0.01;
	show_progress(portion, durations);

	// download radio image to CP storage

	dprintf("Dpram Driver Open.\n");

	// dpram driver all stop
	dpram_node_file = DPRAM_DRIVER_FILE;
	dpram_fp = open((char *)dpram_node_file, O_RDWR);

	while ((dpram_fp < 0) && (errno == 0x10)) {
		// Device or resource busy
		dprintf("Dpram Open Busy, Retry...\n");
		dprintf("Wait 2 sec........\n");

		sleep(2);

		dpram_fp = open((char *)dpram_node_file, O_RDWR);
	}

	portion = 0.03;
	show_progress(portion, durations);

	if (dpram_fp < 0) {
		dprintf("Dpram Open errno: [0x%x,%s]\n", errno,
			strerror(errno));
	} else {
		dprintf( "Dpram Driver Exist.\n" );

		if (ioctl(dpram_fp, DPRAM_ALL_STOP) < 0) {
			dprintf("Dpram Ioctl errno: [0x%x,%s]\n", errno,
				strerror(errno));

			exit(-1);
		}

		close(dpram_fp);
		dprintf("Dpram Driver close.\n");
	}

	portion = 0.05;
	show_progress(portion, durations);

	// oneway dl driver open
	dprintf("Oneway dl Driver Open.\n");

	oneway_node_file = ONEWAY_DRIVER_FILE;
	oneway_fp = open((char *)oneway_node_file, O_RDWR);
	if (oneway_fp < 0) {
		dprintf("Oneway dl Open errno: [0x%x,%s]\n", errno,
			strerror(errno));

		exit(-1);
	}
	// oneway dl init setting
	if (ioctl(oneway_fp, ONEWAY_DL_INIT) < 0) {
		dprintf("Oneway Ioctl errno: [0x%x,%s]\n", errno,
			strerror(errno));

		exit(-1);
	}
	dprintf("Oneway dl Init Done.\n");

Retry_Oneway_DL:

	durations = 1;

	// enter oneway dl mode
	if (ioctl(oneway_fp, ENTER_ONEWAY_DL_MODE) < 0) {
		dprintf("Oneway Ioctl errno: [0x%x,%s]\n", errno,
			strerror(errno));

		exit(-1);
	}
	dprintf("Enter Oneway dl Mode Done.\n");

	portion = 0.06;
	show_progress(portion, durations);

	// read radio image
	radioImage_fp = open((char *)g_RadioImage, O_RDONLY);
	if (radioImage_fp < 0) {
		dprintf("Radio Image Open errno: [0x%x,%s]\n", errno,
			strerror(errno));

		exit(-1);
	}

	nTotalSize = read(radioImage_fp, radioImage, MAX_IMAGE_SIZE);
	if (nTotalSize < 0) {
		dprintf("Radio Image Read errno: [0x%x,%s]\n", errno,
			strerror(errno));

		exit(-1);
	}
	dprintf("Total Image Size : %lu\n", (unsigned long)nTotalSize);

	portion = 0.09;
	show_progress(portion, durations);

	// calculate radio image
	nTotalFrame = calc_total_frame((unsigned long)nTotalSize, FRAME_SIZE);
	dprintf( "Total Image Frame : %lu\n", nTotalFrame );

	nBootFrame = calc_total_frame(BOOT_IMAGE_SIZE, FRAME_SIZE);
	dprintf( "Boot Image Frame : %lu\n", nBootFrame );

	nMainFrame = nTotalFrame - nBootFrame;
	dprintf( "Main Image Frame : %lu\n", nMainFrame );

	portion = 0.1;
	show_progress(portion, durations);

	// flash modem boot image
	pImage = 0;

	durations = 3 * 60 / nTotalFrame;
	nextportion = 2.0;

	for (i = 0; i < nBootFrame; i++) {
		nWritenBytes =
		    write(oneway_fp, (void *)&radioImage[pImage], FRAME_SIZE);
		if (nWritenBytes != FRAME_SIZE) {
			dprintf("Boot Image Write Fail. Frame : %lu\n", i);

			exit(-1);
		}
		dprintf("Boot Image Write. Frame : %lu\n", i );

		pImage += FRAME_SIZE;

		// boot image send request
		if (ioctl(oneway_fp, BOOT_SEND_REQEUST) < 0) {
			dprintf("Boot Image Send Request errno: [0x%x,%s]\n",
				errno, strerror(errno));

			if (boot_send_retry_count > 3) {
				dprintf("Boot Image Send Request Fail : %d\n",
					boot_send_retry_count);

				exit(-1);
			}

			boot_send_retry_count++;
			dprintf("Retry : %d\n", boot_send_retry_count);

			goto Retry_Oneway_DL;
		}
		boot_send_retry_count = 0;


		portion = (float)i;
		portion /= (float)nTotalFrame;
		portion *= 0.9;
		portion += 0.1;
		if (portion > nextportion) {
			show_progress(portion, durations);
			nextportion += 1.0;
		}

		dprintf("Boot Image Write Done. Frame : %d\n", i );
	}

	dprintf("Boot Image Send Done.\n");

	portionTemp = portion;

	if (ioctl(oneway_fp, CHECK_READY_NOTI) < 0) {
		dprintf("Ready Noti errno: [0x%x,%s]\n", errno,
			strerror(errno));

		if (check_ready_retry_count > 3) {
			dprintf("Ready Noti Fail : %d\n",
				check_ready_retry_count);

			exit(-1);
		}

		check_ready_retry_count++;
		dprintf("Retry : %d\n", check_ready_retry_count);

		goto Retry_Oneway_DL;
	}
	check_ready_retry_count = 0;

	dprintf("Check Ready Noti Done.\n");

	// main image send start
	dprintf( "Main Image Send Start.\n" );

	if (ioctl(oneway_fp, DOWNLOAD_START_REQEUST) < 0) {
		dprintf("Download Start Request errno: [0x%x,%s]\n", errno,
			strerror(errno));

		if (down_start_req_retry_count > 3) {
			dprintf("Download Start Request Fail : %d\n",
				down_start_req_retry_count);

			exit(-1);
		}

		down_start_req_retry_count++;
		dprintf("Retry : %d\n", down_start_req_retry_count);

		goto Retry_Oneway_DL;
	}
	down_start_req_retry_count = 0;

	dprintf("Download Start Request Done.\n");

	for (i = 0; i < nMainFrame; i++) {
		nWritenBytes =
		    write(oneway_fp, (void *)&radioImage[pImage], FRAME_SIZE);
		if (nWritenBytes != FRAME_SIZE) {
			dprintf("Main Image Write Fail. Frame : %lu\n", i);

			exit(-1);
		}
		dprintf("Main Image Write. Frame : %lu\n", i );

		pImage += FRAME_SIZE;

		// boot image send request
		if (ioctl(oneway_fp, MAIN_SEND_REQEUST) < 0) {
			dprintf("Main Image Send Request errno: [0x%x,%s]\n",
				errno, strerror(errno));

			if (main_send_req_retry_count > 3) {
				dprintf("Main Image Send Request Fail : %d\n",
					main_send_req_retry_count);

				exit(-1);
			}

			main_send_req_retry_count++;
			dprintf("Retry : %d\n", main_send_req_retry_count);

			goto Retry_Oneway_DL;
		}
		main_send_req_retry_count = 0;

		portion = (float)(i + nBootFrame);
		portion /= (float)nTotalFrame;
		portion *= 0.9;
		portion += 0.1;
		if (portion > nextportion) {
			show_progress(portion, durations);
			nextportion += 1.0;
		}

		dprintf("%d\n", i );
	}

	if (ioctl(oneway_fp, DOWNLOAD_SEND_DONE_REQ) < 0) {
		dprintf("Download Send Done Request errno: [0x%x,%s]\n", errno,
			strerror(errno));

		if (down_send_done_retry_count > 3) {
			dprintf("Download Send Done Request Fail : %d\n",
				down_send_done_retry_count);

			exit(-1);
		}

		down_send_done_retry_count++;
		dprintf("Retry : %d\n", down_send_done_retry_count);

		goto Retry_Oneway_DL;
	}
	down_send_done_retry_count = 0;

	dprintf( "Download Send Done Request Done.\n" );

	portion = 1;
	show_progress(portion, durations);

	dprintf("Modem Image Download Done!\n");

	return 0;
}
