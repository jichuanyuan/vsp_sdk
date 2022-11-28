/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_hook_null.c
 *
 */

#include "vsp_hook.h"
#include <autoconf.h>
#include <driver/delay.h>
#include "driver/misc.h"
#include <vsp_context.h>
#include "../vsp_buffer.h"
#include <driver/led_is31fl3236a.h>

#define LOG_TAG "[HOOK]"

#define LED_NUM 12
LED_PIXEL led_pixel;
static struct {
    LED_COLOR     led_color[LED_NUM];
    LED_LIGHT     led_light[LED_NUM];
    unsigned char phy_index[LED_NUM];
} s_led_info;

//=================================================================================================
int DoaLedInit(void)
{
    LedIS31FL3236AInit(0, 0x3c);

    memset(&s_led_info, 0, sizeof(s_led_info));
    for (int i = 0; i < LED_NUM; i++) {
        s_led_info.phy_index[i] = LED_NUM - i - 1;
        LedIS31FL3236ASetSwitch(i, LED_SWITCH_ON);
    }
    return 0;
}

int DoaLedSetPixel(unsigned int index, LED_PIXEL pixel)
{
    s_led_info.led_color[s_led_info.phy_index[index]].r = pixel.bits.r;
    s_led_info.led_color[s_led_info.phy_index[index]].g = pixel.bits.g;
    s_led_info.led_color[s_led_info.phy_index[index]].b = pixel.bits.b;
    s_led_info.led_light[s_led_info.phy_index[index]] = (pixel.bits.a >> 5) & 0x6;
    return 0;
}

int DoaLedFlush(void)
{
    LedIS31FL3236ASetColors(0, LED_NUM, s_led_info.led_color);
    LedIS31FL3236ASetLights(0, LED_NUM, s_led_info.led_light);
    return 0;
}

int DoaLedDone(void)
{
    for (int i = 0; i < LED_NUM; i++)
        LedIS31FL3236ASetSwitch(i, LED_SWITCH_OFF);
    return 0;
}




// Hook Event Process
void led_close(void)
{
    led_pixel.value = 0x0;
    for (int i = 0; i < 12; i++)
    {
        DoaLedSetPixel(i, led_pixel);
    }
    DoaLedFlush();
}

// =======================================================================
// =======================================================================

int HookProcessInit(void)
{
    DoaLedInit();
    return 0;
}

int HookEventResponse(PLC_EVENT plc_event)
{
    static int last_state = -1;
    static int curr_state = -1;

    VSP_CONTEXT *ctx_addr;
    unsigned int ctx_size;
    unsigned context_index = plc_event.ctx_index;

    VspGetSRAMContext(context_index, &ctx_addr, &ctx_size);
    VSP_CONTEXT_HEADER *ctx_header = VspGetSRAMContextHeader();

    int doa = (ctx_addr->direction+15)%360;

    if (curr_state != last_state)
    {
        led_close();
        last_state = curr_state;
    }
    led_pixel.value = 0xff00ff00;
    switch (doa)
    {
    case 0 ... 30:DoaLedSetPixel(6, led_pixel);curr_state = 6;
        break;
    case 31 ... 60:DoaLedSetPixel(5, led_pixel);curr_state = 5;
        break;
    case 61 ... 90:DoaLedSetPixel(4, led_pixel);curr_state = 4;
        break;
    case 91 ... 120:DoaLedSetPixel(3, led_pixel);curr_state = 3;
        break;
    case 121 ... 150:DoaLedSetPixel(2, led_pixel);curr_state = 2;
        break;
    case 151 ... 180:DoaLedSetPixel(1, led_pixel);curr_state = 1;
        break;
    case 181 ... 210:DoaLedSetPixel(0, led_pixel);curr_state = 0;
        break;
    case 211 ... 240:DoaLedSetPixel(11, led_pixel);curr_state = 11;
        break;
    case 241 ... 270:DoaLedSetPixel(10, led_pixel);curr_state = 10;
        break;
    case 271 ... 300:DoaLedSetPixel(9, led_pixel);curr_state = 9;
        break;
    case 301 ... 330:DoaLedSetPixel(8, led_pixel);curr_state = 8;
        break;
    case 331 ... 360:DoaLedSetPixel(7, led_pixel);curr_state = 7;
        break;
    default:
        break;
    }

    DoaLedFlush();



    printf("ctx:%d, doa: %d\n", plc_event.ctx_index, doa);
    return 0;
}

int HookProcessTick(void)
{
    return 0;
}

