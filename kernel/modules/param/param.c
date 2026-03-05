/*
 * param.c
 *
 * Parameter read & save driver on param partition.
 *
 * COPYRIGHT(C) Samsung Electronics Co.Ltd. 2006-2010 All Right Reserved.  
 *
 * Author: Jeonghwan Min <jeonghwan.min@samsung.com>
 *
 * 20080226. Supprot on BML layer.
 *
 */

#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/init.h>
#include <linux/errno.h>
#include <linux/blkpg.h>
#include <linux/hdreg.h>
#include <linux/genhd.h>
#include <linux/sched.h>
#include <linux/ctype.h>
#include <linux/vmalloc.h>
#include <linux/kdev_t.h>
#include <linux/platform_device.h>

#include <mach/hardware.h>

#include "./fsr/FSR.h"
#include "./fsr/FSR_BML.h"

#define USB_SEL_MASK    (1 << 0)
#define UART_SEL_MASK   (1 << 1)

#define SPP(volume)		(vs[volume].nSctsPerPg)
#define PARAM_LEN		(128 * 1024) 

#define PARAM_MAGIC			0x72726624
#define PARAM_VERSION			0x13	/* Rev 1.3 */

#define COMMAND_LINE_SIZE		1024
#define PARAM_STRING_SIZE		1024	/* 1024 Characters */
#define PARAM_VERSION_LENGTH		16	/* 1024 Characters */

typedef struct _param_int_t {
	param_idx ident;
	s32  value;
} param_int_t;


typedef struct _param_str_t {
	param_idx ident;
	s8 value[PARAM_STRING_SIZE];
} param_str_t;

typedef struct _param_union_t {
	param_int_t param_int_file1[COUNT_PARAM_FILE1];
	param_int_t param_int_file2[COUNT_PARAM_FILE2 - MAX_STRING_PARAM]; 
}param_union_t;


typedef struct {
	int param_magic;
	int param_version;
	union _param_int_list{	   
		param_int_t param_list[MAX_PARAM - MAX_STRING_PARAM];
		param_union_t param_union;
	} param_int_list;
	param_str_t param_str_list[MAX_STRING_PARAM];
} status_t;

typedef struct {
	int param_magic;
	int param_version; 
	param_int_t param_int_file1[COUNT_PARAM_FILE1]; 
}param_file1_t;  


typedef struct {
	param_int_t param_int_file2[COUNT_PARAM_FILE2 - MAX_STRING_PARAM]; 
	param_str_t param_str_list[MAX_STRING_PARAM];
}param_file2_t;

#define param_size(type)	((sizeof(u32) * 2 + type) >> 2)
#define START_MAGIC		0x54410001
#define CMDLINE_MAGIC		0x54410009
#define END_MAGIC		0x00000000

