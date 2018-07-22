/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_uac_core.c: vsp uac core
 *
 */

#include <autoconf.h>
#include <stdio.h>
#include <string.h>
#include <base_addr.h>

#include <driver/dto.h>
#include <driver/irq.h>
#include <driver/audio_out.h>
#include <driver/delay.h>

#include <driver/vsp_uac_fifo_manager.h>

#define LOG_TAG "[UAC]"

// todo, 将 vsp_mode_uac.c 中的 audio out buff 的大小变为 menuconfig 配置项
#define BUFF_SIZE (9 * 1024)

#define STOP_GATE_US (100 * 1000)
#define LOST_GATE_US (1500)
#define MIN_DTO_DIFF  3
#define START_PKT_NUM   250   // 起始算 dto 要统计的 pkt_num
#define STABLE_PKT_NUM  8000  // 从当前这个 pkt_num 算出来的 dto 开始比较，两次相邻的 dto 相差很小就认为稳定了

// 读指针更新步伐
#define EACH_PKT_SIZE 192
#define JITTER (EACH_PKT_SIZE)
#define WITHIN_JITTER(distance) (distance <= JITTER)
#define MIN_DTO_ADJUST_VALUE 2

#define BUFF_GATE_SIZE (2*EACH_PKT_SIZE + EACH_PKT_SIZE)
#define BUFF_MAX_GATE (BUFF_SIZE - BUFF_GATE_SIZE)
#define BUFF_MIN_GATE (BUFF_GATE_SIZE)

static unsigned int aout_buff_addr;

typedef enum {
	IDLE,
	SPEED_ADJUST,
	SPEED_STABLE,
} uac_status;

static uac_status uac_st = IDLE;
static unsigned char uac_st_changed = 0;

// 从 0 开始统计， 1ms 加 1，49 天后溢出
typedef unsigned int packet_size_t;

// 状态
static unsigned long long start_time, last_time;
static unsigned long long recv_data_size;
static packet_size_t      pkt_num;

// for speed_adjust
static unsigned char do_drop; // 刚开始接收 usb 数据时，速率不稳定，所以就先丢掉刚开始的一端数据不纳入统计
static unsigned int  prev_dto;
static unsigned char stop_recv;
static unsigned char aout_start;
static packet_size_t cur_adjust_pkt_num;

// for speed_stable
static unsigned char stop_happened;
static unsigned long long stable_start_time;
static unsigned int       stable_start_distance;
static unsigned char      stable_do_cal;
#define W_FASTER_THAN_R 0
#define R_FASTER_THAN_W 1
static unsigned char      stable_dir;
static unsigned int       stable_distance;
static unsigned long long stable_paste_time;

// ------------------------------ 基础接口 ------------------------------

#define IRQ_USB_SLAVE_WU  0x29
#define IRQ_USB_SLAVE_USB 0x2a
#define IRQ_USB_SLAVE_DMA 0x2b

static void close_intr(void)
{
	gx_mask_irq(IRQ_USB_SLAVE_USB);
	gx_mask_irq(IRQ_USB_SLAVE_DMA);
	gx_mask_irq(IRQ_USB_SLAVE_WU);

	return ;
}

static void open_intr(void)
{
	gx_unmask_irq(IRQ_USB_SLAVE_USB);
	gx_unmask_irq(IRQ_USB_SLAVE_DMA);
	gx_unmask_irq(IRQ_USB_SLAVE_WU);

	return ;
}

// ------------------------------ buff 管理接口 ------------------------------
static unsigned int w_ptr;

unsigned int get_r_ptr(void)
{
	return AudioOutGetSdcAddr();
}

unsigned int get_w_ptr(void)
{
	return w_ptr;
}

unsigned int set_w_ptr(unsigned int addr)
{
	w_ptr = addr;

	return 0;
}

unsigned int get_wr_distance(void)
{
	unsigned int w, r;

	w = get_w_ptr();
	r = get_r_ptr();

	return w > r ? (w - r) : (w + BUFF_SIZE - r);
}

static void put_in_buff(unsigned int size)
{
	if (stop_recv)
		return ;

	w_ptr += size;
	if (w_ptr >= BUFF_SIZE)
		w_ptr = 0;
}

unsigned int get_next_buff(void)
{
	if (stop_recv)
		return aout_buff_addr;

	return w_ptr + aout_buff_addr;
}

// ------------------------------ buff 拷贝任务 ------------------------------

struct cp_task {
	unsigned char status; // 0 : 空闲, 1：已占用
	unsigned int src_addr;
	unsigned int dst_addr;
	unsigned int len;
};

#define MAX_TASK_NUM 10
static struct cp_task cp_tsk[MAX_TASK_NUM];
static unsigned int first_task;

