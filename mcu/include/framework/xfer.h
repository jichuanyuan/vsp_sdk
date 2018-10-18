/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * xfer.h: MCU transfer abstract layer
 *
 */

#ifndef __XFER_H__
#define __XFER_H__

enum xfer_medium {
    XFER_MEDIUM_UART = 0,
    XFER_MEDIUM_USB,

    XFER_MEDIUM_MAX,
};

// flags
enum {
    XFER_FLAGS_DEFAULT = 0x00000000,
    XFER_FLAGS_NONLOCK = 0x00000001,
};

struct xfer_ops {
    int (*read)(void *buf, unsigned int count);
    int (*read_noblock)(void *buf, unsigned int count);

    int (*write)(void *buf, unsigned int count);
    int (*write_noblock)(void *buf, unsigned int count);
};


/*
 * XferInit - 传输框架初始化
 *
 * return : 0 on success, -1 on failed
 */
int XferInit (void);

/*
 * XferDone -
 *
 * return : 0 on success, -1 on failed
 */
int XferDone (void);

/*
 * XferOperationRegsiter - 传输媒介注册
 *
 * return : 0 on success, -1 on failed
 */
int XferOperationRegsiter(enum xfer_medium medium, struct xfer_ops *op);

/*
 * XferOperationUnregister - 传输媒介删除
 *
 * return : 0 on success, -1 on failed
 */
int XferOperationUnregister(enum xfer_medium medium);

/*
 * XferOpen - 打开传输通道
 *
 * return : >= 0 on success, -1 on failed
 */
int XferOpen (enum xfer_medium medium, int flags);

/*
 * XferClose - 关闭传输通道
 *
 * return : 0 on success, -1 on failed
 */
int XferClose(int fd);

/*
 * XferRead - 从传输通道中读取数据
 *
 * return : >= 0 on success, -1 on failed
 */
int XferRead (int fd, void *buf, unsigned int count);

/*
 * XferWrite - 往传输通道中写入数据
 *
 * return : >= 0 on success, -1 on failed
 */
int XferWrite(int fd, void *buf, unsigned int count);

#endif
