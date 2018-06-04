
/* Define to prevent recursive inclusion */
#ifndef __DRI_RTC_H__
#define __DRI_RTC_H__

#define HZ_TO_MHZ	1000000
#define GX_RTC_MIN_TIME 10
#define LEO_RTC_REG(x) (x)
#define RTC_CLOCK	        (SCPU_APB2_CLOCK * GX_RTC_MIN_TIME / HZ_TO_MHZ)

#define REG_BASE_RTC		GXSCPU_REG_BASE_RTC

#define LEO_RTC_RTC_EN		(1 << 0)
#define LEO_RTC_TICK_EN		(1 << 1)
#define LEO_RTC_ALM1_EN		(1 << 3)
#define LEO_RTC_ALM2_EN		(1 << 4)

#define LEO_RTC_TICK_INTC	(1 << 0)
#define LEO_ALM1_INTC		(1 << 2)
#define LEO_ALM2_INTC		(1 << 3)

#define LEO_RTC_CON			LEO_RTC_REG(0x00)
#define LEO_RTC_INTC		LEO_RTC_REG(0x04)
#define LEO_RTC_INTC_STA	LEO_RTC_REG(0x08)
#define LEO_RTC_DIV			LEO_RTC_REG(0x0c)
#define LEO_TICK_SET		LEO_RTC_REG(0x10)
#define LEO_SNAP_MODE		LEO_RTC_REG(0x8c)

#define LEO_RTC_US			LEO_RTC_REG(0x64)
#define LEO_RTC_MS			LEO_RTC_REG(0x68)
#define LEO_RTC_SEC			LEO_RTC_REG(0x6c)
#define LEO_RTC_MIN			LEO_RTC_REG(0x70)
#define LEO_RTC_HOUR		LEO_RTC_REG(0x74)
#define LEO_RTC_WEEK		LEO_RTC_REG(0x78)
#define LEO_RTC_DATE		LEO_RTC_REG(0x7c)
#define LEO_RTC_MON			LEO_RTC_REG(0x80)
#define LEO_RTC_YEAR		LEO_RTC_REG(0x84)

#define LEO_ALM1_OFF		LEO_RTC_REG(0x14)
#define LEO_ALM2_OFF		LEO_RTC_REG(0x3c)

#define LEO_ALM_US			LEO_RTC_REG(0x04)
#define LEO_ALM_MS			LEO_RTC_REG(0x08)
#define LEO_ALM_SEC			LEO_RTC_REG(0x0c)
#define LEO_ALM_MIN			LEO_RTC_REG(0x10)
#define LEO_ALM_HOUR		LEO_RTC_REG(0x14)
#define LEO_ALM_WEEK		LEO_RTC_REG(0x18)
#define LEO_ALM_DATE		LEO_RTC_REG(0x1c)
#define LEO_ALM_MON			LEO_RTC_REG(0x20)
#define LEO_ALM_YEAR		LEO_RTC_REG(0x24)

#endif
