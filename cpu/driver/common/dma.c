/*
 * dma驱动应用接口
 *
 *
 * */

#include "dma.h"

static DECLARE_COMPLETION(gx_dma_ok);

static bool test_dma_chan_is_mcu(struct dma_chan *chan)
{
    return !strcmp(dev_name(chan->device->dev), "dma_mcu");
}

static bool gx_dma_filter(struct dma_chan *chan, void *param)
{
    if (!test_dma_chan_is_mcu(chan))
        return false;
    chan->private = param;
    return true;
}

static void gx_dma_callback(void *data)
{
    complete(&gx_dma_ok);
    return ;
}

int gx_dma_sram2dram(void *v_dst, dma_addr_t dma_src, int len)
{
    struct dma_chan *gx_dma_chan;
    struct dma_device *dma_dev;
    struct dma_async_tx_descriptor *gx_dma_desc;
    enum dma_data_direction direction;
    dma_addr_t dma_dst;
    dma_cap_mask_t gx_dma_mask;
    static DEFINE_MUTEX(lock);

    dma_cap_zero(gx_dma_mask);
    dma_cap_set(DMA_SLAVE, gx_dma_mask);

    mutex_lock(&lock);

    /* 1.申请dma_mcu通道 */
    gx_dma_chan = dma_request_channel(gx_dma_mask, gx_dma_filter, NULL);
    if (!gx_dma_chan) {
        printk(KERN_ERR"%s %d: all channel busy\n", __FUNCTION__, __LINE__);
        mutex_unlock(&lock);
        return -EFAULT;
    }

    dma_dev = gx_dma_chan->device;
    // printk("dma open ok ch:%d:%d\n", dma_dev->dev_id ,gx_dma_chan->chan_id);

    /* 2.cache一致性处理,底层实现是根据direction决定是clean还是invaild，dma从sram拷贝数据到dram前，即便cpu中保存着这块内存的cache，直接invaild让cache失效,反正接下来sdram数据还是会被dma修改 */
    direction = DMA_FROM_DEVICE;//应用有些特殊，主要考虑的cache的一致性,sram不需要考虑cache，而dram需要cache一致性处理
    dma_dst = dma_map_single(dma_dev->dev, v_dst, len, direction);
    // printk("dst:%p -> 0x%x, src:0x%x,len:%d\n", v_dst, dma_dst, dma_src, len);

    /* 3.使用dma控制器默认的方式初始化配置MEM_TO_MEM的desc,然后添加自己的回调函数(dma完成后的中断函数中会调用) */
    gx_dma_desc = dma_dev->device_prep_dma_memcpy(gx_dma_chan, dma_dst, dma_src, len, DMA_PREP_INTERRUPT);
    if (IS_ERR_OR_NULL(gx_dma_desc)) {
        printk(KERN_ERR"%s %d\n", __FUNCTION__, __LINE__);
        dma_unmap_single(dma_dev->dev, dma_dst, len, direction);
        dma_release_channel(gx_dma_chan);
        mutex_unlock(&lock);

        return -EFAULT;
    }
    gx_dma_desc->callback = gx_dma_callback;
    gx_dma_desc->callback_param = NULL;
    /* 4.注册desc结构，然后启动dma硬件 */
    dmaengine_submit(gx_dma_desc);
    dma_async_issue_pending(gx_dma_chan);

    /* 5.异步等待dma传输完成,3秒应该够？ */
    if (!wait_for_completion_timeout(&gx_dma_ok, msecs_to_jiffies(3000))) {
        dmaengine_terminate_all(gx_dma_chan);
        dma_unmap_single(dma_dev->dev, dma_dst, len, direction);
        dma_release_channel(gx_dma_chan);
        printk(KERN_ERR"%s %d\n", __FUNCTION__, __LINE__);
        mutex_unlock(&lock);

        return -EFAULT;
    }
    /* 6.invaild cache 然后释放资源 */
    dma_unmap_single(dma_dev->dev, dma_dst, len, direction);
    dma_release_channel(gx_dma_chan);
    mutex_unlock(&lock);

    return 0;
}


