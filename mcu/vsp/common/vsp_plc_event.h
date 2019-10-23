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
    PGS_TALKING,
} PLC_GET_STATUS;

typedef struct {
    int value;
} PLC_STATUS_TALKING;

typedef struct {
    union {
        PLC_STATUS_TALKING talking;
    };
} PLC_STATUS_RESULT;

int VspInitializePlcEvent(void);
int VspTriggerPlcEvent(PLC_EVENT plc_event);
void VspPlcEventTick(void);
int VspGetPlcStatus(PLC_GET_STATUS get_status, PLC_STATUS_RESULT *plc_status_result);

#endif /* __VSP_PLC_EVENT_H__ */
