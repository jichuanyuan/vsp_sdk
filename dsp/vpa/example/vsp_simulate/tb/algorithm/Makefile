#
# Voice Signal Preprocess
# Copyright (C) 1991-2017 Nationalchip Co., Ltd
#
# Makefile: source list in tb/algorithm/
#
#=================================================================================#

ALGORITHM_DIR_PRE   = algorithm

# common
algorithm_objs      = $(ALGORITHM_DIR_PRE)/common/algorithm_common.o

# fft
algorithm_objs     += $(ALGORITHM_DIR_PRE)/fft/algorithm_fft.o

# logfbank
algorithm_objs     += $(ALGORITHM_DIR_PRE)/logfbank/algorithm_logfbank.o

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


# webrtc
INCLUDE_DIR        += $(ALGORITHM_DIR_PRE)/
CFLAGS             += -DHIFIF4
algorithm_objs 	   += $(ALGORITHM_DIR_PRE)/webrtc/rtc_base/checks_nc.o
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
# resample
algorithm_objs     += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/resample_48khz.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/resample_by_2_internal.o
algorithm_objs     += $(ALGORITHM_DIR_PRE)/webrtc/common_audio/signal_processing/resample_fractional.o


