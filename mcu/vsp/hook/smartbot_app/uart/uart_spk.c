#include <smartbot_settings.h>
#include "uart_spk.h"

static uint8_t result_data[2] = {0};

static void _uart_spk_send_result_data(SMARTBOT_FRAME *frame)
{
    result_data[0] = frame->data[0];
    result_data[1] = OPERATION_SUCCESS;
    uart_protocol_send(VOICE_CMD_WORD, sizeof(result_data), result_data);
}

int uart_spk_param_cmd(SMARTBOT_FRAME *frame)
{

    return 0;
}

int uart_spk_status_cmd(SMARTBOT_FRAME *frame)
{
    uint8_t status = frame->data[1];
    if (status == 0x00) {
        smartbot_set_spk_status(1);
    } else if (status == 0x02) {
        smartbot_set_spk_status(0);
    }
    _uart_spk_send_result_data(frame);
    return 0;
}

int uart_spk_data_cmd(SMARTBOT_FRAME *frame)
{
    uint8_t status = frame->data[1];
    if (status == 0x00) {
        smartbot_set_spk_status(1);
    } else if (status == 0x01) {
        // todo
    } else if (status == 0x02) {
        smartbot_set_spk_status(0);
    }
    _uart_spk_send_result_data(frame);
    return 0;
}

