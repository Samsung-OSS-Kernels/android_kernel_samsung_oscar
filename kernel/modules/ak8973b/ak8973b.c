
#include <linux/interrupt.h>
#include <linux/i2c.h>
#include <linux/slab.h>
#include <linux/irq.h>
#include <linux/miscdevice.h>
#include <linux/gpio.h>
#include <linux/earlysuspend.h>
#include <linux/poll.h>

#include <mach/mux.h>
#include <mach/hardware.h>
#include <mach/gpio.h>

#include <asm/uaccess.h>
#include <linux/delay.h>
#include <linux/input.h>
#include <linux/workqueue.h>
#include <linux/freezer.h>

#include "ak8973b.h"
#include "common.h"
#include "ak8973b_i2c.h"
#include "ak8973b_dev.h"

#include "ak8973b_sysfs.h"
#include "dummy_sysfs.h"

#define E_COMPASS_ADDRESS	0x1c	/* CAD0 : 0, CAD1 : 0 */
#define I2C_DF_NOTIFY       0x01


//struct ak8973b_data* akm ;
static int akmd_hdoe ;
static short akmd_delay ;
struct input_dev* input_dev ; 
static struct early_suspend early_suspend ;

DECLARE_WAIT_QUEUE_HEAD( open_wq ) ;
#ifdef CONFIG_SENSORS_SUPPORT_OMS

#define AK8973B_IRQ 	OMAP_GPIO_IRQ(OMAP_GPIO_COMPASS_INT)

#define DEFAULT_POLLING_INTERVAL	200

	static struct work_struct ak8973b_work;
	DECLARE_WAIT_QUEUE_HEAD(ak8973b_poll_wait);
	DECLARE_WAIT_QUEUE_HEAD(ak8973b_data_wait_queue);
	DECLARE_WAIT_QUEUE_HEAD(ak8973b_timer_wait_queue);
	static struct semaphore ak8973b_sem;
	static atomic_t ak8973b_ref_count;
	
	//the scheduled work,read i2c data
	char akm_buf[3] = {0,0,0};

	AK8973B_internal_state_t ak8973b_state = {
		.polling_interval = DEFAULT_POLLING_INTERVAL,
	};
#endif	// CONFIG_SENSORS_SUPPORT_OMS

static int akm_daemon_open( struct inode*, struct file* ) ;
static int akm_daemon_release( struct inode*, struct file* ) ;
static int akm_daemon_ioctl( struct inode*, struct file*, unsigned int, unsigned long ) ;
static ssize_t akm_daemon_read( struct file *filp, char *buf, size_t count, loff_t *ofs );
static ssize_t akm_daemon_write( struct file *filp, const char *buf, size_t count, loff_t *ofs );
static unsigned int akm_daemon_poll( struct file *filp, struct poll_table_struct *pwait );

static int akm_aot_open( struct inode*, struct file* ) ;
static int akm_aot_release( struct inode*, struct file* ) ;
static int akm_aot_ioctl( struct inode*, struct file*, unsigned int, unsigned long ) ;
static ssize_t akm_aot_read( struct file *filp, char *buf, size_t count, loff_t *ofs );
static unsigned int akm_aot_poll( struct file *filp, struct poll_table_struct *pwait );

static int akm_dummy_open(struct inode *inode, struct file *file);

static ssize_t akm_dummy_read(struct file *file, char __user * buffer,
				  size_t size, loff_t * f_pos);

static ssize_t akm_dummy_write(struct file *file, const char __user * buffer,
				  size_t size, loff_t * f_pos);

static unsigned int akm_dummy_poll(struct file *filep, poll_table * pt);
static int akm_dummy_release(struct inode *inode, struct file *filp);

static int AKECS_GetOpenStatus( void ) ;
static int AKECS_GetCloseStatus( void ) ;

atomic_t open_count= ATOMIC_INIT(0) ;
atomic_t open_flag= ATOMIC_INIT(0) ;
atomic_t reserve_open_flag= ATOMIC_INIT(0) ;
atomic_t m_flag= ATOMIC_INIT(0);
atomic_t t_flag= ATOMIC_INIT(0);
atomic_t mv_flag= ATOMIC_INIT(0);


