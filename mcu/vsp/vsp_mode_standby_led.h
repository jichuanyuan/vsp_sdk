#define LED_HOLD_DURATION 50
#define LED_SETUP_DURATION 0
#define LED_FRAME_DURATION (LED_SETUP_DURATION << 16) | (LED_HOLD_DURATION & 0xFFFF)

static const unsigned int vsp_wake_led_buffer[] = {
    LED_FRAME_DURATION,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,0xff2a172a,
};


