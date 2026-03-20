#ifndef __UART_SPK_H__
#define __UART_SPK_H__

#include <uart_protocol.h>

int uart_spk_param_cmd(SMARTBOT_FRAME *frame);
int uart_spk_status_cmd(SMARTBOT_FRAME *frame);
int uart_spk_data_cmd(SMARTBOT_FRAME *frame);

#endif
