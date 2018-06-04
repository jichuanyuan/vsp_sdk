#include <string.h>

#include "vsp_uac_fifo.h"

int gxfifo_init(struct gxfifo *fifo, void *buffer, unsigned int size)
{
    if(size == 0)
        return -1;

    memset(fifo, 0, sizeof(struct gxfifo));
    fifo->data = buffer;
    fifo->size = size;

    return 0;
}

void gxfifo_free(struct gxfifo *pfifo)
{
    if(pfifo->data)
        memset(pfifo, 0, sizeof(struct gxfifo));
}
#if 1
unsigned int gxfifo_user_get(struct gxfifo *pfifo, void *buf, unsigned int len)
{
    unsigned int todo, size;
    unsigned int split = 0;

    if (pfifo->data) {
        size = gxfifo_len(pfifo);
        todo = len > size  ? size : len;

        split = (pfifo->pread + todo > pfifo->size) ? pfifo->size - pfifo->pread : 0;
        if (split > 0) {
            memcpy(buf, pfifo->data+pfifo->pread, split);

            buf = (void*)((unsigned int)buf + split);
            todo -= split;
            pfifo->pread = 0;
        }
        memcpy(buf, pfifo->data+pfifo->pread, todo);

        pfifo->pread = (pfifo->pread + todo) % pfifo->size;
    } else
        todo = 0;

    return (todo + split);
}

unsigned int gxfifo_user_put(struct gxfifo *pfifo, void *buf, unsigned int len)
{
    unsigned int todo, size;
    unsigned int split = 0;

    if (pfifo->data) {
        size = gxfifo_freelen(pfifo);
        todo = len > size ? size : len;

        split = (pfifo->pwrite + todo > pfifo->size) ? pfifo->size - pfifo->pwrite : 0;
        if (split > 0) {
            memcpy(pfifo->data+pfifo->pwrite, buf, split);

            buf = (void*)((unsigned int)buf + split);
            todo -= split;
            pfifo->pwrite = 0;
        }
        memcpy(pfifo->data+pfifo->pwrite, buf, todo);

        pfifo->pwrite = (pfifo->pwrite + todo) % pfifo->size;
    } else
        todo = 0;

    return (todo + split);
}
#endif
unsigned int gxfifo_len( struct gxfifo *pfifo)
{
    if(pfifo->data) {
        return (pfifo->pwrite - pfifo->pread + pfifo->size) % pfifo->size;
    } else {
        return -1;
    }
}

unsigned int gxfifo_freelen(struct gxfifo *pfifo)
{
    if(pfifo->data) {
        return pfifo->size - gxfifo_len(pfifo) - 1;
    } else {
        return -1;
    }
}

unsigned int gxfifo_produce(struct gxfifo *pfifo, unsigned int len)
{
    if(pfifo->data) {
        pfifo->pwrite = (pfifo->pwrite + len) % pfifo->size;
        return len;
    }

    return -1;
}

unsigned int gxfifo_consume(struct gxfifo *pfifo, unsigned int len)
{
    if(pfifo->data) {
        pfifo->pread = (pfifo->pread + len) % pfifo->size;
        return len;
    }

    return -1;
}

unsigned int gxfifo_rptr(struct gxfifo *pfifo)
{
    if(pfifo->data) {
        return pfifo->pread;
    }

    return 0;
}

unsigned int gxfifo_wptr(struct gxfifo *pfifo)
{
    if(pfifo->data) {
        return pfifo->pwrite;
    }

    return 0;
}

