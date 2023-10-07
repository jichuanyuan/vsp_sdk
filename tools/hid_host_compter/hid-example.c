/*
 * Hidraw Userspace Example
 *
 * Copyright (c) 2010 Alan Ott <alan@signal11.us>
 * Copyright (c) 2010 Signal 11 Software
 *
 * The code may be used by anyone for any purpose,
 * and can serve as a starting point for developing
 * applications using hidraw.
 */

/* Linux */
#include <linux/types.h>
#include <linux/input.h>
#include <linux/hidraw.h>

/*
 * Ugly hack to work around failing compilation on systems that don't
 * yet populate new version of hidraw.h to userspace.
 */
#ifndef HIDIOCSFEATURE
#warning Please have your distro update the userspace kernel headers
#define HIDIOCSFEATURE(len)    _IOC(_IOC_WRITE|_IOC_READ, 'H', 0x06, len)
#define HIDIOCGFEATURE(len)    _IOC(_IOC_WRITE|_IOC_READ, 'H', 0x07, len)
#endif

/* Unix */
#include <sys/ioctl.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>

#include <sys/select.h>
#include <sys/time.h>


/* C */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

//#define TEST_READ
//#define TEST_WRITE
#define TEST_WRITE_AND_READ

static int write_func(int fd, unsigned char *data, unsigned int size);

void my_sleep(int ms)
{
    struct timeval delay;
    delay.tv_sec = 0;
    delay.tv_usec = ms * 1000; // 20 ms
    select(0, NULL, NULL, NULL, &delay);
}

#define MAX_PACKET_SIZE 64
int main(int argc, char **argv)
{
    unsigned char buf[MAX_PACKET_SIZE];
    char *device = "/dev/hidraw2";
    int i, ret;
    int fd;

    if (argc > 1)
        device = argv[1];

    /* Open the Device with non-blocking reads. In real life,
       don't use a hard coded path; use libudev instead. */
    fd = open(device, O_RDWR);
    if (fd < 0) {
        perror("Unable to open device");
        return 1;
    }

#ifdef TEST_READ
    while (1) {
        ret = read(fd, buf, sizeof(buf));
        if (ret < 0) {
            perror("read");
            break;
        } else {
            printf("read %d bytes : ", ret);
            for (i = 0; i < ret; i++)
                printf("%c ", buf[i]);
            puts("\n");
        }
    }
#endif

#ifdef TEST_WRITE
    memset(buf, 0x11, sizeof(buf));
    ret = write_func(fd, buf, sizeof(buf));
    if (ret != 0) {
        printf ("write failed, ret : %d\n", ret);
    }
#endif

#ifdef TEST_WRITE_AND_READ
    char *send_str = "hello hid";
    while (1) {
        ret = write_func(fd, send_str, strlen(send_str));
        if (ret != 0) {
            printf ("write failed, ret : %d\n", ret);
            break;
        }

        ret = read(fd, buf, sizeof(buf));
        puts(&buf[1]);
        if (ret != sizeof(buf)) {
            printf ("read failed, ret : %d\n", ret);
            break;
        }

        my_sleep(2000);
    }
#endif

    close(fd);
    return 0;
}

static int write_func(int fd, unsigned char *data, unsigned int size)
{
    unsigned char *buff;
    unsigned int send_len = size + 1;
    int ret;

    if (size == 0)
        return 0;

    buff = (unsigned char *)malloc(send_len);
    if (!buff) {
        printf ("malloc failed, size : %d\n", send_len);
        return -1;
    }

    buff[0] = 0xF2; // will be ignored in hid driver
    memcpy(&buff[1], data, size);

    ret = write(fd, buff, send_len);
    if (ret != send_len) {
        printf ("write failed, except : %d, ret : %d\n", send_len, ret);
        return -1;
    }
    free (buff);

    return 0;
}
