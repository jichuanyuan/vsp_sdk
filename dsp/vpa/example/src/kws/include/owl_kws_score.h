/* Voice Signal Preprocess
 * Copyright (C) 2001-2018 NationalChip Co., Ltd
 * ALL RIGHTS RESERVED!
 *
 * kws_decoder.h: KWS related process
 *
 */

#ifndef __OWL_KWS_SCORE_H__
#define __OWL_KWS_SCORE_H__

float OwlKwsScoreKws(float* probs, int T, int alphabet_size, int blank, unsigned char *labels, int labels_length);

#endif /* __KWS_DECODER_H__ */

