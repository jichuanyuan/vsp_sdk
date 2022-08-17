/* Voice Signal Preprocess
 * Copyright (C) 2001-2022 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_spi_demo.c
 *
 */

#include "vsp_hook.h"
#include "common.h"
#include "board_config.h"
#include <driver/delay.h>
#include <driver/spi.h>
#include <driver/device.h>
#include <vsp_context.h>


#define LOG_TAG "[HOOK]"
//=================================================================================================
// Hook Event Process
#define SPI_TEST_BUF_LEN     1024*64
static uint8_t spi_test_buf[SPI_TEST_BUF_LEN+16] __attribute__((aligned(16))) = {0};
static uint8_t g_spi_test_master_init_flag = 0;

static struct sflash_master g_spi_master_test={
        .bus_num           = 0,
        .spi={
            .master        = NULL,
            .chip_select   = 0,
            .max_speed_hz  = 3*100*1000,
            .mode          = 0,
            .bits_per_word = 8,
        //    .data_format = 0,
        },
    };

static unsigned long int spi_test_holdrand_test = 1;
static uint32_t inline spi_test_rand(void)
{
    return (((spi_test_holdrand_test = spi_test_holdrand_test * 214013L + 2531011L) >> 16 ) & 0xff);
}

void print_buffer(int start, char *buffer, int flag, int len, int align)
{
    static unsigned long counts = 0;
    counts++;
    printf("count: %d  xxxxxx\n",counts);
    for (int i = 0; i < len/align; i++)
    {
        for (int j = 0; j < align; j++)
        {
            printf("%2x ",buffer[(i+1)*j]);
        }
        printf("\n");
    }
    
}

static int spi_master_test_init(struct sflash_master *spi_master)
{
    int iRet = 0;
    printf(LOG_TAG"%s : %d \n", __func__, __LINE__);
    iRet = spi_flash_register_master(spi_master);
    if(spi_master->spi.master != NULL) {
        iRet = spi_setup(&spi_master->spi);
    }
    else {
        printf("spi_flash_register_master error:%d\r\n",iRet);
    }

    return iRet;
}

static int spi_master_test_loopback(uint32_t len)
{
    uint32_t i = 0;
    uint8_t recv[SPI_TEST_BUF_LEN] = {0};
    int ret = 0;
    unsigned long count = 0;

    for(i = 0; i < len; i++)
    {
        spi_test_buf[i] = spi_test_rand();
    }

    while(1)
    {
        count++;
        printf("test %d times!  ", count);
        printf("SEND:\n");
        print_buffer(0, spi_test_buf, 1, 1024, 16);
        if((ret = spi_write(&g_spi_master_test.spi, spi_test_buf, len)) != 0)
        {
            printf("spi_write faild! %d\r\n", ret);
            return -1;
        }
        memset(recv, 0, len);
        mdelay(500);
        if((ret = spi_read(&g_spi_master_test.spi, recv, len)) != 0)
        {
            printf("spi_read faild! %d\r\n", ret);
            return -2;
        }
        printf("RECV:\n");
        print_buffer(0, recv, 1, 1024, 16);
        mdelay(500);
    }
    return 0;
}


int HookProcessInit(void)
{
    device_list_init();
    spi_master_v3_probe();
    printf(LOG_TAG "hook init\n");

    if (g_spi_test_master_init_flag == 0) {
        if (spi_master_test_init(&g_spi_master_test) == 0) {
            g_spi_test_master_init_flag = 1;
        }
    }
    spi_master_test_loopback(1024);
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    return 0;
}



int HookProcessTick(void)
{
    return 0;
}


