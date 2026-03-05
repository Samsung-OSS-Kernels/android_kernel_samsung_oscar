
#ifndef _TOOL_COMMON_H_
#define _TOOL_COMMON_H_

#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/fs.h>

#include <linux/version.h>
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2, 6, 0)
# define __KERNEL__
# include <asm/types.h>
# include <asm/byteorder.h>
# undef __KERNEL__
#endif

#include <linux/msdos_fs.h>

#ifndef TRUE
#define TRUE		1
#define FALSE		0
#endif

#ifdef _UNICODE
#define TEXT(str)		L##str
#else
#define TEXT(str)		str
#endif

#if __BYTE_ORDER == __BIG_ENDIAN
#define GET16(x)		bswap_16(x)
#define GET32(x)		bswap_32(x)
#else
#define GET16(x)		x
#define GET32(x)		x
#endif

#if defined __alpha || defined __ia64__ || defined __s390x__ || defined __x86_64__ || defined __ppc64__
/* Unaligned fields must first be copied byte-wise */
#define GET_UNALIGNED_WORD(f)                      \
    ({                                          \
         unsigned short __v;                     \
         memcpy( &__v, &f, sizeof(__v) );        \
         GET16( *(unsigned short *)&f );       \
     })
#else
#define GET_UNALIGNED_WORD(f) GET16( *(unsigned short *)&f )
#endif

#define MAX_CLUSTER_SIZE        (1 << 15)
#define DFT_SEC_PER_CLU         2
#define DFT_FAT_SIZE            16
#define DFT_SECTOR_SIZE         512

//#define _DEBUG

#ifdef _DEBUG
#define DBG(format, args...)                                            \
	do {                                                                \
        printf("[%s]" format "\n", __func__, ##args);               \
	} while (0)
#else
#define DBG(...)
#endif

/* NOTE. Don't change following values */
#define NOOP			0
#define FS_ANDROID		0x20000
#define FS_EX_NAME		0x10000
#define FS_GUID32 		0x8000
#define FS_XATTR		0x4000
#define FS_CHKDSK		(0x0020 | 0x4000 | 0x8000)

#define FS_FAT16		0x0016
#define FS_FAT32		0x0032

/**
 * parameters for format
 */
struct format_input {
	/* from user */
	unsigned int fat_size;          /**< FAT size */
	unsigned int sectors_per_cluster;       /**< power of 2 */
	unsigned int sector_size;       /**< sector size in bytes. power of 2 */
	unsigned long long volume_size;      /**< volume size in bytes */
	unsigned char volume_label[11]; /**< volume name(label). upto 11 char
									 * default is no label */
	char *outfile;
	char *infile;
};

int fs_open_volume(struct format_input *);
int fs_format_volume(struct format_input *);
int fs_mount_volume(int);
int fs_umount_volume(void);
int fs_close_volume(void);
int fs_read_sector_size(int);
int fs_statfs(int *f_type, int *f_bsize, int *f_blocks);
int fs_release_encoding(void);
int fs_set_encoding(char *charset);
int fs_chkdsk(void);
int fs_copy_dir(DIR *src_dir, char *root_name, char *full_path, int flag);
int fs_compaction_volume(int fd);
#endif // _TOOL_COMMON_H_