ak8973b_convert_t ak8973b_convert =
{
#if defined(CONFIG_MACH_ARCHER_TARGET_SK)
    .mag_divide_unit= 16.0f,  
    .ori_divide_unit= 64.0f,  
    .hlayout_11= 0 ,
    .hlayout_12= 1 ,
    .hlayout_13= 0 ,
    .hlayout_21= 1 ,
    .hlayout_22= 0 ,
    .hlayout_23= 0 ,
    .hlayout_31= 0 ,
    .hlayout_32= 0 ,
    .hlayout_33= -1 ,
    .mag_axis= { -1, 1, -1 },
    .ori_axis= { 1, 1, 1 },

#elif defined(CONFIG_MACH_ARCHER)
    .mag_divide_unit= 16.0f,  
    .ori_divide_unit= 64.0f,  
    .hlayout_11= 0 ,
    .hlayout_12= 1 ,
    .hlayout_13= 0 ,
    .hlayout_21= 1 ,
    .hlayout_22= 0 ,
    .hlayout_23= 0 ,
    .hlayout_31= 0 ,
    .hlayout_32= 0 ,
    .hlayout_33= -1 ,
    .mag_axis= { -1, 1, -1 },
    .ori_axis= { 1, 1, 1 },

#elif defined(CONFIG_MACH_OSCAR)
    .mag_divide_unit= 16.0f,  
    .ori_divide_unit= 64.0f,  
    .hlayout_11= 0 ,
#if CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV03
    .hlayout_12= -1 ,
#else
    .hlayout_12= 1 ,
#endif
    .hlayout_13= 0 ,
#if CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV03
    .hlayout_21= -1 ,
#else
    .hlayout_21= 1 ,
#endif
    .hlayout_22= 0 ,
    .hlayout_23= 0 ,
    .hlayout_31= 0 ,
    .hlayout_32= 0 ,
    .hlayout_33= -1 ,
    .mag_axis= { -1, 1, -1 },
    .ori_axis= { 1, 1, 1 },

#elif defined(CONFIG_MACH_TICKERTAPE)
    .mag_divide_unit= 16.0f,  
    .ori_divide_unit= 64.0f,  
    .hlayout_11= -1 ,
    .hlayout_12= 0 ,
    .hlayout_13= 0 ,
    .hlayout_21= 0 ,
    .hlayout_22= -1 ,
    .hlayout_23= 0 ,
    .hlayout_31= 0 ,
    .hlayout_32= 0 ,
    .hlayout_33= 1 ,
    .mag_axis= { 1, -1, 1 },
    .ori_axis= { 1, 1, 1 },
#else
    .mag_divide_unit= 16.0f,  
    .ori_divide_unit= 64.0f,  
    .hlayout_11= 0 ,
    .hlayout_12= -1 ,
    .hlayout_13= 0 ,
    .hlayout_21= -1 ,
    .hlayout_22= 0 ,
    .hlayout_23= 0 ,
    .hlayout_31= 0 ,
    .hlayout_32= 0 ,
    .hlayout_33= -1 ,
    .mag_axis= { -1, 1, -1 },
    .ori_axis= { 1, 1, 1 },
#endif
} ;

#ifdef CONFIG_HAS_EARLYSUSPEND
static atomic_t suspend_flag = ATOMIC_INIT(0);
#endif /* CONFIG_HAS_EARLYSUSPEND */ 

/* following are the sysfs callback functions */

