/*   
 * modem_relay.c 
 */

#include <linux/version.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/skbuff.h>
#include <linux/tty.h>
#include <linux/kmod.h>
#include <linux/init.h>
#include <linux/list.h>
#include <linux/netdevice.h>
#include <linux/poll.h>
#include <linux/filter.h>
#include <linux/rtnetlink.h>
#include <linux/if_arp.h>
#include <linux/ip.h>
#include <linux/tcp.h>
#include <linux/spinlock.h>
#include <linux/smp_lock.h>
#include <asm/atomic.h>
#include <asm/uaccess.h>
#include "modem_relay_buffer.h"

#define RELAY_UNBIND   _IOWR('t', 165, int)   /*unbind */
#define RELAY_CREATEBRDEVICE _IOWR('t', 166, int)   /*create RELAY bridge device*/
#define RELAY_BINDPEER    _IOWR('t', 167, int)   /*bind with another bridge device*/

#define BUFSIZE        (1024 * 64)
#define THROTLETHRESHOLD (BUFSIZE*3)/4
#define UNTHROTLETHRESHOLD (BUFSIZE)/4

struct modem_relay_struct {

    struct tty_struct *tty; /*tty device instance it attached*/

    unsigned char buf1[BUFSIZE];
    struct modem_relay_ringbuffer rbuf1;

    int bridge_index;    
    int peer_index;

    /* for modem +++ escape */
    unsigned long	last_recv_for_esc;
    u16                esc_char_count;
    u16                bindFlag;
    spinlock_t        mutexlock;
};

#define MODEM_PDP_CID 3
#define MAX_ESC_CHAR_COUNT 3

#define RECV_RUNNING 0
static unsigned long modem_relay_recv_flags = 0;

static void receive_worker(struct work_struct *private_);


#define MODEM_RELAY_BRIDGE_MAX  4
static struct tty_struct * modem_relay_bridge_tty[MODEM_RELAY_BRIDGE_MAX];

static struct workqueue_struct *modem_relay_receive_work_queue;
static DECLARE_WORK(modem_relay_receive_work, receive_worker);

/*
 * TTY line discpline: RELAY line discpline
 */

static ssize_t
modem_relay_ldisc_write(struct tty_struct *tty, struct file *file,
           const unsigned char *buf, size_t count);

static void check_unthrottle(struct tty_struct *tty)
{
    if (tty->count &&
        test_bit(TTY_THROTTLED, &tty->flags) &&
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
        tty->driver->unthrottle
#else
        tty->ops->unthrottle
#endif
    )       
    {
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
        tty->driver->unthrottle(tty);
#else
        tty->ops->unthrottle(tty);
#endif
        clear_bit(TTY_THROTTLED, &tty->flags);
    }
}


static int
modem_relay_ldisc_open(struct tty_struct *tty)
{

    struct modem_relay_struct * prelay = NULL;
    int err = -ENOMEM;
    
    //printk(KERN_ALERT "modem_relay_ldisc_open \n");
    
    
    prelay = kmalloc(sizeof(struct modem_relay_struct), GFP_KERNEL);
    if(prelay == 0)
    {
        printk(KERN_ERR "Modem relay: can not get memory for modem relay\n");
        return err;
    }
    memset(prelay, 0, sizeof(struct modem_relay_struct));

    tty->disc_data = prelay;

    prelay->tty = tty;
    prelay->bridge_index = -1;
    prelay->peer_index = -1;
    spin_lock_init(&prelay->mutexlock);

    modem_relay_ringbuffer_init(&prelay->rbuf1, prelay->buf1, BUFSIZE);

    check_unthrottle(tty);

    return 0;
    
}

static void
modem_relay_ldisc_close(struct tty_struct *tty)
{
    struct modem_relay_struct * prelay = NULL;

    prelay = (struct modem_relay_struct *)tty->disc_data ;
    tty->disc_data = 0;

    printk(KERN_ALERT "modem_relay_ldisc_close %d\n", prelay->bridge_index);
    
    //MUTEX_ACQUIRE();
    if(prelay->bridge_index >= 0 && prelay->bridge_index <= MODEM_RELAY_BRIDGE_MAX - 1)
    {
        modem_relay_bridge_tty[prelay->bridge_index] = NULL;
    }
    //MUTEX_RELEASE();
    
    if (prelay) 
    {
        kfree(prelay);
    }
}


