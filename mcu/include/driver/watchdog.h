/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * watchdog.h: watchdog Driver HAL
 *
 */
#ifndef __WATCHDOG_H__
#define __WATCHDOG_H__

void WatchdogInit(int timeout_ms);
void WatchdogPing(void);
void WatchdogDone(void);

#endif  /* __WATCHDOG_H__ */