#define config_ctrl_reg(name,address) \
	static ssize_t name##_show(struct device *dev, struct device_attribute *attr, \
		char *buf) \
{ \
	struct i2c_client *client = to_i2c_client(dev); \
	return sprintf(buf, "%u\n", i2c_smbus_read_byte_data(client,address)); \
} \
static ssize_t name##_store(struct device *dev, struct device_attribute *attr, \
	const char *buf,size_t count) \
{ \
	struct i2c_client *client = to_i2c_client(dev); \
	unsigned long val = simple_strtoul(buf, NULL, 10); \
	if (val > 0xff) \
		return -EINVAL; \
	i2c_smbus_write_byte_data(client,address, val); \
		return count; \
} \
static DEVICE_ATTR(name, S_IWUSR | S_IRUGO, name##_show, name##_store)

config_ctrl_reg(ms1, AKECS_REG_MS1);

static struct file_operations akm_daemon_fops = 
{
	.owner = THIS_MODULE,
	.open = akm_daemon_open,
	.ioctl = akm_daemon_ioctl,
	.release = akm_daemon_release,
	.read = akm_daemon_read,	
	.write = akm_daemon_write,
	.poll = akm_daemon_poll,
};

static struct file_operations akm_aot_fops = 
{
	.owner = THIS_MODULE,
	.open = akm_aot_open,
	.ioctl = akm_aot_ioctl,
	.release = akm_aot_release,
	.read = akm_aot_read,
	.poll = akm_aot_poll,
};

static struct miscdevice akm_aot_device = 
{
    .minor = MISC_DYNAMIC_MINOR,
	.name = "akm8973_aot",
	.fops = &akm_aot_fops,
};

static struct miscdevice akm_daemon_device =
{
    .minor = MISC_DYNAMIC_MINOR,
	.name = "akm8973_daemon",
	.fops = &akm_daemon_fops,
};

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
#include <linux/sensors_core.h>
static struct sensors_dev sensor_dev = 
{
	.minor = 0,
	.fops = &akm_daemon_fops,
};
static struct file_operations akm_dummy_fops = 
{
	.owner = THIS_MODULE,
	.open = akm_dummy_open,
	.write = akm_dummy_write,
	.release = akm_dummy_release,
	.read = akm_dummy_read,
	.poll = akm_dummy_poll,
};
static struct sensors_dev sensor_dummy_dev = 
{
	.minor = 1,
	.fops = &akm_dummy_fops,
};

#endif

static int AKECS_Init(void)
{
	trace_in() ;
	trace_out() ;
	return 0;
}

static int akm_aot_open(struct inode *inode, struct file *file)
{
	int ret = 0;
	trace_in() ;

    if (atomic_cmpxchg(&open_count, 0, 1) == 0) 
    {
        debug( "atomic_cmpxchg(&open_count, 0, 1)= %d",
                atomic_cmpxchg(&open_count, 0, 1) ) ;
        if (atomic_cmpxchg(&open_flag, 0, 1) == 0) 
        {
            debug( "atomic_cmpxchg(&open_count, 0, 1)= %d",
                    atomic_cmpxchg(&open_count, 0, 1) ) ;
            atomic_set(&reserve_open_flag, 1);
            wake_up(&open_wq);
            ret = 0;
        }
    }

	trace_out() ;
	return ret;
}

static ssize_t akm_aot_read(struct file* filp, char *buf, size_t count, loff_t *ofs)
{
	trace_in();
	trace_out();
	return 0;
}

static unsigned int akm_aot_poll(struct file *filp, struct poll_table_struct *pwait)
{
	trace_in();
	trace_out();
	return 0;
}

static int akm_aot_release(struct inode *inode, struct file *file)
{
	trace_in() ;

	atomic_set(&reserve_open_flag, 0);
	atomic_set(&open_flag, 0);
	atomic_set(&open_count, 0);
	wake_up(&open_wq);

    trace_out() ;
	return 0;
}

static int akm_aot_ioctl(struct inode *inode, struct file *file,
	      unsigned int cmd, unsigned long arg)
{
	void __user *argp = (void __user *)arg;
	short flag;

	trace_in() ;
	debug( "\tcmd= %x", cmd ) ;

	switch (cmd)
	{
		case ECS_IOCTL_APP_SET_MFLAG:
		case ECS_IOCTL_APP_SET_TFLAG:
		case ECS_IOCTL_APP_SET_MVFLAG:
			if (copy_from_user(&flag, argp, sizeof(flag)))
				return -EFAULT;
			if (flag < 0 || flag > 1)
				return -EINVAL;
			break;
		case ECS_IOCTL_APP_SET_DELAY:
		    debug( "\t\tECS_IOCTL_APP_SET_DELAY" ) ;
			if (copy_from_user(&flag, argp, sizeof(flag)))
            {
            	debug( "copy from user() failed, cmd:= %x", cmd ) ;
				return -EFAULT;
            }
			break;
		default:
			break;
	}

	switch (cmd) {
		case ECS_IOCTL_APP_SET_MFLAG:
			atomic_set(&m_flag, flag);
			break;
		case ECS_IOCTL_APP_GET_MFLAG:
			flag = atomic_read(&m_flag);
			break;
		case ECS_IOCTL_APP_SET_TFLAG:
			atomic_set(&t_flag, flag);
			break;
		case ECS_IOCTL_APP_GET_TFLAG:
			flag = atomic_read(&t_flag);
			break;
		case ECS_IOCTL_APP_SET_MVFLAG:
			atomic_set(&mv_flag, flag);
			break;
		case ECS_IOCTL_APP_GET_MVFLAG:
			flag = atomic_read(&mv_flag);
			break;
		case ECS_IOCTL_APP_SET_DELAY:
		    debug( "\t\tECS_IOCTL_APP_SET_DELAY" ) ;
			akmd_delay = flag;
			break;
		case ECS_IOCTL_APP_GET_DELAY:
			flag = akmd_delay;
			break;
	    /*
		case ECS_IOCTL_DEVMGR_GET_DATA:
			AKECS_DATA_Measure();
			break;
		*/
		default:
			return -ENOTTY;
	}

	switch (cmd) {
		case ECS_IOCTL_APP_GET_MFLAG:
		case ECS_IOCTL_APP_GET_TFLAG:
		case ECS_IOCTL_APP_GET_MVFLAG:
		case ECS_IOCTL_APP_GET_DELAY:
			if (copy_to_user(argp, &flag, sizeof(flag)))
				return -EFAULT;
			break;
		default:
			break;
	}

	printk("AKM_AOT_IOCTL:: flag= %d, m_flag= %d, t_flag= %d, mv_flag=%d",flag, atomic_read(&m_flag), atomic_read(&t_flag), atomic_read(&mv_flag) ) ;

    trace_out() ;
	return 0;
}

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
/*
 * return 1 is the data is valid
 */
static int ak8973b_new_data(char* prev_data)
{
	int threshold = ak8973b_state.state;
	
	if(abs(prev_data[0] - akm_buf[0]) >= threshold ||
	   abs(prev_data[1] - akm_buf[1]) >= threshold ||
	   abs(prev_data[2] - akm_buf[2]) >= threshold)
		return 1;
	return 0;
}

static int ak8973b_thread(void *arg)
{
	int ret = 0;
	int wait_ms = 0;
	char prev_data[3];

	DEFINE_WAIT(wait);
	DEFINE_WAIT(data_wait);

	trace_in();

	printk("ECOMPASS: %s: interval[%d]- threshold[%d]\n", __func__, ak8973b_state.polling_interval, ak8973b_state.threshold);

	daemonize("AK893B thread");

	while(1)
	{
		if(!test_bit(AK8973B_THREAD, &ak8973b_state.state))
			break;

		wait_ms = ak8973b_state.polling_interval;

		prepare_to_wait(&ak8973b_timer_wait_queue, &wait, TASK_INTERRUPTIBLE);
		schedule_timeout(msecs_to_jiffies(wait_ms));
		finish_wait(&ak8973b_timer_wait_queue, &wait);

		ret = AKECS_SetMeasure();
		if(ret < 0)
		{
			printk("ECOMPASS: %s: AKECS_SetMeasure failed![%d]\n", __func__, ret);
			continue;
		}

		add_wait_queue(&ak8973b_data_wait_queue, &data_wait);	// wait until data is ready
		remove_wait_queue(&ak8973b_data_wait_queue, &data_wait);
		
		if(ak8973b_new_data(prev_data))
		{
			memcpy(prev_data, akm_buf, sizeof(akm_buf));
			set_bit(AK8973B_NEWDATA, &ak8973b_state.state);
			wake_up_interruptible(&ak8973b_poll_wait);		// wake up poll wait
		}

	}

	trace_out();
	return 0;
}

void ak8973b_start_thread(void)
{
	pid_t ak8973b_thread_pid;

	trace_in();

	if(down_trylock(&ak8973b_sem))
	{
		printk("ECOMPASS: %s: down_trylock failed!\n", __func__);
		return;
	}

	if(!test_bit(AK8973B_THREAD, &ak8973b_state.state))
	{
		set_bit(AK8973B_THREAD, &ak8973b_state.state);

		ak8973b_thread_pid = kernel_thread(ak8973b_thread, &ak8973b_thread_pid, 0);
		if(ak8973b_thread_pid < 0)
		{
			printk(KERN_ERR "ECOMPASS: %s: start thread failed!\n", __func__);
			clear_bit(AK8973B_THREAD, &ak8973b_state.state);
			up(&ak8973b_sem);
			return;
		}
	}

	up(&ak8973b_sem);
	atomic_inc(&ak8973b_ref_count);

	trace_out();	
}

void ak8973b_stop_thread(void)
{
	trace_in();

	if(down_trylock(&ak8973b_sem))
		return;

	if(atomic_dec_and_test(&ak8973b_ref_count))
	{
		clear_bit(AK8973B_THREAD, &ak8973b_state.state);
	}

	up(&ak8973b_sem);
	trace_out();
}

#endif	// CONFIG_SENSORS_SUPPORT_OMS

static int akm_daemon_open(struct inode *inode, struct file *file)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	int ret = 0;

	printk("OPEN ECOMPASS SENSOR\n");
	trace_in();

	if (down_trylock(&ak8973b_sem))
		return -ERESTARTSYS;
	
	atomic_inc(&ak8973b_ref_count);
	up(&ak8973b_sem);
	return ret;

#else
	trace_in();
	trace_out();
	return nonseekable_open(inode, file);
#endif	// CONFIG_SENSORS_SUPPORT_OMS
}