static ssize_t
modem_relay_ldisc_read(struct tty_struct *tty, struct file *file,
          unsigned char *buf, size_t count)
{
    (void)tty; (void)file;(void)buf;(void)count;
    printk(KERN_ALERT "modem_relay_ldisc_read\n");
    return -EAGAIN;
}

static ssize_t
modem_relay_ldisc_write(struct tty_struct *tty, struct file *file,
           const unsigned char *buf, size_t count)
{
    const unsigned char *b = buf;
    int c = 0;
    int retval = 0;

    (void)file; //(void)buf; (void)count;
    
    //printk(KERN_ALERT "modem_relay_ldisc_write\n");

    while (count > 0) 
    {
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
        c = tty->driver->write(tty, b, count);
#else
        c = tty->ops->write(tty, b, count);
#endif
        
        if (c < 0) 
        {
            retval = c;
            break;
        }
        if (!c)
            break;
        b += c;
        count -= c;
    }
    return (b - buf) ? b - buf : retval;
}

static int
modem_relay_ldisc_ioctl(struct tty_struct *tty, struct file *file,
           unsigned int cmd, unsigned long arg)
{
    int err = -EFAULT, i = 0;
    struct modem_relay_struct *prelay = tty->disc_data;

    (void)file;
    printk(KERN_ALERT "modem_relay_ldisc_ioctl\n");
    switch(cmd)    
    {
        case RELAY_CREATEBRDEVICE:
            if( prelay->bridge_index != -1 )
            {
                /* already create network interface or bridge device for this port */
                err = -EEXIST;
                break;
            }
            //MUTEX_ACQUIRE();
            for (i = 0; i < MODEM_RELAY_BRIDGE_MAX; i++) {
                if (modem_relay_bridge_tty[i] == NULL) {
                    modem_relay_bridge_tty[i] = tty;
                    prelay->bridge_index = i;
                    break;
                } 
            }
           //MUTEX_RELEASE();
        
            if( prelay->bridge_index >= 0 )
            {
                err = -EFAULT;
                if ( put_user(prelay->bridge_index, (int*)arg) ) break;
                err = 0;
                break;
            }

            prelay->bridge_index = -1;
            err = -ENOMEM;
            
            break;        
            
        case RELAY_BINDPEER:
            /* 
            * should first create bridge device, 
            * then to bind to peer 
            */
            if( prelay->bridge_index == -1 ) break;

         
            if( get_user(i, (int*)arg) ) break;

            /*
            * we only check if unit >= 0, more check will 
            * be made in bridge module
            */
            if( i < 0 ) break;

            err = -ENOENT;

            if(modem_relay_bridge_tty[i] == NULL) break;

            prelay->peer_index = i;

            prelay->bindFlag = 1;
            err = 0;
            break;            
            
        case RELAY_UNBIND:
            printk(KERN_ALERT "RELAY_UNBIND\n");
            prelay->bindFlag = 0;
            prelay->peer_index = -1;
            err = 0;
            break;
            
        default:
            break;
    }
    
    return err;
}

static unsigned int
modem_relay_ldisc_poll(struct tty_struct *tty, struct file *file, poll_table *wait)
{
    (void)tty; (void)file; (void)wait;
    return 0;
}


static ssize_t 
modem_relay_ldisc_chars_in_buffer(struct tty_struct *tty)
{
    (void)tty;
    printk(KERN_ALERT "modem_relay_ldisc_chars_in_buffer\n");
    return 0;
}

