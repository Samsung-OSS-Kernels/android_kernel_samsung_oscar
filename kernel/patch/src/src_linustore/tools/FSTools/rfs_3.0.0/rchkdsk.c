#include "compiler.h"
#include "common.h"
#include "version.h"
#include <mntent.h>
#include <sys/ioctl.h>
#include <asm/ioctl.h>

#define FS_NAME "rfs"
#define FS_IOC_DO_CHKDSK      _IOW(0XFA, 3, int)
#define DEV_SEC_SIZE	512

static void print_usage(void)
{
	fprintf(stdout,
"Usage:\n"
"chkrfs RFS_FORMATTED_FILE\n"
"   version code %s\n",
        RFS_VERSION);
}

static void print_result(int result)
{
	if (result)
	{
		fprintf(stderr, "There are SOME PROBLEMS\n");
	}
	else
	{
		fprintf(stderr, "NO PROBLEM is found\n");
	}
}

int main(int argc, char** argv)
{
	struct format_input in;
	struct mntent *mnt;
	FILE *fp;
	int fd;
	int ret = 0;

	if (argc != 2)
	{
		print_usage();
		return -1;
	}

	memset(&in, 0, sizeof(struct format_input));

	/* rfs image */
	in.outfile = argv[1];

	/* chkdsk mounted RFS */
	if ((fp = setmntent(MOUNTED, "r")) != NULL)
	{
		while ((mnt = getmntent(fp)) != NULL)
		{
			DBG("fsname %s, dir %s, type %s, opts %s\n",
					mnt->mnt_fsname, mnt->mnt_dir, mnt->mnt_type, 
					mnt->mnt_opts);

			if (!strcmp(in.outfile, mnt->mnt_fsname))
			{
				if (!strcmp(FS_NAME, mnt->mnt_type))
				{
					char dummy[2048];

					sprintf(dummy, "%s", mnt->mnt_dir);
					fd = open(dummy, O_RDONLY);
					if (fd < 0)
					{
						fprintf(stderr, "can not open the root directory for chkdsk(%s)\n", dummy);
						return -1;
					}

					ret = ioctl(fd, FS_IOC_DO_CHKDSK, 0);
					if (ret)
					{
						DBG("ioctl returns %d", ret);
						fprintf(stderr, "can not ioctl root(%s)\n", dummy);
						ret = -1;
					}

					close(fd);
				}
                else
				{
					fprintf(stderr, "%s is mounted by %s, use the chkdsk for %s\n", mnt->mnt_fsname, mnt->mnt_type, mnt->mnt_type);
					ret = -1;
				}

				print_result(ret);
				return ret;
			}
		}
	}

	fd = open(argv[1], O_RDONLY);
	if (fd < 0)
	{
		fprintf(stderr, "can not open a image\n");
		return -1;
	}

	in.volume_size = lseek(fd, 0, SEEK_END);
	in.sector_size = DEV_SEC_SIZE;	// we don't know. set default value
	DBG("%s has size(%d), sector_size(%d)", in.outfile, in.volume_size, in.sector_size);
	close(fd);

	in.sectors_per_cluster = 1; // we don't know. set default value

	// set ENCODING
	if (fs_set_encoding(NULL) < 0)
	{
		fprintf(stderr, "set unicode encoding is failed \n");
		return -1;
	}

	/* open a volume with outfile */
	if (fs_open_volume(&in) < 0)
	{
		fprintf(stderr, "can not open rfs\n");
		ret = -1;
		goto out;
	}

	/* open a volume with outfile */
	if (fs_mount_volume(FS_CHKDSK) < 0)
	{
		fprintf(stderr, "can not mount rfs\n");
		ret = -1;
		goto close;
	}

	ret = fs_chkdsk();

	print_result(ret);

	fs_umount_volume();

close:
	fs_close_volume();

out:
    fs_release_encoding();
	return ret;
}
