#include "compiler.h"
#include "common.h"
#include "version.h"
#include <mntent.h>
#include <sys/ioctl.h>
#include <asm/ioctl.h>

int verbose = 0;

static void print_usage(void)
{
	fprintf(stdout,
"Usage:\n"
"fat.format [-s sectors-per-cluster] [-S logical-sector-size] [-F fat-size]\n OUT_FILE/FLASH_BLK_DEV\n"
"	-s sectors-per-cluster\n\
		Must be a power of 2, i.e. 1, 2, 4, ... 64.\n\
		If nothing is specified, optimal size is automatically selected\n"
"	-S logical-sector-size\n\
		Must be a power of 2, greater than or equal to 512\n\
		i.e. 512, 1024, 2048, 4096\n\
		The default is 512\n"
"	-F fat-size\n\
		The type of file allocation table used(16, 32 bit)\n\
		If nothing is specified, fat-size is automatically selected\n"
"	-v show volume status\n"
"	version code %s\n",
			RFS_VERSION);

	return;
}

static int valid_offset(int fd, loff_t offset)
{
	char ch;

	if (lseek(fd, offset, SEEK_SET) < 0)
	{
		fprintf(stderr, "Check here!\n");
		return FALSE;
	}
	if (read(fd, &ch, 1) < 1)
		return FALSE;
	return TRUE;
}

static unsigned long long count_blocks(int fd)
{
	off_t high, low;

	if ((low = lseek(fd, 0, SEEK_END)) <= 0) {
		low = 0;
		for (high = 1; valid_offset(fd, high); high *= 2)
			low = high;
		while (low < high - 1) {
			const loff_t mid = (low + high) / 2;
			if (valid_offset(fd, mid))
				low = mid;
			else
				high = mid;
		}
		++low;
	}

	return low;
}

static int parse_params(int argc, char **argv, struct format_input *in)
{
	int opt;
	char *tmp;
	FILE *fp;
	struct mntent *mnt;

	/*
	 * parse options
	 */
	while ((opt = getopt(argc, argv, "s:S:F:v")) > 0)
	{
		switch (opt)
		{
		/* sectors per cluster */
		case 's':
		{
			in->sectors_per_cluster =
				(unsigned int) strtol(optarg, &tmp, 10);

			switch (in->sectors_per_cluster)
			{
				case 1:
				case 2:
				case 4:
				case 8:
				case 16:
				case 32:
				case 64:
					if (!(*tmp))
						break;
				default:
					fprintf(stderr,
							"Invalid number of sectors per cluster:"
							" %s\n", optarg);
					print_usage();
					return -EINVAL;
			}
			break;
		}

		/* logical sector size */
		case 'S':
		{
			in->sector_size =
				(unsigned int) strtol(optarg, &tmp, 10);

			switch (in->sector_size)
			{
			case 512:       /* 0x200 */
			case 1024:
			case 2048:
			case 4096:
				if (!(*tmp))
					break;
			default:
				fprintf(stderr,
						"Invalid number of sector size: "
						"%s\n", optarg);
				print_usage();
				return -EINVAL;
			}
			break;
		}
		/* fat size */
		case 'F':
		{
			in->fat_size = (unsigned int) strtol(optarg, &tmp, 10);
			if (!(*tmp)
					&& ((in->fat_size == 16) || (in->fat_size == 32)))
				break;

			fprintf(stderr, "Invalid FAT type: %s\n", optarg);
			print_usage();
			return -EINVAL;
		}
		case 'v':
		{
			verbose = 1;
			break;
		}
		case '?':
		default:
			print_usage();
			return -EINVAL;
		}
	} /* End of while */

	if (optind + 1 != argc)
	{
		print_usage();
		return -EINVAL;
	}

	/*
	 * outfile
	 */
	in->outfile = argv[optind++];

	/*
	 * check if the device is mounted
	 */
	if ((fp = setmntent(MOUNTED, "r")) == NULL)
		return 0;

	while ((mnt = getmntent(fp)) != NULL)
	{
		if (!strcmp(in->outfile, mnt->mnt_fsname))
		{
			fprintf(stderr, "%s is already mounted\n", in->outfile);
			return -EINVAL;
		}
	}

	return 0;
}
	

/**
 * check the validation of parameters
 *
 * @param in    parameters from user
 * @return      0 on success
 */