static void
modem_relay_ldisc_receive(struct tty_struct *tty, const unsigned char *buf,
          char *flags, int count)
{
    
    struct modem_relay_struct * prelay = (struct modem_relay_struct *)tty->disc_data;
    int f, i;

    /* for modem +++ escape */
    int esc_char_recv = 0;
    int k;

    if(prelay == 0) return;

    if(prelay->bindFlag == 0)
    {
        printk(KERN_ALERT "bindFlag is 0\n");
        return;
    }
    
    if (count <= 0)
    {
        return;
    }

    //printk(KERN_ALERT "modem_relay_ldisc_receive %d\n", count);

    /* for modem +++ escape */
    if ( count <= (MAX_ESC_CHAR_COUNT - prelay->esc_char_count) ) 
    {
        if ( (prelay->esc_char_count > 0) || 
            ( (prelay->esc_char_count == 0) && ((jiffies - prelay->last_recv_for_esc) >= 10) ) ) 
        {

            for (k = 0; k < count; k++)
            {
                if ( (flags != 0) && (flags[k] != 0) )
                    break;
                if (buf[k] != '+')
                    break;
                prelay->esc_char_count++;
            }
            if (k == count)
            {
                esc_char_recv = 1;
                if (prelay->esc_char_count == MAX_ESC_CHAR_COUNT) 
                {
                    /* OK, we got escape +++ */
                    printk("\nModem relay: got escape +++!\n");
                    if(tty->session)
                    {
                        printk("\nsend sigup ap!\n");
                        if( kill_pid(tty->session, SIGHUP, 1) != 0 ) 
                        {
                            printk("\nModem relay: fail to send SIGHUP to modem engine!\n");
                        }
                    }
                    esc_char_recv = 0; /* prepare for next escape +++ */
                }
            }
        }
    }
    if (!esc_char_recv) 
    {
        prelay->esc_char_count = 0;
        prelay->last_recv_for_esc = jiffies;
    }

    f = 0;
    if (flags != 0) 
    {
        /* check the flags to see if any char had an error */
        for (i = 0; i < count; ++i)
        {
            if ((f = flags[i]) != 0) break;
        }
    }
    if (f != 0)  return;
    
     //printk(KERN_ALERT "modem_relay_ldisc_receive count is %d, index %d\n", 
     //   count, prelay->bridge_index);
    
    spin_lock_bh(&prelay->rbuf1.lock);

    if(modem_relay_ringbuffer_free(&prelay->rbuf1) < count)
    {
        printk(KERN_ALERT "data overflow from tty %d discard\n", prelay->bridge_index);
    }
    else
    {
        count = modem_relay_ringbuffer_write(&prelay->rbuf1, buf, count);
    }
    
    spin_unlock_bh(&prelay->rbuf1.lock);
    
    count = modem_relay_ringbuffer_avail(&prelay->rbuf1);

    if(prelay->rbuf1.bufmaxrecord  < count)
    {
        prelay->rbuf1.bufmaxrecord = count;
        //printk(KERN_ALERT "ringbuf1 has max data %d, index %d\n", prelay->rbuf1.bufmaxrecord, prelay->bridge_index);
    }

    if (count >= THROTLETHRESHOLD) 
    {
        spin_lock_bh(&prelay->mutexlock);
        /* check TTY_THROTTLED first so it indicates our state */
        if (!test_bit(TTY_THROTTLED, &tty->flags) &&
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
            tty->driver->throttle
#else
            tty->ops->throttle
#endif
        )
        {
            //printk(KERN_ALERT "throttle %d\n", prelay->bridge_index);
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
            tty->driver->throttle(tty);
#else
            tty->ops->throttle(tty);
#endif
            set_bit(TTY_THROTTLED, &tty->flags);
        }
        spin_unlock_bh(&prelay->mutexlock);
    }
    
    queue_work(modem_relay_receive_work_queue, &modem_relay_receive_work);

}

static void
modem_relay_ldisc_wakeup(struct tty_struct *tty)
{
    struct modem_relay_struct * prelay = (struct modem_relay_struct *)tty->disc_data;
    if(prelay == 0) return;

    if(prelay->bindFlag == 0)
    {
        printk(KERN_ALERT "bindFlag is 0\n");
        return;
    }
    //printk(KERN_ALERT "modem_relay_ldisc_wakeup index %d \n", prelay->bridge_index); 
    queue_work(modem_relay_receive_work_queue, &modem_relay_receive_work);
}

