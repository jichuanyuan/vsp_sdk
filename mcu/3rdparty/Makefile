#
# Voice Signal Preprocess
# Copyright (C) 2001-2018 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: drivers/ source list
#
#=================================================================================#

# Amplifers
CCFLAGS       += -DHAVE_CONFIG_H -DFPM_DEFAULT -DNDEBUG
LIBMAD_PRE     = 3rdparty/libmad-0.15.1b
INCLUDE_DIR   += $(LIBMAD_PRE)
3rdparty_objs += $(LIBMAD_PRE)/bit.o
3rdparty_objs += $(LIBMAD_PRE)/decoder.o
3rdparty_objs += $(LIBMAD_PRE)/fixed.o
3rdparty_objs += $(LIBMAD_PRE)/frame.o
3rdparty_objs += $(LIBMAD_PRE)/huffman.o
3rdparty_objs += $(LIBMAD_PRE)/layer12.o
3rdparty_objs += $(LIBMAD_PRE)/layer3.o
#3rdparty_objs += $(LIBMAD_PRE)/minimad.o
3rdparty_objs += $(LIBMAD_PRE)/stream.o
3rdparty_objs += $(LIBMAD_PRE)/synth.o
3rdparty_objs += $(LIBMAD_PRE)/timer.o
3rdparty_objs += $(LIBMAD_PRE)/version.o
#3rdparty_objs += $(LIBMAD_PRE)/test_mad.o

