/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_plc_event.h:
 */
#ifndef __VSP_PLC_EVENT_H__
#define __VSP_PLC_EVENT_H__

// Private Event ID [1~99] for PLC
#define ESR_GOODBYE_EVENT_ID          (99)  // It defined in the plc_json
#define DSP_PROCESS_DONE_EVENT_ID     (98)  // Used to notify board to send wav to bluetooth
#define AUDIO_IN_RECORD_DONE_EVENT_ID (97)


int VspTriggerPlcEvent(unsigned char event_id);
int VspInitializePlcEvent(void);
void VspPlcEventTick(void);

#endif /* __VSP_PLC_EVENT_H__ */
