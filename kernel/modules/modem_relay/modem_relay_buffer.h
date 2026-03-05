/*
 *
 * modem_relay_ringbuffer.h: ring buffer implementation for the modem_relay driver
 *
 *
 */

#ifndef _MODEM_RELAY_RINGBUFFER_H_
#define _MODEM_RELAY_RINGBUFFER_H_

#include <linux/spinlock.h>
#include <linux/wait.h>

struct modem_relay_ringbuffer {
	u8 *data;
	ssize_t size;
	ssize_t pread;
	ssize_t pwrite;
	spinlock_t lock;
       ssize_t bufmaxrecord;
};

/*
** Notes:
** ------
** (1) For performance reasons read and write routines don't check buffer sizes
**     and/or number of bytes free/available. This has to be done before these
**     routines are called. For example:
**
**     *** write <buflen> bytes ***
**     free = modem_relay_ringbuffer_free(rbuf);
**     if (free >= buflen)
**         count = modem_relay_ringbuffer_write(rbuf, buffer, buflen);
**     else
**         ...
**
**     *** read min. 1000, max. <bufsize> bytes ***
**     avail = modem_relay_ringbuffer_avail(rbuf);
**     if (avail >= 1000)
**         count = modem_relay_ringbuffer_read(rbuf, buffer, min(avail, bufsize), 0);
**     else
**         ...
**
** (2) If there is exactly one reader and one writer, there is no need
**     to lock read or write operations.
**     Two or more readers must be locked against each other.
**     Flushing the buffer counts as a read operation.
**     Two or more writers must be locked against each other.
*/

/* initialize ring buffer, lock and queue */
extern void modem_relay_ringbuffer_init(struct modem_relay_ringbuffer *rbuf, void *data,
				size_t len);

/* return the number of free bytes in the buffer */
extern ssize_t modem_relay_ringbuffer_free(struct modem_relay_ringbuffer *rbuf);

/* return the number of bytes waiting in the buffer */
extern ssize_t modem_relay_ringbuffer_avail(struct modem_relay_ringbuffer *rbuf);

/*
** read <len> bytes from ring buffer into <buf>
** <usermem> specifies whether <buf> resides in user space
** returns number of bytes transferred or -EFAULT
*/
extern ssize_t modem_relay_ringbuffer_read(struct modem_relay_ringbuffer *rbuf, u8 * buf,
				   size_t len, int usermem);

/*
** write <len> bytes to ring buffer
** <usermem> specifies whether <buf> resides in user space
** returns number of bytes transferred or -EFAULT
*/
extern ssize_t modem_relay_ringbuffer_write(struct modem_relay_ringbuffer *rbuf, const u8 * buf,
				    size_t len);


#endif /* _MODEM_RELAY_RINGBUFFER_H_ */
