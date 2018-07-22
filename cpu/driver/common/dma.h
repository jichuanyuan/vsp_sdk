#ifndef __COMMON_DMA_H__
#define __COMMON_DMA_H__
#include <linux/module.h>
#include <linux/slab.h>
#include <linux/sched.h>
#include <linux/init.h>
#include <linux/version.h>
#include <linux/dmaengine.h>
#include <linux/dma-mapping.h>
#include <linux/device.h>


/*
 * 这个函数从使用mcu的dma从sram的dma_src位置拷贝len长度数据到内存虚拟地址v_dst的位置
 * v_dst: 内存虚拟地址,事先从内核申请好的连续内存
 * dma_src: sram对应dma的总线地址(物理地址)
 * len: dma传输数据长度
 * 返回值：0:dma数据传输正常完成，<0:出错
 * */
extern int gx_dma_sram2dram(void *v_dst, dma_addr_t dma_src, int len);

#endif
