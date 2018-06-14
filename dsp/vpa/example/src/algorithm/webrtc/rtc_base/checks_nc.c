/* Algorithm implement                                                                                                                                                 
 * Copyright (C) 1991-2018 Nationalchip Co., Ltd                                                               
 *                                                                                                             
 * checks_nc.c                                                                              
 *                                                                                                             
*/  


#include "webrtc/rtc_base/checks.h"
#include <base/base_printf.h> 

// Function to call from the C version of the RTC_CHECK and RTC_DCHECK macros.
void rtc_FatalMessage(const char* file, int line, const char* msg) {
  printf("file:%s, line:%d, msg:%s", file, line, msg);
}
