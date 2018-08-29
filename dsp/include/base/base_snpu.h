/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * base_snpu.h: Support SNPU run task
 *
 */

#ifndef __BASE_SNPU_H__
#define __BASE_SNPU_H__

typedef short SNPU_FLOAT;

typedef struct {
    int module_id;          // module_id defined by programmer
    void *ops;              // ops_content in model.c
    void *data;             // cpu_content in model.c
    void *input;            // input in model.c
    void *output;           // output in model.c
    void *cmd;              // npu_content in model.c
    void *tmp_mem;          // tmp_content in model.c
} SNPU_TASK;

int SnpuRunTask(SNPU_TASK *task, void *private_data);

#endif /* __BASE_SNPU_H__ */
