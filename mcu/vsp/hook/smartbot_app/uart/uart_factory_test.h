#ifndef __SMARTBOT_FACTORY_TEST_H__
#define __SMARTBOT_FACTORY_TEST_H__

#include <uart_protocol.h>
#include "../../common/vsp_plc_event.h"

int uart_factory_test_response(PLC_EVENT *app_event);
int uart_factory_test_start(SMARTBOT_FRAME* frame);

#endif // __SMARTBOT_FACTORY_TEST_H__
