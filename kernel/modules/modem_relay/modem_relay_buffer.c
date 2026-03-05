/*
 *
 * modem_relay_ringbuffer.c: ring buffer implementation for the modem_relay driver
 *
 * 
 */

#include <linux/errno.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/sched.h>
#include <linux/string.h>
#include <asm/uaccess.h>

#include "modem_relay_buffer.h"

void modem_relay_ringbuffer_init(struct modem_relay_ringbuffer *rbuf, void *data, size_t len)
{
	rbuf->pread = rbuf->pwrite = 0;
	rbuf->data = data;
	rbuf->size = len;
	spin_lock_init(&(rbuf->lock));
}

ssize_t modem_relay_ringbuffer_free(struct modem_relay_ringbuffer * rbuf)
{
	ssize_t free;

	free = rbuf->pread - rbuf->pwrite;
	if (free <= 0)
		free += rbuf->size;
	return free - 1;
}

ssize_t modem_relay_ringbuffer_avail(struct modem_relay_ringbuffer * rbuf)
{
	ssize_t avail;

	avail = rbuf->pwrite - rbuf->pread;
	if (avail < 0)
		avail += rbuf->size;
	return avail;
}


ssize_t modem_relay_ringbuffer_read(struct modem_relay_ringbuffer *rbuf, u8 * buf, size_t len,
			    int usermem)
{
	size_t todo = len;
	size_t split;

	split = (rbuf->pread + len > rbuf->size) ? rbuf->size - rbuf->pread : 0;
	if (split > 0) {
		if (!usermem)
			memcpy(buf, rbuf->data + rbuf->pread, split);
		else if (copy_to_user(buf, rbuf->data + rbuf->pread, split))
			return -EFAULT;
		buf += split;
		todo -= split;
		rbuf->pread = 0;
	}
	if (!usermem)
		memcpy(buf, rbuf->data + rbuf->pread, todo);
	else if (copy_to_user(buf, rbuf->data + rbuf->pread, todo))
		return -EFAULT;

	rbuf->pread = (rbuf->pread + todo) % rbuf->size;

	return len;
}

ssize_t modem_relay_ringbuffer_write(struct modem_relay_ringbuffer * rbuf, const u8 * buf,
			     size_t len)
{
	size_t todo = len;
	size_t split;

	split =
	    (rbuf->pwrite + len > rbuf->size) ? rbuf->size - rbuf->pwrite : 0;

	if (split > 0) {
		memcpy(rbuf->data + rbuf->pwrite, buf, split);
		buf += split;
		todo -= split;
		rbuf->pwrite = 0;
	}
	memcpy(rbuf->data + rbuf->pwrite, buf, todo);
	rbuf->pwrite = (rbuf->pwrite + todo) % rbuf->size;

	return len;
}


EXPORT_SYMBOL(modem_relay_ringbuffer_init);
EXPORT_SYMBOL(modem_relay_ringbuffer_free);
EXPORT_SYMBOL(modem_relay_ringbuffer_avail);
EXPORT_SYMBOL(modem_relay_ringbuffer_read);
EXPORT_SYMBOL(modem_relay_ringbuffer_write);
