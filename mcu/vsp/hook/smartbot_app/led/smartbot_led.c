#include <stdio.h>
#include <autoconf.h>

#include <driver/gpio.h>
#include <driver/delay.h>

#include "smartbot_led.h"

#define LOG_TAG "[LED]"

#ifdef CONFIG_BOARD_GX8008_WUKONG_1V0
# define SMARTBOT_LED_PORT_R             5
# define SMARTBOT_LED_PORT_G             6
# define SMARTBOT_LED_PORT_B             7
# define SMARTBOT_LED_BRIGHT_LEVEL    GPIO_LEVEL_LOW
#endif
#ifdef CONFIG_BOARD_GX8008C_WUKONG_PRIME_1_4V
# define SMARTBOT_LED_PORT_R             15
# define SMARTBOT_LED_PORT_G             16
# define SMARTBOT_LED_PORT_B             17
# define SMARTBOT_LED_BRIGHT_LEVEL    GPIO_LEVEL_LOW
#endif

int smartbot_led_init(void)
{
#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_LED
    printf(LOG_TAG "led init\n");
    GpioSetDirection(SMARTBOT_LED_PORT_R, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(SMARTBOT_LED_PORT_G, GPIO_DIRECTION_OUTPUT);
    GpioSetDirection(SMARTBOT_LED_PORT_B, GPIO_DIRECTION_OUTPUT);
    GpioSetLevel(SMARTBOT_LED_PORT_R, !SMARTBOT_LED_BRIGHT_LEVEL);
    GpioSetLevel(SMARTBOT_LED_PORT_G, !SMARTBOT_LED_BRIGHT_LEVEL);
    GpioSetLevel(SMARTBOT_LED_PORT_B, !SMARTBOT_LED_BRIGHT_LEVEL);
#endif
    return 0;
}

int smartbot_led_response(PLC_EVENT *app_event)
{
#ifdef CONFIG_SMARTBOT_APP_FUNC_ENABLE_LED
    unsigned int event_id = app_event->event_id;
    // printf(LOG_TAG "event_id: %d\n", event_id);

    if (event_id >= 100) {
        GpioSetLevel(SMARTBOT_LED_PORT_R, SMARTBOT_LED_BRIGHT_LEVEL);
        GpioSetLevel(SMARTBOT_LED_PORT_G, SMARTBOT_LED_BRIGHT_LEVEL);
        GpioSetLevel(SMARTBOT_LED_PORT_B, SMARTBOT_LED_BRIGHT_LEVEL);
        mdelay(100);
        GpioSetLevel(SMARTBOT_LED_PORT_R, !SMARTBOT_LED_BRIGHT_LEVEL);
        GpioSetLevel(SMARTBOT_LED_PORT_G, !SMARTBOT_LED_BRIGHT_LEVEL);
        GpioSetLevel(SMARTBOT_LED_PORT_B, !SMARTBOT_LED_BRIGHT_LEVEL);
    }
#endif
    return 0;
}