int check_params(struct format_input *in)
{
	/*
	 * check user input
	 */

	/* cluster size should not be greater than 32K */
	if ((in->sectors_per_cluster * in->sector_size) > MAX_CLUSTER_SIZE)
    {
		fprintf(stderr, "Cluster size is over 32KBytes\n");
		return -EINVAL;
	}

	/* default sector size */
	if (in->sector_size == 0)
    {
		in->sector_size = DFT_SECTOR_SIZE;
    }
    
    if ((in->fat_size != 16) && (in->fat_size != 32))
    {
        in->fat_size = DFT_FAT_SIZE;
    }

	return 0;
}

int main(int argc, char** argv)
{
	struct stat statbuf;
	struct format_input in;
	int fd;
	int ret = 0;

	memset(&in, 0x00, sizeof(struct format_input));

	if (parse_params(argc, argv, &in) < 0) {
		fprintf(stderr, "can not parse arguments\n");
		return -1;
	}

	/* check the invalidation of parameters */
	if (check_params(&in) < 0) {
		fprintf(stderr, "invalid or insufficient arguments\n");
		return -1;
	}

	fd = open(in.outfile, O_RDONLY, 0777);
	if (fd < 0) {
		fprintf(stderr, "can not open a image\n");
		return -1;
	}

	if (fstat(fd, &statbuf) < 0)
	{
		fprintf(stderr, "can not stat a file\n");
		return -1;
	}

	if (S_ISREG(statbuf.st_mode))
	{
		in.volume_size = statbuf.st_size;
	}
	else if (S_ISBLK(statbuf.st_mode))
	{
		unsigned int nr_sectors = 0;
		if (ioctl(fd, BLKGETSIZE, &nr_sectors) < 0) {
			fprintf(stderr, "cannot get the volume size: ioctl(BLKGETSIZE)\n");
			return -EACCES;
		}
		in.volume_size = count_blocks(fd);

		DBG("ioctl(BLKGETSIZE): %u sectors, %u bytes",
				nr_sectors, (nr_sectors << 9));
		DBG("seek volume: %Lu bytes", in.volume_size);

		if ((in.volume_size >> 9) != nr_sectors) {
			printf("Warning: mismatch the volume size "
					"from ioctl(%u B) and lseek(%Lu B)\n",
					(nr_sectors << 9), in.volume_size);

			if ((in.volume_size >> 9) > nr_sectors)   /* minimum */
				in.volume_size = nr_sectors << 9;
		}
	}
	else
	{
		fprintf(stderr, "Not supported volume type\n");
		return -EINVAL;
	}

	DBG("%s has size(%llu), sector_size(%d)", in.outfile, in.volume_size, in.sector_size);

	close(fd);

	// set ENCODING
	if (fs_set_encoding(NULL) < 0)
	{
		fprintf(stderr, "set unicode encoding is failed \n");
		return -1;
	}

	/* open a volume with outfile */
	if (fs_open_volume(&in) < 0) {
		fprintf(stderr, "can not open rfs\n");
		ret = -1;
		goto message;
	}

	if (fs_format_volume(&in) < 0) {
		fprintf(stderr, "can not format rfs\n");
		ret = -1;
		goto close;
	}

	/* open a volume with outfile */
	if (fs_mount_volume(NOOP) < 0) {
		fprintf(stderr, "can not mount rfs\n");
		ret = -1;
		goto close;
	}

	if (verbose)
	{
		int f_type;
		int f_bsize;
		int f_blocks;

		if (fs_statfs(&f_type, &f_bsize, &f_blocks) < 0)
		{
			fprintf(stderr, "can stat fs\n");
			ret = -1;
			goto unmount;
		}

		printf("========== volume informations ================\n");
		printf("	FAT type     : %s\n", (f_type == FS_FAT32) ? "FAT32" : "FAT16");
		printf("	volume size  : %Lu\n", in.volume_size);
		printf("	sector size  : %d\n", in.sector_size);
		printf("	cluster size : %d\n", f_bsize);
		printf("	cluster count: %d\n", f_blocks);
	}

unmount:
	if (fs_umount_volume() < 0)
		ret = -1;

close:
	if (fs_close_volume() < 0)
		ret = -1;

message:
    fs_release_encoding();
    
	printf("%s to format\n", (ret == 0? "Success" : "Fail"));

	return ret;
}
