/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * vsp_queue.h: a Circular Queue using array
 *
 */

#ifndef __VSP_QUEUE_H__
#define __VSP_QUEUE_H__

#define __VSP_QUEUE_SUPPORT_BUFFER__

typedef struct {
    int tail;      // next write index
    int head;      // next read index, if back == front, the queue is empty
    unsigned int *buffer;
    int size;
} VSP_QUEUE;

void VspQueueInit(VSP_QUEUE *queue, unsigned int *buffer, const int size);
int VspQueuePut(VSP_QUEUE *queue, const unsigned int value);
int VspQueueGet(VSP_QUEUE *queue, unsigned int *value);
inline int VspQueueGetCapacity(VSP_QUEUE *queue);
inline int VspQueueIsEmpty(VSP_QUEUE *queue);
inline int VspQueueIsFull(VSP_QUEUE *queue);

#ifdef __VSP_QUEUE_SUPPORT_BUFFER__

int VspQueuePutBuffer(VSP_QUEUE *queue, const unsigned int *buffer, const int size);
int VspQueueGetBuffer(VSP_QUEUE *queue, unsigned int *buffer, const int size);
int VspQueuePeekBuffer(VSP_QUEUE *queue, unsigned int *buffer, const int size);

inline int VspQueueGetFreeSize(VSP_QUEUE *queue);
inline int VspQueueGetDataSize(VSP_QUEUE *queue);

#endif

#endif /* __VSP_QUEUE_H__ */