// 中断中调用
int add_cp_task (unsigned int src_addr, unsigned int dst_addr, unsigned int len)
{
	int start;
	int i;

	for (i = 0, start = first_task; i < MAX_TASK_NUM; i++) {
		if (start + i > MAX_TASK_NUM)
			start = start + i - MAX_TASK_NUM;
		else
			start += i;

		if (cp_tsk[start].status == 1)
			break;

		cp_tsk[start].src_addr = src_addr;
		cp_tsk[start].dst_addr = dst_addr;
		cp_tsk[start].len      = len;
		cp_tsk[start].status   = 1;
	}

	return -1;
}

// 在 task 中调用
int handle_cp_task(void)
{
	int start;
	int i;

	for (i = 0, start = first_task; i < MAX_TASK_NUM; i++) {
		if (start + i > MAX_TASK_NUM)
			start = start + i - MAX_TASK_NUM;
		else
			start += i;

		if (cp_tsk[start].status == 0)
			break;

		memcpy((void *)cp_tsk[start].dst_addr, (void *)cp_tsk[start].src_addr, cp_tsk[start].len);
		close_intr();
		cp_tsk[start].status = 0;
		first_task = start;
		open_intr();
	}

	return 0;
}

int clear_cp_task(void)
{
	int i;

	for (i = 0; i < MAX_TASK_NUM; i++)
		cp_tsk[i].status = 0;

	first_task = 0;

	return 0;
}

// ------------------------------ 中断调试打印 ------------------------------

static unsigned char exist_overlap = 0;
static unsigned char want_print_flag = 0;
static char want_print_str[100];

static void want_print(void)
{
	if (want_print_flag == 1)
		exist_overlap = 1;

	want_print_flag = 1;
}

extern unsigned char uac_config_changed;
extern unsigned char uac_playback_status;
extern unsigned char uac_record_status;

extern unsigned int udc_print;
extern unsigned int record_failed;
extern unsigned long long udc_record_time;

extern unsigned int start_dma_count, end_dma_count;

static void do_print (void)
{
	if (want_print_flag) {
		if (exist_overlap) {
			printf ("[Do print] overlap exist \n");
			exist_overlap = 0;
		}

		printf ("%s\n", want_print_str);
		//memset (want_print_str, 0, sizeof(want_print_str));
		want_print_flag = 0;
	}
}

// ------------------------------ uac 策略 ------------------------------

static unsigned long long get_dto(void)
{
	return DTO_FREQ_FROM_STEP(DtoGetStep(DTO_AUDIO_OUT));
}

static void set_dto(unsigned long long dto)
{
	unsigned long long aout_step, ain_step;

	aout_step = DTO_STEP_FROM_FREQ(dto);
	ain_step  = DTO_STEP_FROM_FREQ((dto * 2));

	DtoSetStep(DTO_AUDIO_OUT, aout_step);
	DtoSetStep(DTO_AUDIO_IN,  ain_step);

	return ;
}

static void uac_st_change(uac_status st)
{
	uac_st = st;
	uac_st_changed = 1;

	printf ("Status Change : %s, Timestamps : %llu\n", \
			st == IDLE ? "IDLE" : (st == SPEED_ADJUST ? "SPEED_ADJUST" : "SPEED_STABLE"),
			get_time_us());
}

static void idle_init(void)
{
	close_intr();
	pkt_num = 0;
	recv_data_size = 0;
	do_drop = 1;
	stop_recv = 1;
	stop_happened = 0;
	open_intr();
}

static void speed_adjust_init(void)
{
	close_intr();
	start_time = last_time;
	pkt_num = 0;
	recv_data_size = 0;
	set_w_ptr(0);
	open_intr();

	prev_dto = 0;
	cur_adjust_pkt_num = 0;

	aout_start = 0;
	AudioOutStop();
}

// reset w and r ptr
static void speed_adjust_simple_init(void)
{
	close_intr();
	set_w_ptr(0);
	open_intr();

	aout_start = 0;
	AudioOutStop();
}

static void speed_stable_init(void)
{
}

static void handle_idle(void)
{
	if (pkt_num > 0)
		uac_st_change(SPEED_ADJUST);

	do_print();
}

static unsigned long long get_samplerate_by_speed(unsigned long long speed, unsigned int bit_width, unsigned int channel_number)
{
    unsigned long long sample = speed / ((bit_width / 8) * channel_number);
    return sample;
}

static unsigned long long get_dto_by_samplerate(unsigned long long sample_rate)
{
    return sample_rate * 256;
}

