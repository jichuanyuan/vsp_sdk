#ifndef __OLAB_NN_H__
#define __OLAB_NN_H__


void OlabNNVADInit(void);
int OlabNNVADDone(void);
int OlabNNVADRun16Bit(short **feats, short **in_state, short **out_state, short **rnn_out, int batch_num);
unsigned int OlabNNVADSetNnState(short *nn_state);
unsigned int OlabNNVADGetNnState(short *nn_state);
unsigned int OlabNNVADGetModelOutDim(void);
unsigned int OlabNNVADGetModelFeatsDim();
unsigned int OlabNNVADGetModelStateDim();
unsigned int OlabNNVADGetFeatsQValue(void);
unsigned int OlabNNVADGetRnnOutQValue(void);

#endif /* __OLAB_NN_H__ */
