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

#ifdef CONFIG_DOA_3MIC_DEMO_BOARD_V1_0
    for(int i = 0; i < LED_NUM; i++)
    {
        led_pixel.value = 0xffff0000;
        DoaLedSetPixel(i, led_pixel);
        DoaLedFlush();
        mdelay(50);
        led_close();

        led_pixel.value = 0xff00ff00;
        DoaLedSetPixel(i, led_pixel);
        DoaLedFlush();
        mdelay(50);
        led_close();

        led_pixel.value = 0xff0000ff;
        DoaLedSetPixel(i, led_pixel);
        DoaLedFlush();
        mdelay(50);
        led_close();
    }
#endif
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

#ifdef CONFIG_DOA_3MIC_DEMO_BOARD_V1_0
    int doa = (ctx_addr->direction)%360;
#else
    int doa = (ctx_addr->direction+15)%360;
#endif

    if (curr_state != last_state)
    {
        led_close();
        last_state = curr_state;
    }
    led_pixel.value = 0xff00ff00;
    switch (doa)
    {
#ifdef CONFIG_DOA_3MIC_DEMO_BOARD_V1_0
    case 0 ... 5:led_pixel.value = 0xff0000ff;DoaLedSetPixel(11, led_pixel);curr_state = 0;
        break;
    case 6 ... 15:led_pixel.value = 0xff00ff00;DoaLedSetPixel(11, led_pixel);curr_state = 1;
        break;
    case 16 ... 25:led_pixel.value = 0xffff0000;DoaLedSetPixel(11, led_pixel);curr_state = 2;
        break;
    case 26 ... 35:led_pixel.value = 0xff0000ff;DoaLedSetPixel(10, led_pixel);curr_state = 3;
        break;
    case 36 ... 45:led_pixel.value = 0xff00ff00;DoaLedSetPixel(10, led_pixel);curr_state = 4;
        break;
    case 46 ... 55:led_pixel.value = 0xffff0000;DoaLedSetPixel(10, led_pixel);curr_state = 5;
        break;
    case 56 ... 65:led_pixel.value = 0xff0000ff;DoaLedSetPixel(9, led_pixel);curr_state = 6;
        break;
    case 66 ... 75:led_pixel.value = 0xff00ff00;DoaLedSetPixel(9, led_pixel);curr_state = 7;
        break;
    case 76 ... 85:led_pixel.value = 0xffff0000;DoaLedSetPixel(9, led_pixel);curr_state = 8;
        break;
    case 86 ... 95:led_pixel.value = 0xff0000ff;DoaLedSetPixel(8, led_pixel);curr_state = 9;
        break;
    case 96 ... 105:led_pixel.value = 0xff00ff00;DoaLedSetPixel(8, led_pixel);curr_state = 10;
        break;
    case 106 ... 115:led_pixel.value = 0xffff0000;DoaLedSetPixel(8, led_pixel);curr_state = 11;
        break;
    case 116 ... 125:led_pixel.value = 0xff0000ff;DoaLedSetPixel(7, led_pixel);curr_state = 12;
        break;
    case 126 ... 135:led_pixel.value = 0xff00ff00;DoaLedSetPixel(7, led_pixel);curr_state = 13;
        break;
    case 136 ... 145:led_pixel.value = 0xffff0000;DoaLedSetPixel(7, led_pixel);curr_state = 14;
        break;
    case 146 ... 155:led_pixel.value = 0xff0000ff;DoaLedSetPixel(6, led_pixel);curr_state = 15;
        break;
    case 156 ... 165:led_pixel.value = 0xff00ff00;DoaLedSetPixel(6, led_pixel);curr_state = 16;
        break;
    case 166 ... 175:led_pixel.value = 0xffff0000;DoaLedSetPixel(6, led_pixel);curr_state = 17;
        break;
    case 176 ... 185:led_pixel.value = 0xff0000ff;DoaLedSetPixel(5, led_pixel);curr_state = 18;
        break;
    case 186 ... 195:led_pixel.value = 0xff00ff00;DoaLedSetPixel(5, led_pixel);curr_state = 19;
        break;
    case 196 ... 205:led_pixel.value = 0xffff0000;DoaLedSetPixel(5, led_pixel);curr_state = 20;
        break;
    case 206 ... 215:led_pixel.value = 0xff0000ff;DoaLedSetPixel(4, led_pixel);curr_state = 21;
        break;
    case 216 ... 225:led_pixel.value = 0xff00ff00;DoaLedSetPixel(4, led_pixel);curr_state = 22;
        break;
    case 226 ... 235:led_pixel.value = 0xffff0000;DoaLedSetPixel(4, led_pixel);curr_state = 23;
        break;
    case 236 ... 245:led_pixel.value = 0xff0000ff;DoaLedSetPixel(3, led_pixel);curr_state = 24;
        break;
    case 246 ... 255:led_pixel.value = 0xff00ff00;DoaLedSetPixel(3, led_pixel);curr_state = 25;
        break;
    case 256 ... 265:led_pixel.value = 0xffff0000;DoaLedSetPixel(3, led_pixel);curr_state = 26;
        break;
    case 266 ... 275:led_pixel.value = 0xff0000ff;DoaLedSetPixel(2, led_pixel);curr_state = 27;
        break;
    case 276 ... 285:led_pixel.value = 0xff00ff00;DoaLedSetPixel(2, led_pixel);curr_state = 28;
        break;
    case 286 ... 295:led_pixel.value = 0xffff0000;DoaLedSetPixel(2, led_pixel);curr_state = 29;
        break;
    case 296 ... 305:led_pixel.value = 0xff0000ff;DoaLedSetPixel(1, led_pixel);curr_state = 30;
        break;
    case 306 ... 315:led_pixel.value = 0xff00ff00;DoaLedSetPixel(1, led_pixel);curr_state = 31;
        break;
    case 316 ... 325:led_pixel.value = 0xffff0000;DoaLedSetPixel(1, led_pixel);curr_state = 32;
        break;
    case 326 ... 335:led_pixel.value = 0xff0000ff;DoaLedSetPixel(0, led_pixel);curr_state = 33;
        break;
    case 336 ... 345:led_pixel.value = 0xff00ff00;DoaLedSetPixel(0, led_pixel);curr_state = 34;
        break;
    case 346 ... 355:led_pixel.value = 0xffff0000;DoaLedSetPixel(0, led_pixel);curr_state = 35;
        break;
#else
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
#endif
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

