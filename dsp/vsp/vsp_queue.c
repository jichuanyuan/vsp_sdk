/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * vsp_queue.c: a Circular Queue using array
 *
 */

#include "vsp_queue.h"

void VspQueueInit(VSP_QUEUE *queue, unsigned int *buffer, int size)
{
    queue->buffer = buffer;
    queue->size = size;
    queue->tail = 0;
    queue->head = 0;
}

int VspQueuePut(VSP_QUEUE *queue, const unsigned int value)
{
    if (((queue->tail + 1) % queue->size) == queue->head)
        return 0;
    
    queue->buffer[queue->tail] = value;
    queue->tail = (queue->tail + 1) % queue->size;
    return 1;
}

int VspQueueGet(VSP_QUEUE *queue, unsigned int *value)
{
    if (queue->head == queue->tail)
        return 0;
    
    *value = queue->buffer[queue->head];
    queue->head = (queue->head + 1) % queue->size;
    return 1;
}

int VspQueueGetCapacity(VSP_QUEUE *queue)
{
    return queue->size - 1;
}

int VspQueueIsEmpty(VSP_QUEUE *queue)
{
    return (queue->head == queue->tail);
}

int VspQueueIsFull(VSP_QUEUE *queue)
{
    return (((queue->tail + 1) % queue->size) == queue->head);
}

#ifdef __VSP_QUEUE_SUPPORT_BUFFER__
int VspQueuePutBuffer(VSP_QUEUE *queue, const unsigned int *buffer, const int size)
{
    if (VspQueueGetFreeSize(queue) < size)
        return 0;
    
    int frontFreeSize = queue->size - queue->tail;
    if (frontFreeSize > size) {
        for (int i = 0; i < size; i++)
            queue->buffer[queue->tail + i] = buffer[i];
        queue->tail += size;
    } else {
        for (int i = 0; i < frontFreeSize; i++)
            queue->buffer[queue->tail + i] = buffer[i];
        for (int i = 0; i < size - frontFreeSize; i++)
            queue->buffer[i] = buffer[frontFreeSize + i];
        queue->tail = size - frontFreeSize;
    }
    return size;
}

int VspQueueGetBuffer(VSP_QUEUE *queue, unsigned int *buffer, int size)
{
    if (VspQueueGetDataSize(queue) < size)
        return 0;
    
    int frontDataSize = queue->size - queue->head;
    if (frontDataSize > size) {
        for (int i = 0; i < size; i++)
            buffer[i] = queue->buffer[queue->head + i];
        queue->head += size;
    } else {
        for (int i = 0; i < frontDataSize; i++)
            buffer[i] = queue->buffer[queue->head + i];
        for (int i = 0; i < size - frontDataSize; i++)
            buffer[frontDataSize + i] = queue->buffer[i];
        queue->head = size - frontDataSize;
    }
    return size;
}

int VspQueuePeekBuffer(VSP_QUEUE *queue, unsigned int *buffer, const int size)
{
    if (VspQueueGetDataSize(queue) < size)
        return 0;
    
    int frontDataSize = queue->size - queue->head;
    if (frontDataSize > size) {
        for (int i = 0; i < size; i++)
            buffer[i] = queue->buffer[queue->head + i];
    } else {
        for (int i = 0; i < frontDataSize; i++)
            buffer[i] = queue->buffer[queue->head + i];
        for (int i = 0; i < size - frontDataSize; i++)
            buffer[frontDataSize + i] = queue->buffer[i];
    }
    return size;
}

int VspQueueGetFreeSize(VSP_QUEUE *queue)
{
    return (queue->head > queue->tail) ? (queue->head - queue->tail - 1)
    : (queue->size - queue->tail + queue->head - 1);
}

int VspQueueGetDataSize(VSP_QUEUE *queue)
{
    return (queue->tail >= queue->head) ? (queue->tail - queue->head)
    : (queue->size - queue->head + queue->tail);
}

#endif
