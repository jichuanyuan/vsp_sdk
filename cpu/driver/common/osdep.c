#include <linux/module.h>
#include <linux/fs.h>
#include <linux/sched.h>
#include <linux/poll.h>
#include <linux/agpgart.h>
#include <linux/err.h>
#include <linux/in.h>
#include <linux/netlink.h>
#include <linux/writeback.h>
#include <linux/sysctl.h>
#include <linux/gfp.h>
#include <linux/i2c.h>
#include "osdep.h"
#include "log.h"

void *gx_page_malloc(unsigned long size)
{
	unsigned long real_size = size <= 4096 ? 4096 : size;

	return (void *)__get_free_pages(GFP_KERNEL | __GFP_REPEAT, get_order(real_size));
}

void gx_page_free(void *p, unsigned long size)
{
	unsigned long real_size = size <= 4096 ? 4096 : size;

	free_pages((unsigned long)p, get_order(real_size));
}

int gx_copy_to_user(void *to, const void *from, unsigned int n)
{
	return copy_to_user(to, from, n);
}

int gx_copy_from_user(void *to, const void *from, unsigned int n)
{
	return copy_from_user(to, from, n);
}

void gx_cache_sync(const void *start, unsigned int size, int direction)
{
	flush_cache_all();
	outer_flush_all();
}

void gx_dcache_inv_range(unsigned int addr, unsigned int size)
{
	void *p = (void *)addr;
	phys_addr_t phys_start = virt_to_phys(p);

	__cpuc_flush_dcache_area(p, size);
	outer_inv_range(phys_start, phys_start + size);
}

void gx_dcache_clean_range(unsigned int addr, unsigned int size)
{
	void *p = (void *)addr;
	phys_addr_t phys_start = virt_to_phys(p);

	__cpuc_flush_dcache_area(p, size);
	outer_clean_range(phys_start, phys_start + size);
}

void gx_dcache_flush_range(unsigned int start, unsigned int end)
{
	unsigned int size = end - start;
	gx_cache_sync((void*)start, size, DMA_BIDIRECTIONAL);
}

void *gx_wait_queue_create(void)
{
	wait_queue_head_t *wq = gx_malloc(sizeof(wait_queue_head_t));

	init_waitqueue_head(wq);
	return wq;
}

void gx_wait_queue_destory(void *queue)
{
	wait_queue_head_t *wq = (wait_queue_head_t *)queue;

	if (wq) {
		init_waitqueue_head(wq);
		gx_free(wq);
	}
}

int gx_queue_wait(void *queue, int timeout_us)
{
	int ret = 0;
	wait_queue_head_t *wq = (wait_queue_head_t *)queue;

	if (wq == NULL) {
		LogFormat(ERROR, "%s %d\n", __FUNCTION__, __LINE__);
		return -EFAULT;
	}

	if (timeout_us >= 0) {
		ret = wait_event_interruptible_timeout(*wq, 0, msecs_to_jiffies(timeout_us/1000));
		if (ret <= 0) {
			LogFormat(WARNING, "%s %d\n", __FUNCTION__, __LINE__);
			return -EFAULT;
		}
	} else
		wait_event_interruptible(*wq, 0);

	return 0;
}

int gx_queue_wake(void *queue)
{
	wait_queue_head_t *wq = (wait_queue_head_t *)queue;

	if (wq == NULL) {
		LogFormat(ERROR, "%s %d\n", __FUNCTION__, __LINE__);
		return -EFAULT;
	}

	wake_up_interruptible(wq);

	return 0;
}

void *gx_malloc(unsigned int size)
{
	return kmalloc(size, GFP_KERNEL | __GFP_REPEAT);
}

void *gx_mallocz(unsigned int size)
{
	void *p = kmalloc(size, GFP_KERNEL | __GFP_REPEAT);

	if (p)
		memset(p, 0, size);
	return p;
}

void gx_free(void *ptr)
{
	if (ptr)
		kfree(ptr);
}

unsigned long gx_virt_to_phys(void *addr)
{
	return virt_to_phys(addr);
}

void *gx_phys_to_virt(unsigned long addr)
{
	return phys_to_virt(addr);
}

int gx_sem_create(gx_sem_id *sem_id, unsigned int sem_init_val)
{
	sema_init(sem_id, (int)sem_init_val);

	return 0;
}

int gx_sem_delete(gx_sem_id *sem_id)
{
	return -1;
}

int gx_sem_post(gx_sem_id *sem_id)
{
	up(sem_id);

	return 0;
}

int gx_sem_wait(gx_sem_id *sem_id)
{
	down(sem_id);

	return 0;
}

int gx_sem_wait_timeout(gx_sem_id *sem_id, long timeout)
{
	return down_timeout(sem_id, timeout/10);
}

int gx_sem_trywait(gx_sem_id *sem_id)
{
	return (!down_trylock(sem_id) ? 0 : -1);
}