static void get_monotonic_time(struct timeval *tv)
{
	struct timespec ts = {0,};
	ktime_get_ts(&ts);
	tv->tv_sec = ts.tv_sec;
	tv->tv_usec = ts.tv_nsec / 1000;
}

static ssize_t akm_daemon_read(struct file *filp, char *buf, size_t count, loff_t *ofs)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	struct input_event event[3];
	char x, y, z;
	int ret;
	
	trace_in();
	
	x = akm_buf[0];
	y = akm_buf[1];
	z = akm_buf[2];

	get_monotonic_time(&event[0].time);
	event[1].time = event[0].time;
	event[2].time = event[0].time;

	//magnetic datas
	event[0].type = EV_ABS;
	event[1].type = EV_ABS;
	event[2].type = EV_ABS;

	event[0].value = x;
	event[0].code = ABS_HAT0X;

	event[1].value = y;
	event[1].code = ABS_HAT0Y;

	event[2].value = z;
	event[2].code = ABS_BRAKE;
	
	//printk("COMPASS : x(%d), y(%d), z(%d)\n", x, y, z);

	//add values range detection
	if (copy_to_user(buf, event, sizeof(event))) {
		printk(KERN_INFO "Copy Gsensor data Fail!\n");
		ret = -EIO;	
	} else
	ret = sizeof(event);
	
	clear_bit(AK8973B_NEWDATA, &ak8973b_state.state);

	trace_out();
	
	return ret;

#else
	trace_in();
	trace_out();
	return 0;
#endif	// CONFIG_SENSORS_SUPPORT_OMS
}

static ssize_t akm_daemon_write(struct file *filp, const char *buf, size_t count, loff_t *ofs)
{
	void __user *argp = (void __user *)buf;
	int ret = 0;

	char rwbuf[16]; //numfrq[2],msg[RBUFF_SIZE + 1]; 
//	int i = 0;

	msleep(2);
	trace_in();

	if (copy_from_user(&rwbuf, argp, sizeof(rwbuf)))
		return -EFAULT;
/*
	printk("WRITE TO ECOMPASS: count(%d) ", count);
	for(; i <= (int)rwbuf[0]; i++)
		printk("[0x%x]", rwbuf[i]);
	printk("\n");
*/
#if defined(CONFIG_SENSORS_SUPPORT_OMS)	
	if (test_bit(AK8973B_NEWDATA, &ak8973b_state.state))
		return 0;
	
	if (test_bit(AK8973B_ESTIMATING, &ak8973b_state.state))
		return 0;
		
	if(rwbuf[1] == AKECS_REG_MS1 && rwbuf[2] == AKECS_MODE_MEASURE)
		set_bit(AK8973B_ESTIMATING, &ak8973b_state.state);
#endif

	ret = AKI2C_TxData(&rwbuf[1], rwbuf[0]);
	if(ret)
	{
		printk(KERN_ERR "ECOMPASS: %s: AKI2C_TxData failed[%d]!\n", __func__, ret);
		return 0;
	}

	trace_out();

	return count;
}

static unsigned int akm_daemon_poll(struct file *filp, struct poll_table_struct *pwait)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	unsigned int mask = 0;

	trace_in();
	
	if (!test_bit(AK8973B_ESTIMATING, &ak8973b_state.state) &&
	    !test_bit(AK8973B_NEWDATA, &ak8973b_state.state))
	{
		set_bit(AK8973B_ESTIMATING, &ak8973b_state.state);
		AKECS_SetMeasure();
	}

	poll_wait(filp, &ak8973b_poll_wait, pwait);
	
	if (down_trylock(&ak8973b_sem))
		return -ERESTARTSYS;
	
	if (test_bit(AK8973B_NEWDATA, &ak8973b_state.state) )
		mask |= (POLLIN | POLLRDNORM);

	up(&ak8973b_sem);

	trace_out();
	return mask;