static void receive_worker(struct work_struct *private_)
{
    int i, count,room;
    struct tty_struct *p_tty = NULL, *p_peertty = NULL;
    struct modem_relay_struct * p_relay = NULL;
    static unsigned char buf[BUFSIZE];
    
    (void)(private_);

    if (test_and_set_bit(RECV_RUNNING, &modem_relay_recv_flags)) {
        queue_work(modem_relay_receive_work_queue, &modem_relay_receive_work);
        return;
    }

    for(i = 0; i < MODEM_RELAY_BRIDGE_MAX; i++)
    {
        p_tty = modem_relay_bridge_tty[i];
        
        if(p_tty == NULL)
        {
            break;
        }
        
        p_relay = p_tty->disc_data;
        
        if(p_relay == NULL || p_relay->bridge_index != i || p_relay->peer_index < 0 || 
            p_relay->peer_index >= MODEM_RELAY_BRIDGE_MAX)
        {
            break;
        }

        p_peertty = modem_relay_bridge_tty[p_relay->peer_index];

        if(p_peertty == NULL)
        {
            break;
        }

        count = modem_relay_ringbuffer_avail(&p_relay->rbuf1);

        if(count > 0)
        {
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
            room = p_peertty->driver->write_room(p_peertty);
#else
            room = p_peertty->ops->write_room(p_peertty);
#endif
            if(count > room)
            {
                if(!test_bit(TTY_DO_WRITE_WAKEUP, &p_peertty->flags))
                {
                    printk(KERN_ALERT "setbit WAKEUP flag index %d\n", p_relay->peer_index);
                    set_bit(TTY_DO_WRITE_WAKEUP, &p_peertty->flags);
                }
                count = room;
            }
            else
            {
                if (test_bit(TTY_DO_WRITE_WAKEUP, &p_peertty->flags))
                {
                    printk(KERN_ALERT "clear_bit WAKEUP flag index %d\n", p_relay->peer_index);
                    clear_bit(TTY_DO_WRITE_WAKEUP, &p_peertty->flags);
                }
            }

            if(!count)
            {
                //printk(KERN_ALERT "tty room is empty index is %d\n", p_relay->peer_index);
            }
        }

        if(count)
        {
            count = modem_relay_ringbuffer_read(&p_relay->rbuf1, buf, count, 0);
            modem_relay_ldisc_write(p_peertty, NULL, buf, count);
            //printk(KERN_ALERT "write tty index %d count is %d\n",  p_relay->peer_index, count);
        }

        count = modem_relay_ringbuffer_avail(&p_relay->rbuf1);

        if(count <= UNTHROTLETHRESHOLD)
        {
            spin_lock_bh(&p_relay->mutexlock);
            if(test_bit(TTY_THROTTLED, &p_tty->flags) &&
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
                p_tty->driver->unthrottle
#else
                p_tty->ops->unthrottle
#endif
            )
            {
                //printk(KERN_ALERT "unthrottle %d\n", p_relay->bridge_index);
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
                p_tty->driver->unthrottle(p_tty);
#else
                p_tty->ops->unthrottle(p_tty);
#endif
                clear_bit(TTY_THROTTLED, &p_tty->flags);
            }
            spin_unlock_bh(&p_relay->mutexlock);
        }
   }
    
    clear_bit(RECV_RUNNING, &modem_relay_recv_flags);

}


static struct 
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,28)
tty_ldisc   modem_relay_ldisc = 
#else
tty_ldisc_ops modem_relay_ldisc = 
#endif
 {
    magic:  TTY_LDISC_MAGIC,
    name:   "modem relay",
    open:   modem_relay_ldisc_open,
    close:  modem_relay_ldisc_close,
    chars_in_buffer: modem_relay_ldisc_chars_in_buffer,
    read:   modem_relay_ldisc_read,
    write:  modem_relay_ldisc_write,
    ioctl:  modem_relay_ldisc_ioctl,
    poll:   modem_relay_ldisc_poll,
    receive_buf: modem_relay_ldisc_receive,
    write_wakeup: modem_relay_ldisc_wakeup,
};

#ifndef N_MODEM_RELAY
#define N_MODEM_RELAY 18
#endif


/* Module Functions*/

/*
 * Module init function
 */
static int __init 
modem_relay_init(void)
{
    int err = 0;

    modem_relay_receive_work_queue = create_workqueue("relayqueue");
    memset(modem_relay_bridge_tty, 0, sizeof(struct tty_struct *)*MODEM_RELAY_BRIDGE_MAX);
      
    err = tty_register_ldisc(N_MODEM_RELAY, &modem_relay_ldisc);
    if (err != 0)
    {
        printk(KERN_ERR "Modem relay: error %d registering line disc.\n",err);
    }
    else
    {
        printk(KERN_ALERT "Modem relay init sucess\n");
    }
    
    return err;
}

/*
 * Module clean up function
*/
static void __exit 
modem_relay_cleanup(void)
{
    int err = 0;

    destroy_workqueue(modem_relay_receive_work_queue);
    
    err = tty_unregister_ldisc(N_MODEM_RELAY);
    if (err != 0)
    {    
        printk(KERN_ERR "Modem relay: error %d failed to unregister modem relay line discipline\n", err);
    }
    else
    {
        printk(KERN_ALERT "Modem relay exit sucess\n");
    }    
 }

module_init(modem_relay_init);
module_exit(modem_relay_cleanup);

MODULE_LICENSE("GPL");
