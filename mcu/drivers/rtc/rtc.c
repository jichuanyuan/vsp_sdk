#include <common.h>
#include <irq.h>
#include <driver/rtc.h>
#include "rtc.h"


unsigned char bcd2bin(unsigned char bcd)
{
	return ((bcd >> 4)*10 + (bcd & 0x0F));
}

unsigned char bin2bcd(unsigned val)
{
    return ((val / 10) << 4) + val % 10;
}

int bin4bcd(int val)
{
	int tmp[4];
	tmp[0] = (val / 1000 ) << 12;
	tmp[1] = (val % 1000 / 100) <<  8;
	tmp[2] = (val % 100 / 10) << 4;
	tmp[3] = val % 10;
    return tmp[0] + tmp[1] + tmp[2] + tmp[3];
}

int bcd4bin(int val)
{
	u8 tmp[4];
	tmp[0] = (val & 0xf000) >> 12;
	tmp[1] = (val & 0x0f00) >> 8;
	tmp[2] = (val & 0x00f0) >> 4;
	tmp[3] = val & 0x000f;
    return tmp[0] * 1000 + tmp[1] * 100 + tmp[2] * 10 + tmp[3];
}

void RtcTimePrint(RtcDateTime_t DateTime)
{
	printf("%d %d.%d %d %d:%d:%d\n", DateTime.TmYear, DateTime.TmMonth, DateTime.TmDay, DateTime.TmWeek,
			DateTime.TmHour, DateTime.TmMin, DateTime.TmSec);
}

static int rtc_time_read(RtcDateTime_t *DateTime)
{
	DateTime->TmUs        = (*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_US)) * 10;
	DateTime->TmMs        =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_MS);
	DateTime->TmSec       =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_SEC);
	DateTime->TmMin       =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_MIN);
	DateTime->TmHour      =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_HOUR);
	DateTime->TmWeek      =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_WEEK);
	DateTime->TmDay       =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_DATE);
	DateTime->TmMonth     =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_MON);
	DateTime->TmYear      =  *(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_YEAR);

	return 0;
}

void rtc_start(unsigned int Clock)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_DIV) = Clock;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_SNAP_MODE) = 0x1;

	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_INTC) |= LEO_RTC_TICK_INTC;

	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_INTC) |= LEO_ALM1_INTC;

	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_INTC) |= LEO_ALM2_INTC;
}

void RtcTimeStart(void)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_CON) |= LEO_RTC_RTC_EN;
}

void RtcTimeStop(void)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_CON) &= ~LEO_RTC_RTC_EN;
}

void rtc_time_write(RtcDateTime_t *DateTime)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_US)   = ((DateTime->TmUs) / 10);
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_MS)   = DateTime->TmMs;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_SEC)  = DateTime->TmSec;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_MIN)  = DateTime->TmMin;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_HOUR) = DateTime->TmHour;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_WEEK) = DateTime->TmWeek;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_DATE) = DateTime->TmDay;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_MON)  = DateTime->TmMonth;
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_YEAR) = DateTime->TmYear;

}



static int bcd_time_to_date(RtcDateTime_t *DateTime)
{
	DateTime->TmUs    = bcd4bin(DateTime->TmUs);
	DateTime->TmMs    = bcd4bin(DateTime->TmMs);
	DateTime->TmSec   = bcd2bin(DateTime->TmSec);
	DateTime->TmMin   = bcd2bin(DateTime->TmMin);
	DateTime->TmHour  = bcd2bin(DateTime->TmHour);
	DateTime->TmWeek  = bcd2bin(DateTime->TmWeek);
	DateTime->TmDay   = bcd2bin(DateTime->TmDay);
	DateTime->TmMonth = bcd2bin(DateTime->TmMonth);
	DateTime->TmYear  = bcd4bin(DateTime->TmYear);
	return 0;
}

static int date_to_bcd_time(RtcDateTime_t *DateTime)
{
	DateTime->TmUs    = bin4bcd(DateTime->TmUs);
	DateTime->TmMs    = bin4bcd(DateTime->TmMs);
	DateTime->TmSec   = bin2bcd(DateTime->TmSec);
	DateTime->TmMin   = bin2bcd(DateTime->TmMin);
	DateTime->TmHour  = bin2bcd(DateTime->TmHour);
	DateTime->TmWeek  = bin2bcd(DateTime->TmWeek);
	DateTime->TmDay   = bin2bcd(DateTime->TmDay);
	DateTime->TmMonth = bin2bcd(DateTime->TmMonth);
	DateTime->TmYear  = bin4bcd(DateTime->TmYear);

	return 0;
}


void RtcTickStart(void)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_CON) |= LEO_RTC_TICK_EN;
}

void RtcTickStop(void)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_CON) &= ~LEO_RTC_TICK_EN;
}

void RtcTickSet(unsigned long time_duration)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_TICK_SET) = (time_duration / 10);
}

