/* Voice Signal Preprocess
 * Copyright (C) 2001-2023 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * vsp_algorithm.h: Algorithm Link Code
 *
 */

#ifndef __VSP_ALGORITHM_H__
#define __VSP_ALGORITHM_H__

#include <vsp_context.h>

int VspDoExampleInit(VSP_CONTEXT_HEADER *context_header);
int VspDoTxExampleProc(VSP_CONTEXT *context, int *output_index);
int VspDoRxExampleProc(VSP_CONTEXT *context, int *output_index);
int VspDoExampleDone(void);

int VspDoI2sOutput6Channel16kData(VSP_CONTEXT *context);

#endif  /* __VSP_ALGORITHM_H__ */

