#include <linux/module.h>
#include <linux/slab.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/version.h>

#include <linux/device.h>
#include <linux/io.h>
#include <linux/miscdevice.h>

#include <linux/string.h>
#include <linux/ctype.h>
#include <asm/uaccess.h>
#include "dma.h"

#define MOD_NAME "tstdma"

int tstdma_open(struct inode * inode, struct file * filp)
{
	return 0;
}

int tstdma_release(struct inode * inode, struct file * filp)
{
	return 0;
}

ssize_t tstdma_read(struct file *filp, char __user * buf, size_t count, loff_t * offset)
{
	return 0;
}

ssize_t tstdma_write(struct file * filp, const char __user * buf, size_t count, loff_t * offset)
{
	int i;
	char *cmdline;
	u32 sram_addr;
	char* dram_buf;
	int len;
	int ret;

	if (count < 2)
		return -EINVAL;

	cmdline = kmalloc(count, GFP_KERNEL);
	if (!cmdline)
		return -ENOMEM;

	if (copy_from_user(cmdline, buf, count)) {
		ret = -EINVAL;
		goto err_free;
	}

	if (sscanf(cmdline, "0x%x %d\n", &sram_addr, &len) !=2) {
		ret = -EINVAL;
		goto err_free;
	}

	/* check sram available */

	dram_buf = kmalloc(len, GFP_KERNEL | GFP_DMA);
	if (!dram_buf) {
		ret = -ENOMEM;
		goto err_free;
	}

	printk("sram(0x%x:%d) -> dram(%p)\n", sram_addr, len, dram_buf);

	if (gx_dma_sram2dram(dram_buf, (dma_addr_t)sram_addr, len)) {
		printk("sram2dram err\n");
		ret = -EINVAL;
		kfree(dram_buf);
		goto err_free;
	}

	printk("start dst:\n");
	for (i=0; i < len; i++) {
		printk(" %02x", *(dram_buf+i) );
		if(i%8 == 7)
			printk("\n");
	}
	printk("dst end\n");
	return count;
err_free:
	kfree(cmdline);
	return ret;
}

struct file_operations tstdma_fops = {
	.open	=	tstdma_open,
	.release=	tstdma_release,
	.read	=	tstdma_read,
	.write	=	tstdma_write,
};

static struct miscdevice tstdma_misc = {
    .minor      = MISC_DYNAMIC_MINOR,
    .name       = MOD_NAME,
    .fops       = &tstdma_fops,
};

int __init tstdma_init_module(void)
{
	int ret;

    ret = misc_register(&tstdma_misc);
    if(ret) {
        printk("misc_register err\n");
        return -ENOMEM;
    }
	printk(KERN_INFO "%s: module loaded\n", MOD_NAME);
	return 0;
}

static void tstdma_cleanup_module(void)
{
	misc_deregister(&tstdma_misc);
	printk(KERN_INFO "%s: module cleanup\n", MOD_NAME);
}

module_init(tstdma_init_module);
module_exit(tstdma_cleanup_module);

MODULE_AUTHOR("zhangjun");
MODULE_DESCRIPTION("dma test for sram to dram");
MODULE_LICENSE("GPL");
