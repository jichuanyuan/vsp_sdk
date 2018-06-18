#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: source list in dsp/vpa/example/src
#
#=================================================================================#

ALGORITHM_DIR_PRE   = vpa/example/src

# Common
INCLUDE_DIR        += $(ALGORITHM_DIR_PRE)/common
algorithm_objs      = $(ALGORITHM_DIR_PRE)/common/algorithm_common.o

# LogFBanks
INCLUDE_DIR        += $(ALGORITHM_DIR_PRE)/logfbank
algorithm_objs     += $(ALGORITHM_DIR_PRE)/logfbank/algorithm_logfbank.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/logfbank/twd512.o

#--------------------------------------------------------------------------------------------------
# libspeexdsp
INCLUDE_DIR        += $(ALGORITHM_DIR_PRE)/speexdsp/include
CFLAGS             += -DHAVE_CONFIG_H
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/buffer.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/mdf.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/fftwrap.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/preprocess.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/filterbank.o

#algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/resample.o
#algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/jitter.o
#algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/scal.o

algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/kiss_fft.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/smallft.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/speexdsp/libspeexdsp/kiss_fftr.o

#--------------------------------------------------------------------------------------------------
# WebRTC
INCLUDE_DIR        += $(ALGORITHM_DIR_PRE)/
CFLAGS             += -DHIFIF4

## VAD
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/vad/webrtc_vad.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/vad/vad_core.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/vad/vad_filterbank.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/vad/vad_gmm.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/vad/vad_sp.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/real_fft.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/division_operations.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/complex_bit_reverse.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/cross_correlation.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/complex_fft.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/downsample_fast.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/vector_scaling_operations.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/get_scaling_square.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/energy.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/min_max_operations.o
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/spl_init.o

algorithm_objs     += $(ALGORITHM_DIR_PRE)/webrtc/rtc_base/checks_nc.o

#--------------------------------------------------------------------------------------------------
# KWS Decoder
INCLUDE_DIR        += $(ALGORITHM_DIR_PRE)/kws/include
algorithm_objs     += $(ALGORITHM_DIR_PRE)/kws/owl_kws.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/kws/owl_kws_model.o

