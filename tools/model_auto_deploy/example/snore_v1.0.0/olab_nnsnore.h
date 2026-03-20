#ifndef __OLAB_NN_H__
#define __OLAB_NN_H__

const char *OlabNNSnoreGetKwsVersion(void);
void OlabNNSnoreInit(void);
int OlabNNSnoreDone(void);
int OlabNNSnoreRun16Bit(short **feats, short **in_state, short **out_state, short **rnn_out, int batch_num);
unsigned int OlabNNSnoreSetNnState(short *nn_state);
unsigned int OlabNNSnoreGetNnState(short *nn_state);
unsigned int OlabNNSnoreGetModelOutDim(void);
unsigned int OlabNNSnoreGetModelFeatsDim();
unsigned int OlabNNSnoreGetModelStateDim();
unsigned int OlabNNSnoreGetFeatsQValue(void);
unsigned int OlabNNSnoreGetRnnOutQValue(void);

#endif /* __OLAB_NN_H__ */