#else
	trace_in();
	trace_out();
	return 0;
#endif	// CONFIG_SENSORS_SUPPORT_OMS
}

static int akm_daemon_release(struct inode *inode, struct file *file)
{
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	trace_in();

	printk("CLOSE ECOMPASS SENSOR\n");
	if (down_trylock(&ak8973b_sem))
		return -ERESTARTSYS;

	if(atomic_dec_and_test(&ak8973b_ref_count))
	{
		clear_bit(AK8973B_THREAD, &ak8973b_state.state);
	}

	up(&ak8973b_sem);
	trace_out();

	return 0;
#else
	trace_in();
    trace_out();
	return 0;
#endif	// CONFIG_SENSORS_SUPPORT_OMS
}

static int akm_daemon_ioctl(struct inode *inode, struct file *file, unsigned int cmd, unsigned long arg)
{
	int i;
	void __user *argp = (void __user *)arg;
	char msg[RBUFF_SIZE + 1], rwbuf[16];//, numfrq[2];
	int ret = -1, status;
	short mode, value[12], delay; /* step_count,*/
	
	trace_in() ;
	debug( "cmd= %x", cmd ) ;

    switch (cmd) {
    	case ECS_IOCTL_SET_HDOE:
    	{
    		ret= copy_from_user( &akmd_hdoe, argp, sizeof(akmd_hdoe) ) ;
    		if( ret < 0 )
            {
            	return -EFAULT ;
            }
            printk( "Set HDOE: %d\n", akmd_hdoe ) ;
        }
        break ;
    	case ECS_IOCTL_GET_HDOE:
    	{
    		ret= copy_to_user( argp, &akmd_hdoe, sizeof(akmd_hdoe) ) ;
    		if( ret < 0 )
            {
            	return -EFAULT ;
            }
            printk( "Get HDOE: %d\n", akmd_hdoe ) ;
        }
        break ;
        case ECS_IOCTL_GET_INITIAL_VALUE:
        {
            // debug( "convert_divide_unit= %f", ak8973b_convert.divide_unit) ;
            ret= copy_to_user(argp, 
                        &ak8973b_convert,
                        sizeof(ak8973b_convert_t)) ;
            debug( "ECS_IOCTL_GET_INITIAL_VALUE [ret= %d]", ret ) ;
            if( ret < 0 )
            	return -EFAULT ;
        }
            break ;
        
        case ECS_IOCTL_READ:
        case ECS_IOCTL_WRITE:
        {
            ret= copy_from_user(&rwbuf, argp, sizeof(rwbuf)) ;
            debug( "ECS_IOCTL_READ/WRITE [ret= %d]", ret ) ;
            if( ret < 0 )
                return -EFAULT;
        }
            break;
        
        case ECS_IOCTL_SET_MODE:
            if (copy_from_user(&mode, argp, sizeof(mode)))
                return -EFAULT;
            break;
        case ECS_IOCTL_SET_YPR:
            if (copy_from_user(&value, argp, sizeof(value)))
                return -EFAULT;
            break;
            //case ECS_IOCTL_SET_STEP_CNT:
            // if (copy_from_user(&step_count, argp, sizeof(step_count)))
            //     return -EFAULT;
            // break;
        default:
            break;
    }

	switch (cmd) {
        case ECS_IOCTL_GET_HDOE:
        case ECS_IOCTL_SET_HDOE:
        case ECS_IOCTL_GET_INITIAL_VALUE:
            break ;
		case ECS_IOCTL_INIT:
			ret = AKECS_Init();
			if (ret < 0)
				return ret;
			break;
		case ECS_IOCTL_RESET:
			AKECS_Reset();
			break;
		case ECS_IOCTL_READ:
			debug("ECS_IOCTL_READ [len %02x:]", rwbuf[0]);
			debug("ECS_IOCTL_READ [addr %02x:]", rwbuf[1]);
			if (rwbuf[0] < 1)
				return -EINVAL;
			ret = AKI2C_RxData(&rwbuf[1], rwbuf[0]);
			for(i=0; i<rwbuf[0]; i++){
				debug("ECS_IOCTL_READ [%03x]", rwbuf[i+1]);
			}
			debug("ECS_IOCTL_READ [ret = %d]", ret);
			if (ret < 0)
				return ret;
			break;
            
		case ECS_IOCTL_WRITE:
			debug("ECS_IOCTL_WRITE [len:%02x]", rwbuf[0]);
			for(i=0; i<rwbuf[0]; i++){
				debug("ECS_IOCTL_WRITE [%03x]", rwbuf[i+1]);
			}
			if (rwbuf[0] < 2)
				return -EINVAL;
			ret = AKI2C_TxData(&rwbuf[1], rwbuf[0]);
			debug("ECS_IOCTL_WRITE [ret = %d]", ret);
			if (ret < 0)
				return ret;
			break;
            
		case ECS_IOCTL_SET_MODE:
			ret = AKECS_SetMode((char)mode);
			debug("ECS_IOCTL_SET_MODE [ret = %d]\n", ret);
			if (ret < 0)
				return ret;
			break;
		case ECS_IOCTL_GETDATA:
			ret = AKECS_TransRBuff(msg, RBUFF_SIZE+1);
			debug("ECS_IOCTL_GETDATA [ret = %d]\n", ret);
			if (ret < 0)
				return ret;
			for(i=0; i<ret; i++){
				debug("ECS_IOCTL_GETDATA [%02x]", msg[i]);
			}
			debug("\n");
			break;
		case ECS_IOCTL_SET_YPR:
			AKECS_Report_Value(value);
			break;
		case ECS_IOCTL_GET_OPEN_STATUS:
			status = AKECS_GetOpenStatus();
			break;
		case ECS_IOCTL_GET_CLOSE_STATUS:
			status = AKECS_GetCloseStatus();
			break;
		case ECS_IOCTL_GET_DELAY:
			delay = akmd_delay;
			break;
		default:
			return -ENOTTY;
	}

	switch (cmd) {
        case ECS_IOCTL_GET_HDOE:
        case ECS_IOCTL_SET_HDOE:
        case ECS_IOCTL_GET_INITIAL_VALUE:
            break ;
		case ECS_IOCTL_READ:
			if (copy_to_user(argp, &rwbuf, sizeof(rwbuf)))
				return -EFAULT;
			break;
		case ECS_IOCTL_GETDATA:
			if (copy_to_user(argp, &msg, sizeof(msg)))
				return -EFAULT;
			break;
		case ECS_IOCTL_GET_OPEN_STATUS:
		case ECS_IOCTL_GET_CLOSE_STATUS:
			if (copy_to_user(argp, &status, sizeof(status)))
				return -EFAULT;
			break;

		case ECS_IOCTL_GET_DELAY:
			if (copy_to_user(argp, &delay, sizeof(delay)))
				return -EFAULT;
			break;
		default:
			break;
	}

    trace_out() ;
	return 0;
}

