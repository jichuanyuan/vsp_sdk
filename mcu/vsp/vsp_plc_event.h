/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_plc_event.h:
 */
#ifndef __VSP_PLC_EVENT_H__
#define __VSP_PLC_EVENT_H__

int VspTriggerPlcEvent(unsigned char event_id);
int VspInitializePlcEvent(void);
void VspPlcEventTick(void);

#endif /* __VSP_PLC_EVENT_H__ */
