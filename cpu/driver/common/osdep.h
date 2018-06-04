#ifndef __COMMON_OSDEP_H__
#define __COMMON_OSDEP_H__
#	include <linux/kernel.h>
#	include <linux/slab.h>
#	include <linux/mm.h>
#	include <linux/ioport.h>
#	include <linux/errno.h>
#	include <linux/vmalloc.h>
#	include <asm/io.h>
#	include <asm/uaccess.h>
#	include <asm/cacheflush.h>
#	include <linux/memory.h>
#	include <linux/interrupt.h>
#	include <linux/delay.h>
#	include <linux/kthread.h>
#	include <asm/div64.h>
#	include <linux/version.h>
#	include <linux/list.h>
#	include <linux/proc_fs.h>
#	include <linux/proc_fs.h>
#	include <linux/time.h>

#	if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,28)
#		include <linux/semaphore.h>
#		include <asm/page.h>
#		include <linux/swab.h>
#	elif LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,26)
#		include <linux/semaphore.h>
#		include <linux/byteorder/swab.h>
#		include <asm-generic/page.h>
#	else
#		include <asm/semaphore.h>
#		include <linux/byteorder/swab.h>
#		include <asm-generic/page.h>
#	endif

extern void* gx_page_malloc(unsigned long size);
extern void  gx_page_free(void *p, unsigned long size);
extern int   gx_copy_to_user(void *to, const void *from, unsigned int n);
extern int   gx_copy_from_user(void *to, const void *from, unsigned int n);
extern void  gx_cache_sync(const void *start, unsigned int size, int direction);
extern void  gx_dcache_inv_range(unsigned int addr, unsigned int size);
extern void  gx_dcache_clean_range(unsigned int addr, unsigned int size);
extern void  gx_dcache_flush_range(unsigned int start, unsigned int end);
extern void* gx_wait_queue_create(void);
extern void  gx_wait_queue_destory(void *queue);
extern int   gx_queue_wait(void *queue, int timeout_us);
extern int   gx_queue_wake(void *queue);
extern void* gx_malloc(unsigned int size);
extern void* gx_mallocz(unsigned int size);
extern void gx_free(void *ptr);
extern unsigned long gx_virt_to_phys(void *addr);
extern void *gx_phys_to_virt(unsigned long addr);

#define gx_printf(fmt, args...)             printk(fmt, ##args)
#define gx_sprintf(buf, fmt, args...)       sprintf(buf, fmt, ##args)
#define gx_snprintf(buf, len, fmt, args...) snprintf(buf, len, fmt, ##args)
#define gx_sscanf(buf, fmt, args...)        sscanf(buf, fmt, ##args)
#define gx_vprintf(fmt, args)               vprintk(fmt, args)

typedef struct mutex gx_mutex_t;
#define gx_mutex_init(m)                  mutex_init(m)
#define gx_mutex_lock(m)                  mutex_lock(m)
#define gx_mutex_trylock(m)               mutex_trylock(m)
#define gx_mutex_unlock(m)                mutex_unlock(m)
#define gx_mutex_destroy(m)               mutex_destroy(m)

#define gx_ioremap(offset,size)             ioremap(offset,size)
#define gx_iounmap(addr)                    iounmap((void *)(addr))

#define gx_request_mem_region(start,len)    request_mem_region(start,len,"vsp")
#define gx_release_mem_region(start,len)    release_mem_region(start,len)

#define gx_mdelay(n)                     mdelay((n))
#define gx_udelay(n)                     udelay(n)
#define gx_msleep(n)                     msleep((n))

typedef struct semaphore gx_sem_id;

extern int gx_sem_create(gx_sem_id *sem_id, unsigned int sem_init_val);
extern int gx_sem_delete(gx_sem_id *sem_id);
extern int gx_sem_post  (gx_sem_id *sem_id);
extern int gx_sem_wait  (gx_sem_id *sem_id);
extern int gx_sem_wait_timeout (gx_sem_id *sem_id,long timeout);
extern int gx_sem_trywait  (gx_sem_id *sem_id);

#endif
