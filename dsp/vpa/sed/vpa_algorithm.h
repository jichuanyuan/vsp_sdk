/* Voice Signal Preprocess
 * Copyright (C) 2001-2024 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_algorithm.h: Algorithm Link Code
 *
 */

#ifndef __VSP_ALGORITHM_H__
#define __VSP_ALGORITHM_H__

#include <vsp_context.h>

int VpaSedInit(VSP_CONTEXT_HEADER *ctx_header);
int VpaSedProcess(VSP_CONTEXT *context);
int VpaSedResultUpdate(VSP_CONTEXT *context);
int VpaSedModelCallback(unsigned int module_id, unsigned int state, void *private_data);

#endif  /* __VSP_ALGORITHM_H__ */