static void handle_speed_adjust(void)
{
	unsigned long long cur_time, before_time;
	unsigned long long time_e;
	unsigned long long recv_size;
	packet_size_t pkt_number;
	packet_size_t i;

	unsigned long long dto, dto_diff;
	unsigned long long speed, sample_rate;

	unsigned int w, distance;

	if (do_drop) {
#define DROP_TIME_US (500 * 1000)
		cur_time = get_time_us();
		if (cur_time - start_time >= DROP_TIME_US) {
			close_intr();
			pkt_num = 0;
			recv_data_size = 0;
			start_time = last_time;

			stop_happened = 0;
			do_drop = 0;
			stop_recv = 0;
			open_intr();

			printf ("[Adjust] Drop Packet Finshed, Timestamps : %llu\n", start_time);
		}

		return ;
	}

	before_time = last_time;
	cur_time    = get_time_us();

	if (cur_time - before_time > STOP_GATE_US || stop_happened) {
		printf ("[Adjust] stop detected !!  time_now : %llu time_prev : %llu, stop_happened : %d\n", \
				cur_time, before_time, stop_happened);
		uac_st_change(IDLE);
		return ;
	}

	do_print();

	distance = get_wr_distance();
	if (!aout_start) {
		w = get_w_ptr();
		if (w >= (BUFF_SIZE / 2)) {
			AudioOutPlayBuffer(0, BUFF_SIZE);
			aout_start = 1;
			printf ("[Adjust] Aout Start ! distance : %d, Timestamps : %llu\n", distance, get_time_us());
		}
	} else {
		if (distance > BUFF_MAX_GATE || distance < BUFF_MIN_GATE) {
			printf ("[Adjust] Unsafe distance : %d\n", distance);
			speed_adjust_simple_init();
			return ;
		}

		handle_cp_task();

		AudioOutPlayBuffer(0, BUFF_SIZE);
	}

	// calculate dto
#define BIT_WIDTH   16
#define CHANNEL_NUM 2
#define ADJUST_EXTRA_MULTI 1000

	close_intr();
	pkt_number = pkt_num;
	time_e     = last_time;
	recv_size  = recv_data_size;
	open_intr();

	for (i = START_PKT_NUM; ; i <<= 1) {
		if (pkt_number < i)
			break;

		if ((pkt_number >= i) && (pkt_number < (i << 1)) && (cur_adjust_pkt_num < i)) {

#if 0
			speed       = (recv_size * ADJUST_EXTRA_MULTI) / ((time_e - start_time) / 1000000);
#else
			speed       = (recv_size * 1000000 * ADJUST_EXTRA_MULTI) / (time_e - start_time);
#endif
			sample_rate = get_samplerate_by_speed(speed, BIT_WIDTH, CHANNEL_NUM);
			dto         = get_dto_by_samplerate(sample_rate);
			dto        /= ADJUST_EXTRA_MULTI;

			printf ("[Adjust] distance : %d, pkt_num : %d, recv_size : %llu, end_time : %llu, start_time : %llu, speed : %llu, sample : %llu, dto : %llu\n",
					distance, pkt_number, recv_size, time_e, start_time, speed, sample_rate, dto);

			set_dto (dto);

			cur_adjust_pkt_num = i;

			// 当统计到一定量的 pkt_num 且相邻的 dto 比较相近时，才切换状态
			if (cur_adjust_pkt_num >= STABLE_PKT_NUM) {
				dto_diff = dto > prev_dto ? (dto - prev_dto) : (prev_dto - dto);
				prev_dto = dto;

				if (dto_diff <= MIN_DTO_DIFF)
					uac_st_change(SPEED_STABLE);
			}

			break;
		}
	}

	return ;
}

static void handle_speed_stable(void)
{
	unsigned long long cur_time, before_time;
	unsigned long long dto, old_dto;
	unsigned long long speed, sample_rate, diff_dto;
	unsigned int distance;

#if 0
	static unsigned long long time_before;
#endif

	close_intr();
	cur_time = get_time_us();
	before_time = last_time;
	distance = get_wr_distance();
	open_intr();

	if (cur_time - before_time > STOP_GATE_US || stop_happened) {
		printf ("[Stable] time_now : %llu, time_prev : %llu, distance : %d, stop_happened : %d\n",
				cur_time, before_time, distance, stop_happened);
		uac_st_change(IDLE);
		return ;
	}

	// 优先处理任务
	handle_cp_task();
	do_print();

#if 0
	if (!time_before)
		time_before = cur_time;
	if (cur_time - time_before >= 1000*1000) {
		printf ("[Stable] Timestamps : %llu, distance : %d\n", cur_time, distance);
		time_before = cur_time;
	}
#endif

	if (stable_do_cal) {
#define STABLE_EXTRA_MULTI 10000
			old_dto = dto = get_dto();

			speed       = ((unsigned long long)stable_distance * 1000000 * STABLE_EXTRA_MULTI) / stable_paste_time;
			sample_rate = get_samplerate_by_speed(speed, BIT_WIDTH, CHANNEL_NUM);
			diff_dto    = get_dto_by_samplerate(sample_rate);
			diff_dto   /= STABLE_EXTRA_MULTI;

			printf ("[Stable] distance : %d, distance_diff : %d, pastetime : %llu, speed : %llu, sample : %llu, diff_dto : %llu\n",
					distance, stable_distance, stable_paste_time, speed, sample_rate, diff_dto);

			if (stable_dir == W_FASTER_THAN_R)
				dto += diff_dto;
			else
				dto -= diff_dto;

			// 有效数据区大小的控制
			if (distance <= (BUFF_SIZE/2))
				dto -= 1;
			else
				dto += 1;

			set_dto(dto);
			stable_do_cal = 0;
			printf ("[Stable] old dto : %llu new dto : %llu\n", old_dto, dto);
	}

	AudioOutPlayBuffer(0, BUFF_SIZE);

	return ;
}

