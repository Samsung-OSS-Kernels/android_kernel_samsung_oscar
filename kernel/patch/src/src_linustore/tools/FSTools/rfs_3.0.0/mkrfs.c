#include "common.h"
#include "version.h"

#ifdef SUPPORT_ANDROID
#include "android_filesystem_config.h"
#endif

int verbose = 0;
int no_ea = FALSE;
int xsr_mode = FALSE;
int mount_option = NOOP;
int FS_compaction = FALSE;

static void print_usage(void)
{
	fprintf(stdout,
"Usage:\n"
"mkrfs [-s sectors-per-cluster] [-S logical-sector-size] [-F fat-size]\n"
#ifdef TODO_FEATURE
"      [-x [-n part-id] [-b nr-block] ]\n"
#endif
#ifdef SUPPORT_ANDROID
"      [-c] [-P] [-X] [-R] [-A]\n"
#else
"      [-c] [-P] [-X] [-R]\n"
#endif
"      [-v] -d dirname -o size(k,K,m,M) OUT_FILE/FLASH_BLK_DEV\n\n"
"       -s sectors-per-cluster\n\
                Must be a power of 2, i.e. 1, 2, 4, ... 64.\n\
                The default is %d\n"
"       -S logical-sector-size\n\
                Must be a power of 2, greater than or equal to 512,\n\
                i.e. 512, 1024, 2048, 4096\n\
                The default is %d\n"
"       -F fat-size\n\
                The type of file allocation table used(16, 32 bit)\n\
                If nothing is specified, fat-size is automatically selected.\n\
                The default is %d(FAT %d)\n"
"       -d dirname\n\
                <dirname> is the root of the filesystem to be created\n"
"       -o size\n\
                volume size in bytes\n\
                ###         : byte size\n\
                ###k (or K) : kilobyte size\n\
                ###m (or M) : megabyte size\n"		
#ifdef TODO_FEATURE
"       -l long-file-name\n\
                Select whether support the long file name or not.\n"
#endif
"       -e encoding-name\n\
                convert characters from encoding to unicode\n\
		(It must be match with your locale) \n\
                The default is %s\n"
"       -v verbose option\n"
"       -c make a compaction image\n"
"       -P\n\
                 Activate 32 bits GUID, 12 bits Permission (only for internal volume) \n"
"       -X\n\
                 Activate eXtended attribute (only for internal volume) \n"
"       -R\n\
                 Activate breaking FAT naming rule (only for internal volume) \n"
#ifdef SUPPORT_ANDROID
"       -A\n\
                 Activate Supporting Android (must be enabled P and R option) \n\n"
#endif
#ifdef TODO_FEATURE
"       -x xsr adaptation\n\
                Select how to format the XSR partition\n\n"
"               -n part-id\n\
                        The id of RFS partition\n"
"               -b nr-block\n\
                        The number of block in partition\n"
"               -c make a compacted image\n"
"               -f fill-factor\n"
"                       The percentage fo user region in partition\n"
"                       The default(maximum) is 100\n"
"               -r rsvd-unit\n"
"                       The number of reserved unit in STL partition\n"
"                       The default(minimum) is 2. The maximum is 10\n"
#endif
"       version %s\n",
        DFT_SEC_PER_CLU,
        DFT_SECTOR_SIZE,
        DFT_FAT_SIZE, DFT_FAT_SIZE,
        "CP437",
        RFS_VERSION
        );

        return;
}

