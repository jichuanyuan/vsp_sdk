/* Voice Signal Preprocess
 * Copyright (C) 2001-2019 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * olab_nn.h:
 *
 */

#ifndef __OLAB_NN_H__
#define __OLAB_NN_H__


void OlabNNInit(void);
int OlabNNDone(void);
int OlabNNRun16Bit(short **feats, short **in_state, short **out_state, short **rnn_out, int batch_num);
unsigned int OlabNNSetNnState(short *nn_state);
unsigned int OlabNNGetNnState(short *nn_state);
unsigned int OlabNNGetModelOutDim(void);
unsigned int OlabNNGetModelFeatsDim();
unsigned int OlabNNGetModelStateDim();
unsigned int OlabNNGetFeatsQValue(void);
unsigned int OlabNNGetRnnOutQValue(void);

#endif /* __OLAB_NN_H__ */
