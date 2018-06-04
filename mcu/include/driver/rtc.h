/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * rtc.h: MCU's RTC Driver
 *
 */

#ifndef __RTC_H__
#define __RTC_H__

typedef struct {
	int year;           // BCD Code
	int month;          // BCD Code
	int day;            // BCD Code
	int week;           // BCD Code
	int hour;           // BCD Code
	int minute;         // BCD Code
	int second;         // BCD Code
	int millisecond;    // DEC Code
	int microsecond;    // DEC Code
} RTC_DATE_TIME;

typedef struct {
	unsigned char year;
	unsigned char month;
	unsigned char day;
	unsigned char week;
	unsigned char hour;
	unsigned char minute;
	unsigned char second;
	unsigned char millisecond;
	unsigned char microsecond;
} RTC_ALARM_MASK;

void RtcInit(void);
void RtcDone(void);

void RtcTickStart(void);
void RtcTickStop(void);
void RtcTickSet(unsigned long time_duration_us);
unsigned long RtcTickGet(void);

void RtcTimeStart(void);
void RtcTimeStop(void);
int  RtcTimeGet(RTC_DATE_TIME *date_time);
int  RtcTimeSet(RTC_DATE_TIME *date_time);

void RtcAlarmStart(void);
void RtcAlarmStop(void);
int  RtcAlarmGet(RTC_DATE_TIME *date_time);
int  RtcAlarmSet(RTC_DATE_TIME *date_time);
void RtcAlarmMask(RTC_ALARM_MASK *alarm_mask);

void RtcTimePrint(RTC_DATE_TIME date_time);

#endif  /* __RTC_H__ */
