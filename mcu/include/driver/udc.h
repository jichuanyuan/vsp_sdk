/* Voice Signal Preprocess
 * Copyright (C) 1991-2017 Nationalchip Co., Ltd
 *
 * udc.h: USB Device Controller Driver API
 *
 */

#ifndef __UDC_H__
#define __UDC_H__

int UdcInit(void);
int UdcDone(void);

// Minimize udc power consumption when UDC is not used
int UdcDisable(void);

#endif /* __UDC_H__ */
