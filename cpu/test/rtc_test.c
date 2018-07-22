/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * rtc_test: Test for VSP RTC Wakeup
 *           This program setup RTC and let CPU enter standby mode.
 *
 */

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <getopt.h>
#include <dirent.h>
#include <string.h>
#include <errno.h>
#include <time.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <sys/time.h>

#include <linux/rtc.h>
#include <vsp_ioctl.h>

#define VSP_DEV_PATH "/dev/"VSP_DEVICE_NAME
#define RTC_DEV_PATH "/dev/rtc0"

//=================================================================================================

static void _MakeRtcTime(struct rtc_time *rtc_time, const time_t time)
{
    struct tm *tm = localtime(&time);
    rtc_time->tm_sec  = tm->tm_sec;
    rtc_time->tm_min  = tm->tm_min;
    rtc_time->tm_hour = tm->tm_hour;
    rtc_time->tm_mday = tm->tm_mday;
    rtc_time->tm_mon  = tm->tm_mon;
    rtc_time->tm_year = tm->tm_year;
    rtc_time->tm_wday = tm->tm_wday;
    rtc_time->tm_yday = tm->tm_yday;
}

static time_t _MakeTimeFromRtcTime(const struct rtc_time *rtc_time)
{
    struct tm tm;
    tm.tm_sec  = rtc_time->tm_sec;
    tm.tm_min  = rtc_time->tm_min;
    tm.tm_hour = rtc_time->tm_hour;
    tm.tm_mday = rtc_time->tm_mday;
    tm.tm_mon  = rtc_time->tm_mon;
    tm.tm_year = rtc_time->tm_year;
    tm.tm_wday = rtc_time->tm_wday;
    tm.tm_yday = rtc_time->tm_yday;
    return mktime(&tm);
}

//=================================================================================================
// Default options
int option_duration = 5;        // Alarm Duration
int option_interval = 5;        // Test Interval
int option_count    = -1;       // Test Count, -1 means infinity

//-------------------------------------------------------------------------------------------------

static const char *option_string = "d:i:c:h?";