#if defined(CONFIG_SENSORS_SUPPORT_OMS)

struct input_event orientation[4];
int dr = 0;
static int akm_dummy_open(struct inode *inode, struct file *file)
{
	printk("OPEN ORIENTATION SENSOR\n");
	trace_in();
	trace_out();
	/*For dummy node, always be okay*/
	return 0;
}

static ssize_t akm_dummy_read(struct file *file, char __user * buffer,
				  size_t size, loff_t * f_pos)
{
	int ret;
	
	trace_in();
	/* If data not ready, we ignore this operation*/
	if(!dr)
		return 0;
	dr = 0;

	debug("[ORIENTATION] %s\n", __func__);

	//check values range here
	if (copy_to_user(buffer, orientation, sizeof(orientation))) {
		printk(KERN_INFO "Copy orientation data Fail!\n");
		ret = -EIO;	
	} else
		ret = sizeof(orientation);

	trace_out();
	return ret;
}

static ssize_t akm_dummy_write(struct file *file, const char __user * buffer,
				  size_t size, loff_t * f_pos)
{
	/* Make sure data types not change during translation*/
	int x, y, z, hdst;
	s16 buf[4];

	trace_in();

	debug("Dummy write orientation (xyz)\n");

	if (copy_from_user(&buf, buffer, sizeof(buf)))
			return -EFAULT;
	/* Get data from buffer,update by interrupt work */
	x = buf[0];
	y = buf[1];
	z = buf[2];
	hdst = buf[3];

	debug("[ORIENTATION] %s: x=%d,y=%d,z=%d,hdst=%d\n", __func__,
				(signed char)x, (signed char)y, (signed char)z, (signed char)hdst);


	get_monotonic_time(&orientation[0].time);
	orientation[1].time = orientation[0].time;
	orientation[2].time = orientation[0].time;
	orientation[3].time = orientation[0].time;

	orientation[0].type = EV_ABS;
	orientation[1].type = EV_ABS;
	orientation[2].type = EV_ABS;
	orientation[3].type = EV_ABS;

	//orientation type datas
	orientation[0].value = x;
	orientation[0].code = ABS_RX;

	orientation[1].value = y;
	orientation[1].code = ABS_RY;

	orientation[2].value = z;
	orientation[2].code = ABS_RZ;
	
	orientation[3].value = hdst;
	orientation[3].code = ABS_RUDDER;

	dr = 1; /*data ready*/

	
	trace_out();
	return size;
}

static unsigned int akm_dummy_poll(struct file *filep, poll_table * pt)
{
	unsigned int mask = 0;
 
 	trace_in();
 	trace_out();
	
	if(dr)
		mask |= (POLLIN | POLLRDNORM);
	return mask;
}

static int akm_dummy_release(struct inode *inode, struct file *filp)
{
	printk("CLOSE ORIENTATION SENSOR\n");
	/* For dummy node, always close okay */
	trace_in();
 	trace_out();
	return 0;
}

static void ak8973b_int_routine(struct work_struct *work)
{
	akm_buf[0] = AKECS_REG_H1X;
	AKI2C_RxData(akm_buf, 3);
	set_bit(AK8973B_NEWDATA, &ak8973b_state.state);
	clear_bit(AK8973B_ESTIMATING, &ak8973b_state.state);
	wake_up(&ak8973b_poll_wait);
}

irqreturn_t ak8973b_irq(int irq, void *dev_id)
{
	schedule_work(&ak8973b_work);
	return IRQ_HANDLED;
}
#endif

