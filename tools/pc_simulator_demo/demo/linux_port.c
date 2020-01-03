#include "port.h"
#include "message.h"

// linux porting
static int fd = -1;

static bool Config(int speed, int databits, int stopBits, char parity)
{
	//printf("speed = %d\n", speed);
	int speed_arr[] = {B3000000, B2000000, B1000000, B460800, B115200, B57600, B38400, B19200, B9600, B4800, B2400, B1200, B300};
	int name_arr[]  = {3000000, 2000000, 1000000, 460800, 115200,  57600,  38400,  19200,  9600,  4800,  2400,  1200,  300};
	struct termios opt;

	/* waits until all output written to the object referred to by fd has been transmitted */
	tcdrain(fd);

	/* flushes both data received but not read, and data written but not transmitted. */
	tcflush(fd, TCIOFLUSH);

	if (tcgetattr(fd, &opt) != 0) {
		fprintf(stderr, "111Serial config tcgetattr error.\n");
		return false;
	}

	// set speed
	for (int i= 0; i < (int)(sizeof(speed_arr) / sizeof(int)); i++) {
				if  (speed == name_arr[i]) {
					if (cfsetispeed(&opt, speed_arr[i]) != 0)
						fprintf(stderr, "Serial config cfsetispeed error\n");
					if (cfsetospeed(&opt, speed_arr[i]) != 0)
						fprintf(stderr, "Serial config cfsetospeed error\n");
					break;
				}
	}

	opt.c_cflag &= ~CSIZE;
	switch (databits) { /*设置数据位数*/
		case 7:
			opt.c_cflag |= CS7;
			break;
		case 8:
			opt.c_cflag |= CS8;
			break;
		default:
			fprintf(stderr,"Unsupported data size\n");
			return false;
	}
	switch (parity) {
		case 'n':
		case 'N':
					opt.c_cflag &= ~PARENB;           /* Clear parity enable */
					opt.c_iflag &= ~INPCK;            /* Enable parity checking */
					break;
		case 'o':
		case 'O':
					opt.c_cflag |= (PARODD | PARENB); /* 设置为奇效验*/
					opt.c_iflag |= INPCK;             /* Disnable parity checking */
					break;
		case 'e':
		case 'E':
					opt.c_cflag |= PARENB;            /* Enable parity */
					opt.c_cflag &= ~PARODD;           /* 转换为偶效验*/
					opt.c_iflag |= INPCK;             /* Disnable parity checking */
					break;
		case 'S':
		case 's':  /*as no parity*/
					opt.c_cflag &= ~PARENB;
					opt.c_cflag &= ~CSTOPB;break;
		default:
					fprintf(stderr,"Unsupported parity\n");
					return false;
	}

			/* 设置停止位*/
	switch (stopBits) {
		case 1:
					opt.c_cflag &= ~CSTOPB;
					break;
		case 2:
					opt.c_cflag |= CSTOPB;
					break;
		default:
					fprintf(stderr,"Unsupported stop bits\n");
					return false;
	}
			/* Set input parity option */
	if (parity != 'n')
		opt.c_iflag |= INPCK;

	opt.c_cc[VTIME] = 150; /* 设置超时 15 seconds          */
	opt.c_cc[VMIN] = 0;    /* Update the opt and do it NOW */

	opt.c_cflag &= ~CRTSCTS;
	opt.c_lflag &= ~(ICANON | ECHO | ECHOE | ISIG);  /* Input  */
	opt.c_oflag &= ~OPOST;                           /* Output */
	opt.c_iflag &= ~(INLCR | ICRNL | IGNCR | IXON);

	if (tcsetattr(fd, TCSANOW, &opt) != 0) {
		fprintf(stderr, "Serial 222config tcsetattr error.\n");
		return false;
	}

	return true;
}

static int StreamIsEmpty(void)
{
    return 0;
}
 
static int StreamRead(unsigned char *buf, int len)
{
	int real_len = 0;
	while(real_len < len)
		real_len += read(fd, buf+real_len, len - real_len);

    if(real_len != len)
        printf("read error\n");

    return real_len;
   
}
  
static int StreamWrite(const unsigned char *buf, int len)
{
   /*for (int i=0; i<len; i++)
			printf("%02x,", buf[i]);*/
	return write(fd, buf, len);
}

int uart_config(char *com, int baudrate, int databits, int stopbits, char parity)
{
    if (fd >= 0 )
        close(fd);
    fd = -1;
    fd = open(com, O_RDWR | O_NOCTTY);
    Config(baudrate, databits, stopbits, parity);
}

int UartTest(void)
{
	unsigned char c;
	while(1)
	{	
		static unsigned char c[1024] = {0};
		//printf("real read ===== %d\n", StreamRead(c, 1024));
		for (int i=0; i<1024; i++)
			printf("%d = %02x \n", i, c[i]);
	}
}

int sys_init(void)
{
	MessageInit((STREAM_READ)StreamRead, (STREAM_WRITE)StreamWrite, (STREAM_EMPTY)StreamIsEmpty);
	return 0;
}

uint64_t get_time_ms(void)
{
    usleep(1000*10);

    struct timeval tv;
    gettimeofday(&tv,NULL);
    return tv.tv_sec*1000 + tv.tv_usec/1000;
}

static int Read(void *buf, int size)
{
	return read(fd, buf, size);
}

static int Write(const void *buf, int size) 
{
	return write(fd, buf, size);
}

void read_flash(unsigned char* address, char* buffer, int len)
{
    if(address == 0)
    {
        FILE *fp;
        fp=fopen("mcu_nor.bin", "rb");
        int ret = fread(buffer, 1, len, fp);
        printf("mcu_nor len = %d\n", ret);
        fclose(fp);

        FILE *first;
        first=fopen("state1.bin", "w");
        fwrite(buffer, 1, 1024*2, first);
        fclose(first);

        FILE *second;
        second=fopen("state2.bin", "w");
        fwrite(buffer+1024*32, 1, ret-1024*32, second);
        fclose(second);
    }
    else if(address == (unsigned char*)1)
    {
        FILE *fp;
        fp=fopen("dsp.fw", "rb");
        int ret = fread(buffer, 1, len, fp);
        printf("dsp.fw len = %d\n", ret);
        fclose(fp);
    }
    else if(address == (unsigned char*)2)
    {
        FILE *fp;
        fp=fopen("dump.bin", "rb");
        int ret = fread(buffer, 1, len, fp);
        printf("GX8008_4M.bin len = %d\n", ret);
        fclose(fp);
    }
}

void reboot_chip(void)
{
    printf("please reboot chip\n");
}

int uart_read_nonblock(uint8_t *ch, int timeout_ms)
{
    uint64_t start_time, current_time;

    start_time = get_time_ms();
    current_time = start_time;
    while (current_time < start_time + timeout_ms) {
        if (uart_read(ch, 1) == 1){
            //printf("ch = %c\n", *ch);
            return 1;
        }
        else
            current_time = get_time_ms();
    }
    return -1;
}

int uart_read(uint8_t *buf, int len)
{
    return Read(buf, len);
}

int uart_write(const uint8_t *buf, int len)
{
    return Write(buf, len);
}