void RtcTickGet(unsigned long *time_duration)
{
	*time_duration = (*(volatile unsigned int*)(REG_BASE_RTC + LEO_TICK_SET)) * 10;
}

void RtcAlmStart(void)
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_CON) |= LEO_RTC_ALM1_EN;
}

void RtcAlmStop()
{
	*(volatile unsigned int*)(REG_BASE_RTC + LEO_RTC_CON) |= ~LEO_RTC_ALM1_EN;
}

void RtcAlmMask(RtcAlmMask_t *Mask)
{
	unsigned int alarm_addr[] = {(REG_BASE_RTC + LEO_ALM1_OFF), (REG_BASE_RTC + LEO_ALM2_OFF)};

	int Alarm = 0;
	unsigned int value = *(volatile unsigned int*)alarm_addr[Alarm];
	RtcAlmStart();

	if (Mask->AlarmMaskYear)  value |= (1 << 8); else value &= ~(1 << 8);
	if (Mask->AlarmMaskMonth) value |= (1 << 7); else value &= ~(1 << 7);
	if (Mask->AlarmMaskDay)   value |= (1 << 6); else value &= ~(1 << 6);
	if (Mask->AlarmMaskWeek)  value |= (1 << 5); else value &= ~(1 << 5);
	if (Mask->AlarmMaskHour)  value |= (1 << 4); else value &= ~(1 << 4);
	if (Mask->AlarmMaskMin)   value |= (1 << 3); else value &= ~(1 << 3);
	if (Mask->AlarmMaskSec)   value |= (1 << 2); else value &= ~(1 << 2);
	if (Mask->AlarmMaskMs)    value |= (1 << 1); else value &= ~(1 << 1);
	if (Mask->AlarmMaskUs)    value |= (1 << 0); else value &= ~(1 << 0);
	*(volatile unsigned int*)alarm_addr[Alarm] = value;
}

void rtc_alarm_write(RtcDateTime_t *DateTime)
{
	unsigned int alarm_addr[] = {(REG_BASE_RTC + LEO_ALM1_OFF), (REG_BASE_RTC + LEO_ALM2_OFF)};
	int Alarm = 0;

	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_US)   = ((DateTime->TmUs) / 10);
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_MS)   = DateTime->TmMs;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_SEC)  = DateTime->TmSec;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_MIN)  = DateTime->TmMin;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_HOUR) = DateTime->TmHour;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_WEEK) = DateTime->TmWeek;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_DATE) = DateTime->TmDay;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_MON)  = DateTime->TmMonth;
	*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_YEAR) = DateTime->TmYear;
}

void rtc_alarm_read(RtcDateTime_t *DateTime)
{
	unsigned int alarm_addr[] = {(REG_BASE_RTC + LEO_ALM1_OFF), (REG_BASE_RTC + LEO_ALM2_OFF)};
	int Alarm = 0;

	DateTime->TmUs    = (*(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_US)) * 10;
	DateTime->TmMs    = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_MS);
	DateTime->TmSec   = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_SEC);
	DateTime->TmMin   = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_MIN);
	DateTime->TmHour  = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_HOUR);
	DateTime->TmWeek  = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_WEEK);
	DateTime->TmDay   = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_DATE);
	DateTime->TmMonth = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_MON);
	DateTime->TmYear  = *(volatile unsigned int*)(alarm_addr[Alarm] + LEO_ALM_YEAR);
}

int RtcTimeGet(RtcDateTime_t *DateTime)
{
	rtc_time_read(DateTime);
	bcd_time_to_date(DateTime);
	return 0;
}

int RtcTimeSet(RtcDateTime_t *DateTime)
{
	RtcTimeStop();
	date_to_bcd_time(DateTime);
	rtc_time_write(DateTime);
	RtcTimeStart();
	return 0;
}

int RtcAlmGet(RtcDateTime_t *DateTime)
{
	rtc_alarm_read(DateTime);
	bcd_time_to_date(DateTime);
	return 0;
}

int RtcAlmSet(RtcDateTime_t *DateTime)
{
	RtcAlmStart();
	date_to_bcd_time(DateTime);
	rtc_alarm_write(DateTime);
	return 0;
}

void RtcInit(void)
{
	RtcDateTime_t     DateTime;
	rtc_start(RTC_CLOCK);

	RtcTimeStop();
	DateTime.TmYear  = 0x0;
	DateTime.TmMonth = 0x0;
	DateTime.TmWeek  = 0x0;
	DateTime.TmDay   = 0x0;
	DateTime.TmHour  = 0x0;
	DateTime.TmMin   = 0x0;
	DateTime.TmSec   = 0x0;
	DateTime.TmMs    = 0x0;
	DateTime.TmUs    = 0x0;
	rtc_time_write(&DateTime);
	RtcTimeStart();
}

