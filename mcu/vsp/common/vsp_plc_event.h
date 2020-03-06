/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_plc_event.h:
 */
#ifndef __VSP_PLC_EVENT_H__
#define __VSP_PLC_EVENT_H__

typedef struct {
    unsigned int event_id;
    unsigned int ctx_index;
} PLC_EVENT;

// Private Event ID [1~99] for PLC
#define VSP_WAKE_UP_EVENT_ID          (90)
#define ESR_GOODBYE_EVENT_ID          (99)  // It defined in the plc_json
#define DSP_PROCESS_DONE_EVENT_ID     (98)  // Used to notify board to send wav to bluetooth
#define AUDIO_IN_RECORD_DONE_EVENT_ID (97)

typedef enum {
    PST_SWITCH_VPA_MODE = 1,
} PLC_STATUS_TYPE;

typedef struct {
    enum {
        PLC_STATUS_VPA_ACTIVE,
        PLC_STATUS_VPA_TALKING,
        PLC_STATUS_VPA_BYPASS,
        PLC_STATUS_VPA_IDLE
    } vpa_mode;
} PLC_STATUS;


int VspInitializePlcEvent(void);
int VspTriggerPlcEvent(PLC_EVENT plc_event);
void VspPlcEventTick(void);
int VspGetPlcStatus(PLC_STATUS_TYPE status_type, PLC_STATUS *plc_status_data);
int VspSetPlcStatus(PLC_STATUS_TYPE status_type, PLC_STATUS *plc_status_data);

#endif /* __VSP_PLC_EVENT_H__ */