void uac_core_callback(unsigned int data_size)
{
	static uac_status prev_uac_st = IDLE;
	unsigned long long cur_time, before_time;
	unsigned char lost_pkt = 0;
	unsigned int cur_distance, distance_changed;

	cur_time    = get_time_us();
	before_time = last_time;
	if (last_time) {
		if (cur_time - last_time > STOP_GATE_US)
			stop_happened = 1;
		if (cur_time - last_time > LOST_GATE_US)
			lost_pkt = 1;
	}

	last_time = cur_time;
	pkt_num++;
	recv_data_size += data_size;

	put_in_buff(data_size);

	if (lost_pkt) {
		sprintf (want_print_str, "Lost Packet, before : %llu, now : %llu, diff : %llu\n", before_time, cur_time, cur_time - before_time);
		want_print ();
		// todo, 添加拷贝任务
		//add_cp_task();
	}

	// 处理 SPEED_STABLE 时的调速
	if (uac_st == SPEED_STABLE) {
		cur_distance = get_wr_distance();
		if (prev_uac_st != SPEED_STABLE) {
			stable_start_distance = cur_distance;
			stable_start_time     = last_time;
		}

		distance_changed = cur_distance >= stable_start_distance ? (cur_distance - stable_start_distance) : (stable_start_distance - cur_distance);
		if (cur_distance >= BUFF_MIN_GATE && cur_distance <= BUFF_MAX_GATE) {
			// todo, 其实抖动是小于 EACH_PKT_SIZE 的
			if (distance_changed >= EACH_PKT_SIZE) {
				if (stable_do_cal == 0) {
					stable_paste_time = last_time - stable_start_time;
					stable_distance   = distance_changed;
					stable_dir        = cur_distance > stable_start_distance ? W_FASTER_THAN_R : R_FASTER_THAN_W;
					stable_do_cal     = 1;

					stable_start_distance = cur_distance;
					stable_start_time     = last_time;
				}
			}
		} else {
			sprintf (want_print_str, "Unsafe distance : %d\n", cur_distance);
			want_print ();
			uac_st_change(SPEED_ADJUST);
		}
	}

	prev_uac_st = uac_st;
}

void uac_core_task (void)
{
	static unsigned int prev_time;
	unsigned int cur_time;

	switch (uac_st) {
	case IDLE:
		if (uac_st_changed) {
			idle_init();
			uac_st_changed = 0;
		}

		handle_idle();
		break;
	case SPEED_ADJUST:
		if (uac_st_changed) {
			speed_adjust_init();
			uac_st_changed = 0;
		}

		handle_speed_adjust();
		break;
	case SPEED_STABLE:
		if (uac_st_changed) {
			speed_stable_init();
			uac_st_changed = 0;
		}

		handle_speed_stable();
		break;
	default:
		printf ("%s, No such mode : %d\n", __func__, uac_st);
		break;
	}

	if (uac_config_changed) {
		uac_config_changed = 0;
		printf ("playback : %s, record : %s\n", 
				uac_playback_status == 0 ? "off":"on", uac_record_status == 0 ? "off":"on");
	}

	if (udc_print) {
		printf ("exist send failed, failed count : %u\n", record_failed);
		udc_print = 0;
	}

	cur_time = get_time_ms();
	if (!prev_time)
		prev_time = cur_time;

	if (cur_time - prev_time > 1000) {
#if 0
		printf ("Total : %u, Used : %u, usedinfo : %d\n", \
				AudioBuffTotalLen(0), AudioBuffUsedLen(0), AudioBuffUsedInfo(0));

		printf ("Total : %u, Used : %u, usedinfo : %d, dma_count : %d, failed : %d, udc_time : %llu\n", \
				AudioBuffTotalLen(0), AudioBuffUsedLen(0), AudioBuffUsedInfo(0), end_dma_count, 
				record_failed, udc_record_time);
#endif
		prev_time = cur_time;
	}
}

void uac_core_init(void *aout_buff)
{
	aout_buff_addr = (unsigned int)aout_buff;

	uac_st_change(IDLE);
	return ;
}
//=========================================================================================
