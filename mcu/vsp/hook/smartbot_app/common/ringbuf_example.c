#include "ringbuf.h"

#define EXAMPLE1_DATA_SIZE  (100+1)

// 方法1: 使用宏计算所需内存大小
static uint8_t example1_buffer[RING_BUFF_CALC_SIZE(EXAMPLE1_DATA_SIZE)];
static RINGBUFF_T example1_ringbuf = NULL;

void example1_init(void)
{
    int32_t ret;

    // 创建 ringbuf，传入静态内存缓冲区
    ret = ring_buff_create(example1_buffer, EXAMPLE1_DATA_SIZE, OVERFLOW_COVERAGE_TYPE, &example1_ringbuf);
    if (ret != OPRT_OK) {
        printf("Failed to create ringbuf: %d\n", ret);
        return;
    }

    printf("Example1 ringbuf created successfully\n");
}

void example1_usage(void)
{
    uint8_t write_data[200] = {0};
    uint8_t write_data1[100] = {0};

    uint8_t read_data[100] = {0};
    uint32_t written, read;

    // 准备写入数据
    for (int i = 0; i < 200; i++) {
        write_data[i] = i;
    }

    // 写入数据
    written = ring_buff_write(example1_ringbuf, write_data, 100);
    printf("Written %u bytes\n", written);

    // written = ring_buff_write(example1_ringbuf, &write_data[100], 10);
    // printf("Written2 %u bytes\n", written);

    // 读取数据
    read = ring_buff_read(example1_ringbuf, read_data, 50);
    printf("Read %u bytes\n", read);
    for (int i = 0; i < 50; i++) {
        printf("%d ", read_data[i]);
    }
    printf("\n");

    // 读取数据
    read = ring_buff_read(example1_ringbuf, read_data, 50);
    printf("Read %u bytes\n", read);
    for (int i = 0; i < 50; i++) {
        printf("%d ", read_data[i]);
    }
    printf("\n");

    // 查询可用空间
    uint32_t free_size = ring_buff_free_size_get(example1_ringbuf);
    uint32_t used_size = ring_buff_used_size_get(example1_ringbuf);
    printf("Free: %u, Used: %u\n", free_size, used_size);
}

    example1_init();
    example1_usage();