int main(int argc, char **argv)
{
    int result;

    // Get option value from command line
    int opt;
    while((opt = getopt(argc, argv, option_string)) != -1)
    {
        switch(opt)
        {
            case 'd':   /* alarm duration */
                option_duration = atoi(optarg);
                break;
            case 'i':   /* loop interval */
                option_interval = atoi(optarg);
                break;
            case 'c':   /* loop count */
                option_count = atoi(optarg);
                break;
            case 'h':   /* Help */
                printf("rtc_test [-d duration][-i interval][-c count][-h]\n");
                return 0;
            case '?':
                if (isprint (optopt))
                    fprintf(stderr, "Unknown option `-%c'.\n", optopt);
                else
                    fprintf(stderr, "Unknown option character `\\x%x'.\n", optopt);
                return 1;
            default:
                abort();
        }
    }

    // Open VSP Device
    int vsp_fd = open(VSP_DEV_PATH, O_RDONLY);
    if (vsp_fd < 0) {
        fprintf(stderr, "Failed to open VSP device with Error %d!\n", vsp_fd);
        return vsp_fd;
    }

    // Get Context size
    VSP_IOC_INFO vsp_info;
    result = ioctl(vsp_fd, VSP_IOC_GET_INFO, &vsp_info);
    if (result) {
        fprintf(stderr, "Failed to get VSP info!\n");
        return result;
    }

    printf("==========================================================\n");
    printf(" Message Version:               %x\n", vsp_info.msg_version);
    printf(" Kernel's IOC Version:          %x\n", vsp_info.ioc_version);
    printf(" Our IOC Version:               %x\n", VSP_IOC_VERSION);
    printf(" Sample Rate:                   %d (Hz)\n", vsp_info.sample_rate);
    printf(" MIC Channel Number:            %d (channels)\n", vsp_info.mic_num);
    printf(" REF Channel Number:            %d (channels)\n", vsp_info.ref_num);
    printf(" OUT Channel Number:            %d (channels)\n", vsp_info.out_num);
    printf(" OUT Interlaced:                %d\n", vsp_info.out_interlaced);
    printf(" Audio Frame Length:            %d (ms)\n", vsp_info.frame_length);
    printf(" Audio Frame Num in Context:    %d (frames)\n", vsp_info.frame_num);
    printf(" Features Dimension:            %d (dims)\n", vsp_info.features_dim);
    printf(" Extra Buffer Size:             %d (bytes)\n", vsp_info.ext_buffer_size);
    printf(" LED Number:                    %d\n", vsp_info.led_num);
    printf("==========================================================\n");

    // Switch Mode to ACTIVE
    VSP_IOC_MODE_TYPE work_mode = VSP_IOC_MODE_ACTIVE;
    result = ioctl(vsp_fd, VSP_IOC_SWITCH_MODE, work_mode);
    if (result) {
        fprintf(stderr, "Failed to switch to ACTIVE mode with Error %d!\n", result);
        return result;
    }

    // Open RTC driver
    int rtc_fd = open(RTC_DEV_PATH, O_RDONLY);
    if (rtc_fd == -1) {
        fprintf(stderr, "Failed to open RTC driver with Error %d!\n", result);
        return result;
    }

    struct rtc_time rtc_time;

    // Set RTC time as current system date
    _MakeRtcTime(&rtc_time, time(NULL));
    result = ioctl(rtc_fd, RTC_SET_TIME, &rtc_time);
    if (result) {
        fprintf(stderr, "Failed to set RTC as localtime with Error %d!\n", result);
        return result;
    }

    // Test Loop
    int loop = 0;
    while (1) {

        printf("Begin Test Run: %d\n", ++loop);

        // Read RTC date time
        result = ioctl(rtc_fd, RTC_RD_TIME, &rtc_time);
        if (result) {
            fprintf(stderr, "Failed to read out RTC time with Error %d!\n", result);
            return result;
        }
        time_t rtc_second = _MakeTimeFromRtcTime(&rtc_time);
        printf("Current RTC Date Time: %s", ctime(&rtc_second));
        time_t sys_second = time(NULL);
        printf("Current SYS Date Time: %s", ctime(&sys_second));

        // Setting Alarm time
        time_t alarm_second = rtc_second + option_duration;
        struct rtc_time alarm_time;
        _MakeRtcTime(&alarm_time, alarm_second);
        result = ioctl(rtc_fd, RTC_ALM_SET, &alarm_time);
        if (result) {
            fprintf(stderr, "Failed to set RTC alarm with Error %d!\n", result);
            return result;
        }
        // Enable alarm interrupts
        result = ioctl(rtc_fd, RTC_AIE_ON, 0);
        if (result) {
            fprintf(stderr, "Failed to enable RTC alarm with Error %d!\n", result);
            return result;
        }
        printf("Setup Alarm Date Time: %s", ctime(&alarm_second));

        // Suspend CPU
        printf("Enter Standby Mode\n");
        usleep(10000);
        result = system("echo \"mem\" > /sys/power/state");
        if (result) {
            fprintf(stderr, "Failed to suspend CPU with Error %d!\n", result);
            return result;
        }

        VSP_IOC_WAKE_UP_REASON wakeup_reason;
        result = ioctl(vsp_fd, VSP_IOC_GET_WAKEUP_REASON, &wakeup_reason);
        if (result) {
            fprintf(stderr, "Failed to get wakeup reason with Error %d!\n", result);
            return result;
        }
        printf("Wakeup Reason: %d\n", wakeup_reason);
        printf("End Test Run: %d\n", loop);
        printf("==========================================================\n");
        if (loop < option_count || option_count == -1)
            sleep(option_interval);
        else
            break;
    }

    return 0;

}