#ifdef CONFIG_HAS_EARLYSUSPEND
void ak8973b_early_suspend(struct early_suspend *handler)
{
	trace_in() ;

	atomic_set(&suspend_flag, 1);
	if (atomic_read(&open_flag) == 2)
		AKECS_SetMode(AKECS_MODE_POWERDOWN);

	atomic_set(&reserve_open_flag, atomic_read(&open_flag));
	atomic_set(&open_flag, 0);
	wake_up(&open_wq);
	
	printk("%s: ak8973b sleep successful!!!\n", __func__);
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	disable_irq(AK8973B_IRQ);
#endif
#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV02) && (CONFIG_OSCAR_REV < CONFIG_OSCAR_REV05)
	gpio_set_value(OMAP_GPIO_SENSOR_EN, GPIO_LEVEL_LOW);
#endif
	trace_out() ;
}

void ak8973b_early_resume(struct early_suspend *handler)
{
	trace_in() ;

	atomic_set(&suspend_flag, 0);
	atomic_set(&open_flag, atomic_read(&reserve_open_flag));
	wake_up(&open_wq);
	
	printk("%s: ak8973b wakeup successful!!!\n", __func__);
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	enable_irq(AK8973B_IRQ);
#endif
	trace_out() ;

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV02) && (CONFIG_OSCAR_REV < CONFIG_OSCAR_REV05)
	gpio_set_value(OMAP_GPIO_SENSOR_EN, GPIO_LEVEL_HIGH);
#endif
	
}
#endif /* CONFIG_HAS_EARLYSUSPEND */ 

static void ak8973b_init_hw(void)
{
	trace_in() ;

	if(gpio_is_valid(OMAP3430_GPIO_COMPASS_RST)){
		if(gpio_request(OMAP3430_GPIO_COMPASS_RST, NULL))
		{
			printk(KERN_ERR "Failed to request OMAP3430_GPIO_COMPASS_RST!\n");
		}
		gpio_direction_output(OMAP3430_GPIO_COMPASS_RST, GPIO_LEVEL_HIGH);
		gpio_set_value(OMAP3430_GPIO_COMPASS_RST, GPIO_LEVEL_LOW);
		msleep(10);
		gpio_set_value(OMAP3430_GPIO_COMPASS_RST, GPIO_LEVEL_HIGH);
	}

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	if(gpio_is_valid(OMAP_GPIO_COMPASS_INT)){
		if(gpio_request(OMAP_GPIO_COMPASS_INT, NULL))
		{
			printk(KERN_ERR "ECOMPASS: %s: can't get int pin\n", __func__);
			return;
		}
		gpio_direction_input(OMAP_GPIO_COMPASS_INT);
	}
	else
	{
		printk("ECOMPASS: %s: COMPASS_INT is not valid!\n", __func__);
	}
#endif	// CONFIG_SENSORS_SUPPORT_OMS

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV02) && (CONFIG_OSCAR_REV < CONFIG_OSCAR_REV05)
	if(gpio_is_valid(OMAP_GPIO_SENSOR_EN)){
		if(gpio_request(OMAP_GPIO_SENSOR_EN, NULL))
		{
			printk(KERN_ERR "ECOMPASS: %s: Failed to request OMAP_GPIO_SENSOR_EN!\n", __func__);
		}
		gpio_direction_output(OMAP_GPIO_SENSOR_EN, GPIO_LEVEL_HIGH);
	}
	else
	{
		printk("ECOMPASS: %s: OMAP_GPIO_SENSOR_EN is not valid!\n", __func__);
	}
#endif	// CONFIG_OSCAR_REV

	trace_out() ; 
}