/* make easy to register param to sysfs */
#define REGISTER_PARAM(idx,name)     \
static ssize_t name##_show(struct device *dev, struct device_attribute *attr, char *buf)\
{\
	return get_integer_param(idx, buf);\
}\
static ssize_t name##_store(struct device *dev, struct device_attribute *attr, const char *buf, size_t size)\
{\
	return set_integer_param(idx, buf, size);\
}\
static DEVICE_ATTR(name, S_IRUGO | S_IWUSR, name##_show, name##_store)

//minwoo7945-lfs 
#define BOOT_PARAM_FILE_NAME1 "param1.boot"
#define BOOT_PARAM_FILE_NAME2 "param2.boot"

#define DEFAULT_DELTA_LOCATION	"/mnt/rsv"
#define TEMP_DELTA_LOCATION	"/usr/data2"

extern struct class *sec_class;
extern void (*sec_set_param_value)(int idx, void *value);
extern void (*sec_get_param_value)(int idx, void *value);
static struct device *param_dev;

extern FSRVolSpec		*fsr_get_vol_spec(UINT32 volume);
                                  
static int _write_param_block_core(int block, unsigned char *addr)
{
	INT32		nRet;
	UINT32		nVol;
	UINT32		nID;
	UINT32		n1stVpn;
	UINT32		nNumOfPgs;
	UINT32		nPgsPerUnit;
	FSRPartEntry	stPartEntry;
	FSRVolSpec	*vs;

	UINT32		nPage;
	UINT32		nUnit;

	int err;
	FSRChangePA	stChangePA;
	unsigned char	*buf;

	printk(KERN_ERR "%s(%d, 0x%08x)\n", __FUNCTION__, block, (unsigned int)addr);

	if (addr == NULL) {
		printk(KERN_ERR "%s: wrong address\n", __FUNCTION__);
		return -EINVAL;
	}	

	printk(KERN_ERR "%s: malloc\n",__FUNCTION__);
	buf = vmalloc(PARAM_LEN);
	if (!buf)
	{
		printk(KERN_ERR "%s: memory allocation failed!\n",__FUNCTION__);
		return -ENOMEM;
	}

	printk(KERN_ERR "%s: fsr_get_vol_spec()\n",__FUNCTION__);
	/* get vol info */
	vs = fsr_get_vol_spec(0);

	nVol = 0;
	nID = PARAM_PART_BML_ID;    

	/* make partition writable */
	stChangePA.nPartID = nID;
	stChangePA.nNewAttr = FSR_BML_PI_ATTR_RW;

	printk(KERN_ERR "%s: FSR_BML_IOCtl()\n",__FUNCTION__);	  
	nRet = FSR_BML_IOCtl(nVol, FSR_BML_IOCTL_CHANGE_PART_ATTR,
		(UINT8 *)&stChangePA, sizeof(stChangePA), NULL, 0, NULL);
	if (nRet!= FSR_BML_SUCCESS) {
		/* ERROR */
		printk(KERN_ERR "%s: change attribute error! ERR=0x%08x\n", __FUNCTION__, nRet);
		return -EIO;
	}

	printk(KERN_ERR "%s: FSR_BML_LoadPIEntry()\n",__FUNCTION__);	
	/* Load partition information of nID */
	nRet = FSR_BML_LoadPIEntry(nVol,
				   nID,
				   &n1stVpn,
				   &nPgsPerUnit,
				   &stPartEntry);
				   
	/* start page */
	nPage = n1stVpn + (block * nPgsPerUnit);
	nUnit = stPartEntry.n1stVun + block;
	nNumOfPgs = PARAM_LEN / (SPP(0) * 512);

	printk(KERN_ERR "%s: FSR_BML_Erase() - nUnit=%d\n", __FUNCTION__,nUnit);
	/* erase block before write */
	nRet = FSR_BML_Erase(nVol, &nUnit, 1, FSR_BML_FLAG_NONE);
	if(nRet != FSR_BML_SUCCESS){
		printk(KERN_ERR "%s: erase block error\n", __FUNCTION__);
		err = -EIO;
		goto fail2;
	}

	printk(KERN_ERR "%s: FSR_BML_Write() - nPage=%d, nNumOfPgs=%d\n", __FUNCTION__,nPage, nNumOfPgs);
	/* write front */
	nRet = FSR_BML_Write(0, nPage, nNumOfPgs, addr, NULL, FSR_BML_FLAG_ECC_ON);
	if (nRet != FSR_BML_SUCCESS)	{
		printk(KERN_ERR "%s: write page error\n", __FUNCTION__);
		err = -EIO;
		goto fail2;
	}

	fail2:
	/* make partition read-only */
	stChangePA.nNewAttr = FSR_BML_PI_ATTR_RO;
	nRet = FSR_BML_IOCtl(nVol, FSR_BML_IOCTL_CHANGE_PART_ATTR,
		(UINT8 *)&stChangePA, sizeof(stChangePA), NULL, 0, NULL);
	if (nRet!= FSR_BML_SUCCESS) {
		printk(KERN_ERR "%s: ioctl error\n", __FUNCTION__);
		err = -EIO;
		goto fail1;	
	}

	vfree(buf);
	printk(KERN_ERR "%s() ended - no error\n", __FUNCTION__);    
	return 0;

	fail1:
	vfree(buf);
	return err;
}

static int _read_param_block_core(int block, unsigned char *addr)
{
	INT32		nRet = 0;
	UINT32		nVol;
	UINT32		nID;
	UINT32		n1stVpn = 0;
	UINT32		nNumOfPgs = 0;
	UINT32		nPgsPerUnit = 0;
	FSRPartEntry	stPartEntry;

	UINT32		nPage;
	FSRVolSpec	*vs;

	if (addr == NULL){
		printk(KERN_ERR "%s: wrong address\n", __FUNCTION__);
		return -EINVAL;
	}	
		
	/* Get vol info */
	vs = fsr_get_vol_spec(0);

	nVol = 0;
	nID = PARAM_PART_BML_ID;	

	/* Load partition information of nID */
	nRet = FSR_BML_LoadPIEntry(nVol,
				   nID,
				   &n1stVpn,
				   &nPgsPerUnit,
				   &stPartEntry);

	/* start page */
	nPage = n1stVpn + (block * nPgsPerUnit);
	nNumOfPgs = PARAM_LEN / (SPP(0) * 512);

	printk(KERN_ERR "%s: nPage = %d, read length = %d\n", __FUNCTION__, nPage, nNumOfPgs);

	/* read page */
	nRet = FSR_BML_Read(nVol, nPage, nNumOfPgs, addr, NULL, FSR_BML_FLAG_ECC_ON);
	if (nRet != FSR_BML_SUCCESS) {
		printk(KERN_ERR "%s: read page error\n", __FUNCTION__);
		return -EIO;
	}

	return 0;
}


int write_param_block(unsigned int dev_id, unsigned char *addr)
{
	return _write_param_block_core(0, addr);
}

int write_param_backup_block(unsigned int dev_id, unsigned char *addr)
{
	return _write_param_block_core(1, addr);
}

int read_param_block(unsigned int dev_id, unsigned char *addr)
{
	return _read_param_block_core(0, addr);
}

int read_param_backup_block(unsigned int dev_id, unsigned char *addr)
{
	return _read_param_block_core(1, addr);
}

static status_t status;

static int load_param_value(void)
{
	unsigned char *addr = NULL;
	unsigned int err = 0, dev_id = 0;

	status_t *pStatus;

	addr = vmalloc(PARAM_LEN);
	if (!addr)
		return -ENOMEM;

#if 0
	err = FSR_BML_Open(dev_id, FSR_BML_FLAG_NONE);
	if (err) {
		printk(KERN_ERR "%s: open error\n", __FUNCTION__);
		goto fail;
	}
#endif	  

	err = read_param_block(dev_id, addr);
	if (err) {
		printk(KERN_ERR "%s: read param error\n", __FUNCTION__);
		goto fail;
	}

	pStatus = (status_t *)addr;
        printk(KERN_ERR "%s: magic=0x%08x, version=%d\n", __FUNCTION__, pStatus->param_magic, pStatus->param_version);
	if ((pStatus->param_magic == PARAM_MAGIC) &&
			(pStatus->param_version == PARAM_VERSION)) {
		memcpy(&status, (char *)pStatus, sizeof(status_t));			
	}
	else {
		
		printk(KERN_ERR "%s: no param info in first param block\n", __FUNCTION__);

		err = read_param_backup_block(dev_id, addr);
		if (err) {
			printk(KERN_ERR "%s: read backup param error\n", __FUNCTION__);
			goto fail;
		}

		pStatus = (status_t *)addr;
                printk(KERN_ERR "%s: magic=0x%08x, version=%d\n", __FUNCTION__, pStatus->param_magic, pStatus->param_version);
		if ((pStatus->param_magic == PARAM_MAGIC) &&
			(pStatus->param_version == PARAM_VERSION)) {
			memcpy(&status, (char *)pStatus, sizeof(status_t));			
		}
		else {
			printk(KERN_ERR "%s: no param info in backup param block\n", __FUNCTION__);
			err = -1;
		}
	}	

	fail:
	vfree(addr);
#if 0	 
	FSR_BML_Close(dev_id, FSR_BML_FLAG_NONE);
#endif

	return err;
}

int save_param_value(void)
{
	unsigned int err = 0, dev_id = 0;
	unsigned char *addr = NULL;

	addr = vmalloc(PARAM_LEN);
	if (!addr)
		return -ENOMEM;

#if 0
	err = FSR_BML_Open(dev_id, FSR_BML_FLAG_NONE);
	if (err) {
		printk(KERN_ERR "%s: open error\n", __FUNCTION__);
		goto fail;
	}
#endif    

	memset(addr, 0, PARAM_LEN);
	memcpy(addr, &status, sizeof(status_t));
	
	err = write_param_block(dev_id, addr);
	if (err) {
		printk(KERN_ERR "%s: read param error\n", __FUNCTION__);
		goto fail;
	}

	err = write_param_backup_block(dev_id, addr);
	if (err) {
		printk(KERN_ERR "%s: read backup param error\n", __FUNCTION__);
		goto fail;
	}

fail:
	vfree(addr);
#if 0    
	FSR_BML_Close(dev_id, FSR_BML_FLAG_NONE);
#endif
	
	return err;
}
EXPORT_SYMBOL(save_param_value);

s32 find_param_idx(s32 idx)
{
	s32 i, str_i;

	for(i = 0; i < MAX_PARAM; i++) {
		if(i < MAX_INTEGER_PARAM) {
			if(status.param_int_list.param_list[i].ident == idx)
				return i;
		}		
		else {
			str_i = i - MAX_INTEGER_PARAM;
			if(status.param_str_list[str_i].ident == idx) {
				i = str_i;
				return i;
			}
		}
	}

	return -1;
}

void set_param_value(int idx, void *value)
{
	int i;

	i = find_param_idx(idx);

	if (i < 0)
	{
	    /* cannot find param value */
	    printk(KERN_ERR "%s: cannot find item idx = %d\n", __func__, idx);
	    return;
	}

	/* set value to ram */
	if (i < MAX_INTEGER_PARAM)
	{
	    status.param_int_list.param_list[i].value = *(s32 *)value;
	}
	else
	{
	    strlcpy(status.param_str_list[i].value, (char *)value, PARAM_STRING_SIZE);
	}

	/* write to nand */
	save_param_value();
	
}
EXPORT_SYMBOL(set_param_value);

void get_param_value(int idx, void *value)
{
	int i;

	i = find_param_idx(idx);

	if (i < 0)
	{
	    /* cannot find param value */
	    printk(KERN_ERR "%s: cannot find item idx = %d\n", __func__, idx);
	    return;
	}	

	/* give the param value to caller */
	if (i < MAX_INTEGER_PARAM)
	{
	    *(s32 *)value = status.param_int_list.param_list[i].value;
	}
	else
	{
	    strlcpy((char *)value, status.param_str_list[i].value, PARAM_STRING_SIZE);
	}
	
}
EXPORT_SYMBOL(get_param_value);


/* integer parameter get/set functions */
static ssize_t set_integer_param(param_idx idx, const char *buf, size_t size)
{
	int ret = 0;
	char *after;
	unsigned long value = simple_strtoul(buf, &after, 10);	
	unsigned int count = (after - buf);

	if (*after && isspace(*after))
		count++;

	if (count == size) {
		ret = count;

		set_param_value(idx, &value);
	}

	return ret;
}

static ssize_t get_integer_param(param_idx idx, char *buf)
{
	int ret = 0;
	int value = 0;

	get_param_value(idx, &value);
	
	ret = sprintf(buf, "%d\n", value);

	return ret;        
}


/* register integer parameters to sysfs */
REGISTER_PARAM(__LCD_LEVEL, lcd_level);
REGISTER_PARAM(__SWITCH_SEL, switch_sel);
REGISTER_PARAM(__MELODY_MODE, melody_mode);
REGISTER_PARAM(__DOWNLOAD_MODE, download_mode);
REGISTER_PARAM(__NATION_SEL, nation_sel);
REGISTER_PARAM(__SET_DEFAULT_PARAM, set_default_param);
REGISTER_PARAM(__CONSOLE_MODE, console_mode);
REGISTER_PARAM(__RECOVERY_STATE, recovery_state);

static void *dev_attr[] = {
	&dev_attr_lcd_level,
	&dev_attr_switch_sel,
	&dev_attr_melody_mode,
	&dev_attr_download_mode,
	&dev_attr_nation_sel,
	&dev_attr_set_default_param,
	&dev_attr_console_mode,
	&dev_attr_recovery_state,
};

static int param_init(void)
{
	int ret, i = 0;

	param_dev = device_create(sec_class, NULL, MKDEV(0,0), NULL, "param");

	if (IS_ERR(param_dev)) {
		pr_err("Failed to create device(param)!\n");
		return PTR_ERR(param_dev);	
	}

	for (; i < ARRAY_SIZE(dev_attr); i++) {
		ret = device_create_file(param_dev, dev_attr[i]);
		if (ret < 0) {
			pr_err("Failed to create device file(%s)!\n",
				((struct device_attribute *)dev_attr[i])->attr.name);
			goto fail;
		}
	}

	ret = load_param_value();
	if (ret >= 0) {
		sec_set_param_value = set_param_value;
		sec_get_param_value = get_param_value;
	}

	if (ret < 0) {
		printk(KERN_ERR "%s -> relocated to default value!\n", __FUNCTION__);

		memset(&status, 0, sizeof(status_t));

		status.param_magic = PARAM_MAGIC;
		status.param_version = PARAM_VERSION;
		status.param_int_list.param_list[__LCD_LEVEL].ident = __LCD_LEVEL;
		status.param_int_list.param_list[__LCD_LEVEL].value = LCD_LEVEL;
		status.param_int_list.param_list[__SWITCH_SEL].ident = __SWITCH_SEL;
		status.param_int_list.param_list[__SWITCH_SEL].value = SWITCH_SEL;
		status.param_int_list.param_list[__SET_DEFAULT_PARAM].ident = __SET_DEFAULT_PARAM;
		status.param_int_list.param_list[__SET_DEFAULT_PARAM].value = SET_DEFAULT_PARAM;
		status.param_int_list.param_list[__NATION_SEL].ident = __NATION_SEL;
		status.param_int_list.param_list[__NATION_SEL].value = NATION_SEL;
		status.param_int_list.param_list[__DOWNLOAD_MODE].ident = __DOWNLOAD_MODE;
		status.param_int_list.param_list[__DOWNLOAD_MODE].value = DOWNLOAD_MODE;
		status.param_int_list.param_list[__FLAG_EFS_CLEAR].ident = __FLAG_EFS_CLEAR; 
		status.param_int_list.param_list[__FLAG_EFS_CLEAR].value = FLAG_EFS_CLEAR;
		status.param_int_list.param_list[__LANG_SEL].ident = __LANG_SEL; 
		status.param_int_list.param_list[__LANG_SEL].value = LANG_SEL;
		status.param_int_list.param_list[__SERIAL_SPEED].ident = __SERIAL_SPEED;
		status.param_int_list.param_list[__SERIAL_SPEED].value = TERMINAL_SPEED;
		status.param_int_list.param_list[__LOAD_RAMDISK].ident = __LOAD_RAMDISK;
		status.param_int_list.param_list[__LOAD_RAMDISK].value = LOAD_RAMDISK;
		status.param_int_list.param_list[__BOOT_DELAY].ident = __BOOT_DELAY;
		status.param_int_list.param_list[__BOOT_DELAY].value = BOOT_DELAY;
		status.param_int_list.param_list[__PHONE_DEBUG_ON].ident = __PHONE_DEBUG_ON;
		status.param_int_list.param_list[__PHONE_DEBUG_ON].value = PHONE_DEBUG_ON;
		status.param_int_list.param_list[__BL_DIM_TIME].ident = __BL_DIM_TIME;
		status.param_int_list.param_list[__BL_DIM_TIME].value = BL_DIM_TIME;
		status.param_int_list.param_list[__MELODY_MODE].ident = __MELODY_MODE;
		status.param_int_list.param_list[__MELODY_MODE].value = MELODY_MODE;
		status.param_int_list.param_list[__PARAM_INT_11].ident = __PARAM_INT_11;
		status.param_int_list.param_list[__PARAM_INT_11].value = 0; 
		status.param_int_list.param_list[__RECOVERY_STATE].ident = __RECOVERY_STATE;
		status.param_int_list.param_list[__RECOVERY_STATE].value = RECOVERY_STATE; 
		status.param_int_list.param_list[__CONSOLE_MODE].ident = __CONSOLE_MODE;
		status.param_int_list.param_list[__CONSOLE_MODE].value = CONSOLE_MODE; 		
		status.param_str_list[0].ident = __VERSION;
		strlcpy(status.param_str_list[0].value, VERSION_LINE, PARAM_STRING_SIZE);
		status.param_str_list[1].ident = __CMDLINE;
		strlcpy(status.param_str_list[1].value, COMMAND_LINE, PARAM_STRING_SIZE); 
		status.param_str_list[2].ident = __DELTA_LOCATION;
		strlcpy(status.param_str_list[2].value, "/mnt/rsv", PARAM_STRING_SIZE);
		status.param_str_list[3].ident = __PARAM_STR_3;
		strlcpy(status.param_str_list[3].value, "reserved", PARAM_STRING_SIZE);
		status.param_str_list[4].ident = __PARAM_STR_4;
		strlcpy(status.param_str_list[4].value, "reserved", PARAM_STRING_SIZE);		
	}

	return 0;	

fail:
	for (--i; i >= 0; i--) 
		device_remove_file(param_dev, dev_attr[i]);

	return ret;
}

static void param_exit(void)
{
	int i = (ARRAY_SIZE(dev_attr) - 1);

	for (; i >= 0; i--) 
		device_remove_file(param_dev, dev_attr[i]);
}

module_init(param_init);
module_exit(param_exit);

MODULE_AUTHOR("Jeonghwan Min <jh78.min@samsung.com>");
MODULE_DESCRIPTION("Param Interface Driver");
MODULE_LICENSE("GPL");