static int parse_params(int argc, char **argv, struct format_input *in)
{
	int opt;
	char *tmp;

	/* parse options */
	while ((opt = getopt(argc, argv, "s:S:F:d:lve:o:XPRAc")) > 0) {
		switch (opt) {
		/* sectors per cluster */
		case 's':
		{
			in->sectors_per_cluster =
				(unsigned int) strtol(optarg, &tmp, 10);

			switch (in->sectors_per_cluster) {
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
						"Bad number of sectors per cluster: "
						"%s\n", optarg);
				return -EINVAL;
			}
			break;
		}

		/* logical sector size */
		case 'S':
		{
			in->sector_size =
				(unsigned int) strtol(optarg, &tmp, 10);

			switch (in->sector_size) {
				case 512:       /* 0x200 */
				case 1024:
				case 2048:
				case 4096:
					if (!(*tmp))
						break;
				default:
					fprintf(stderr,
							"Bad number of sector size: "
							"%s\n", optarg);
					return -EINVAL;
			}
			break;
		}

		/* fat size */
		case 'F':
		{
			in->fat_size = (unsigned int) strtol(optarg, &tmp, 10);

			if (!(*tmp) &&
					((in->fat_size == 16) || (in->fat_size == 32)))
				break;

			fprintf(stderr, "Bad FAT type: %s\n", optarg);
			return -EINVAL;
		}

		/* root directory of image to make */
		case 'd':
		{
			DIR *dir;
			tmp = optarg;
			int tmp_size;

			tmp_size = strlen(tmp);
			
			if (tmp[tmp_size-1] == '/')
				tmp[tmp_size-1] = '\0';

			if ((dir = opendir(tmp)) < 0) {
				fprintf(stderr, "%s Unable to open %s\n", strerror(errno), optarg);
				return -EINVAL;
			}

			closedir(dir);
			in->infile = tmp;
			break;
		}

		case 'o':
		{
			int last;

			in->volume_size = strtoll(optarg, &tmp, 10);
			last = optarg[strlen(optarg)-1];

			switch (last) {
			case 'k':
			case 'K':
				in->volume_size *= 1024;
				break;
			case 'm':
			case 'M':
				in->volume_size *= 1024*1024;
				break;
			default:
				printf("invalid number '%s'\n", optarg);
				return -EINVAL;
			}
			break;
		}

        /* Encoding name */
        case 'e':
        {
            // release default ENCODING
            if (fs_release_encoding() < 0)
            {
                fprintf(stderr, "release default encoding is failed \n");
                return -EINVAL;
            }

            // set ENCODING
            if (fs_set_encoding(optarg) < 0)
            {
                fprintf(stderr, "set unicode encoding is failed \n");
                return -EINVAL;
            }
			break;
        }

		/* verbose */
		case 'v':
		{
			++verbose;
			break;
		}

        /* volume mount flag */
        case 'P':
        {
            mount_option |= FS_GUID32;
            break;
        }

        case 'X':
        {
            mount_option |= FS_XATTR;
			break;
        }

		case 'R':
		{
			mount_option |= FS_EX_NAME;
			break;
		}

#ifdef SUPPORT_ANDROID
		case 'A':
		{
			mount_option |= FS_ANDROID;
			break;
		}
#endif

		case 'c':
		{
			FS_compaction = TRUE;
			break;
		}

		case '?':
		{
			print_usage();
			return -EINVAL;
			break;
		}
		/* xsr format */
		case 'x':
		case 'n':
		case 'b':
		case 'f':
		case 'r':
		default:
			printf("Invalid options\n");
			print_usage();
			return -EINVAL;
		}       /* End of switch(opt) */
	} /* End of while */

	if (optind + 1 != argc) {
		printf("argc error\n");
		print_usage();
		return -EINVAL;
	}

	/* outfile */
	in->outfile = argv[optind++];

	/* infile */
	if ((in->infile == NULL) || (in->volume_size <= 0)) {
		print_usage();
		return -EINVAL;
	}

	/* check android option */
	if ((mount_option & FS_ANDROID) &&
			((mount_option & (FS_GUID32 + FS_EX_NAME)) != (FS_GUID32 + FS_EX_NAME)))
	{
		fprintf(stderr, "Enabled Android supporting mode\n");
		fprintf(stderr, "Must be enabled -P option to use 32bit GUID and -R option to use breaking FAT naming rule\n");
		return -EINVAL;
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
	struct stat stbuf;
	int err = 0;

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

	/* check infile is directory */
	if ((err = lstat(in->infile, &stbuf)) < 0)
    {
		return err;
    }
	if (S_ISDIR(stbuf.st_mode) == 0)
    {
		fprintf(stderr, "%s is not directory\n", in->infile);
		return -EINVAL;
	}

	return 0;
}

void fs_set_config(const char *path, int dir, 
		unsigned *uid, unsigned *gid, unsigned *mode)
{
#ifdef SUPPORT_ANDROID
	fs_config(path, dir, uid, gid, mode);
#endif
}

int main(int argc, char** argv)
{
	struct format_input in;
	DIR *src_root;
	int fd;
	int ret = 0;

	memset(&in, 0x00, sizeof(struct format_input));
    
	ret = fs_set_encoding(NULL);
    	if (ret < 0)
    	{
       		fprintf(stderr, "can not set the default encoding \n");
      		return -1;
    	}
	
	if (parse_params(argc, argv, &in) < 0) {
		fprintf(stderr, "can not parse arguments\n");
		ret = -EINVAL;
		goto out;
	}

	/* check the invalidation of parameters */
	if (check_params(&in) < 0) {
		fprintf(stderr, "invalid or insufficient arguments\n");
		ret = -EINVAL;
		goto out;
	}

	// make output file
	if ((fd = creat(in.outfile, 0777)) < 0) {
		ret = -errno;
		fprintf(stderr, "can not create output file\n");
		goto out;
	}

	if (ftruncate(fd, in.volume_size) < 0) {
		ret = -errno;
		fprintf(stderr, "can not expand output file\n");
		goto message;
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
	if (fs_mount_volume(mount_option) < 0) {
		fprintf(stderr, "can not mount rfs\n");
		ret = -1;
		goto close;
	}

	if ((src_root = opendir(in.infile)) < 0) {
		ret = -errno;
		fprintf(stderr, "can not change the current directory\n");
		goto unmount;
	}

	// for recursive call
	if (chdir(in.infile) < 0) {
		ret = -errno;
		fprintf(stderr, "can not change the current directory\n");
		closedir(src_root);
		goto unmount;
	}

	if (verbose)
		printf("root path : %s\n\n", in.infile);

	ret = fs_copy_dir(src_root, in.infile, "", mount_option);
	if (ret < 0)
	{
		fprintf(stderr, "can not create RFS image\n");
		closedir(src_root);
		goto unmount;
	}

	if (FS_compaction == TRUE)
	{
		ret = fs_compaction_volume(fd);
		if (ret < 0)
			fprintf(stderr, "can not create compation image\n");
	}
	
	closedir(src_root);

unmount:
	if (fs_umount_volume() < 0)
		ret = -1;

close:
	if (fs_close_volume() < 0)
		ret = -1;

message:
	if (ret < 0)
		ftruncate(fd, 0);

	close(fd);

out:
	fs_release_encoding();

	if (no_ea == TRUE)
	{
		printf("\n[WARNING] There is no extended attribute in some files or directories.\n");
		printf("          However, RFS image is created.\n");
		printf("          So, check files or dirctories, if extended attribute is necessary or not.\n");
		printf("          If it is necessary, set extended attribute in the files or dirctories.\n");
	}

	printf("\n\t%s to create RFS image\n", (ret == 0? "Success" : "Fail"));

	return ret;
}