static int __init ak8973b_driver_init(void)
{
	int ret = 0 ;
	trace_in() ;

#if defined(CONFIG_MACH_HALO) && (CONFIG_HALO_REV < HALO_REV04)
	return -1;
#endif	
	ak8973b_init_hw();
	AKECS_Reset(); /*module reset */
	udelay(200);

	if( ( ret = ak8973b_i2c_drv_init() < 0 ) )
    {
    	debug( "ak8973_i2c_drv_init failed" ) ;
        goto MISC_IRQ_DREG ;
	}

#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
	input_dev = input_allocate_device();

	if (!input_dev) {
		ret = -ENOMEM;
		debug("input_allocate_device failed\n");
		goto exit_input_dev_alloc_failed;
	}
	
	set_bit(EV_ABS, input_dev->evbit);
	set_bit(EV_SYN, input_dev->evbit);

	/* yaw */
	input_set_abs_params(input_dev, ABS_RX, 0, 23040, 0, 0);
	/* pitch */
	input_set_abs_params(input_dev, ABS_RY, -11520, 11520, 0, 0);
	/* roll */
	input_set_abs_params(input_dev, ABS_RZ, -5760, 5760, 0, 0);

	/* temparature */
	input_set_abs_params(input_dev, ABS_THROTTLE, -30, 85, 0, 0);
	
	/* status of magnetic sensor(HDOE) */
	input_set_abs_params(input_dev, ABS_RUDDER, 0, 3, 0, 0);
	
	/* x-axis of raw magnetic vector */
	input_set_abs_params(input_dev, ABS_HAT0X, -2048, 2032, 0, 0);
	/* y-axis of raw magnetic vector */
	input_set_abs_params(input_dev, ABS_HAT0Y, -2048, 2032, 0, 0);
	/* z-axis of raw magnetic vector */
	input_set_abs_params(input_dev, ABS_BRAKE, -2048, 2032, 0, 0);
	
	input_dev->name = "compass";

	ret = input_register_device(input_dev);
	if (ret) {
		debug("Unable to register input device: %s\n",input_dev->name);
		goto exit_input_register_device_failed;
	}

	if( (ret = misc_register(&akm_aot_device)) < 0 )
	{
		debug("akm_aot_device register failed\n");
		goto exit_misc_device_register_failed;
	}

	if( (ret = misc_register(&akm_daemon_device)) < 0 )
        {
		printk(KERN_ERR "akm_daemon_device register failed\n");
		goto exit_misc_device_register_failed;
	}
#endif	// CONFIG_SENSORS_SUPPORT_OMS

#if defined(CONFIG_SENSORS_SUPPORT_OMS)	
	INIT_WORK(&ak8973b_work, ak8973b_int_routine);
	init_waitqueue_head(&ak8973b_poll_wait);	
	init_waitqueue_head(&ak8973b_timer_wait_queue);
	init_waitqueue_head(&ak8973b_data_wait_queue);
        init_MUTEX(&ak8973b_sem);

	if( (ret = ak8973b_sysfs_init(&sensor_dev)) < 0 )
	{
		printk(KERN_ERR "ak8973b_sysfs_init failed!\n");
		goto exit_misc_device_register_failed;
	}
	if( (ret = ak8973b_dummy_sysfs_init(&sensor_dummy_dev)) < 0 )
	{
		printk(KERN_ERR "ak8973b_dummy_sysfs_init failed!\n");
		goto exit_dummy_device_register_failed;
	}

	// enable interrupt
	set_irq_type( AK8973B_IRQ, IRQF_TRIGGER_RISING );	
	if( (ret = request_irq( AK8973B_IRQ, ak8973b_irq, 0, "compass", (void*)NULL)) < 0 )
	{
		printk(KERN_ERR "ECOMPASS: request_irq failed![%d]\n", ret);
	}
	else
	{
		disable_irq( AK8973B_IRQ );
		enable_irq( AK8973B_IRQ );
	}
#endif	// CONFIG_SENSORS_SUPPORT_OMS

//	init_waitqueue_head( &open_wq ) ;
     
#ifdef  CONFIG_HAS_EARLYSUSPEND
    early_suspend.level = EARLY_SUSPEND_LEVEL_BLANK_SCREEN + 1 ;
    early_suspend.suspend = ak8973b_early_suspend;
    early_suspend.resume = ak8973b_early_resume;
    register_early_suspend(&early_suspend);
    debug("ak8973b_probe: early_suspend registered");
#endif // CONFIG_HAS_EARLYSUSPEND
   
	trace_out() ;
	return ret ;

MISC_IRQ_DREG:
#if defined(CONFIG_SENSORS_SUPPORT_OMS)
	free_irq( OMAP3430_GPIO_COMPASS_INT, (void*)NULL ) ;
exit_dummy_device_register_failed:
	ak8973b_sysfs_exit(&sensor_dev);
#endif	// CONFIG_SENSORS_SUPPORT_OMS

exit_misc_device_register_failed:
exit_input_register_device_failed:
#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
	input_free_device(input_dev);
	misc_deregister( &akm_daemon_device ) ;
	misc_deregister( &akm_aot_device ) ;
#endif	// CONFIG_SENSORS_SUPPORT_OMS
exit_input_dev_alloc_failed:

	trace_out() ;
	return ret ;
}

static void __exit ak8973b_driver_exit(void)
{
    int ret = 0 ;

    trace_in() ;

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
    ak8973b_sysfs_exit(&sensor_dev);
    ak8973b_dummy_sysfs_exit(&sensor_dummy_dev);
#endif

    if( ( ret = ak8973b_i2c_drv_exit() < 0 ) )
    {
        debug( "ak8973b_i2c_drv_exit() failed" ) ;
    }

#if !defined(CONFIG_SENSORS_SUPPORT_OMS)
    input_unregister_device( input_dev ) ;

    misc_deregister( &akm_aot_device ) ;
    misc_deregister( &akm_daemon_device ) ;
#endif

    gpio_free(OMAP3430_GPIO_COMPASS_RST);

#if defined(CONFIG_SENSORS_SUPPORT_OMS)
    gpio_free(OMAP_GPIO_COMPASS_INT);
#endif	// CONFIG_SENSORS_SUPPORT_OMS

#if defined(CONFIG_MACH_OSCAR) && (CONFIG_OSCAR_REV >= CONFIG_OSCAR_REV02) && (CONFIG_OSCAR_REV < CONFIG_OSCAR_REV05)
    gpio_free(OMAP_GPIO_SENSOR_EN);
#endif

    trace_out() ;
}


int AKECS_GetOpenStatus(void)
{
	int ret= 0 ;
    trace_in() ;

    ret= wait_event_interruptible(open_wq, (atomic_read(&open_flag) != 0));

    trace_out() ;
    return ret ; 
}

int AKECS_GetCloseStatus(void)
{
	int ret= 0 ;
    trace_in() ;
    
    ret= wait_event_interruptible(open_wq, (atomic_read(&open_flag) <= 0));
    
    trace_out() ;
    return ret ;
}

module_init(ak8973b_driver_init);
module_exit(ak8973b_driver_exit);

MODULE_AUTHOR("SAMSUNG");
MODULE_DESCRIPTION("AK8973B compass driver");
MODULE_LICENSE("GPL");
