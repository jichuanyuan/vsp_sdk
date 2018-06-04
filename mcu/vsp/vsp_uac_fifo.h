#ifndef GXAV_FIFO_H
#define GXAV_FIFO_H

struct gxfifo {
    unsigned char   *data;
    unsigned int    size;
    unsigned int    pread;
    unsigned int    pwrite;
};

int gxfifo_init (struct gxfifo *fifo, void *buffer, unsigned int size);
unsigned int gxfifo_user_get(struct gxfifo *fifo, void *buf, unsigned int len);
unsigned int gxfifo_user_put(struct gxfifo *fifo, void *buf, unsigned int len);
unsigned int gxfifo_len     (struct gxfifo *fifo);
unsigned int gxfifo_rptr(struct gxfifo *pfifo);
unsigned int gxfifo_wptr(struct gxfifo *pfifo);
void gxfifo_free  (struct gxfifo *fifo);
unsigned int gxfifo_freelen (struct gxfifo *fifo);
unsigned int gxfifo_produce(struct gxfifo *pfifo, unsigned int len);
unsigned int gxfifo_consume(struct gxfifo *pfifo, unsigned int len);

#endif
