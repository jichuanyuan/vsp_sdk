#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: OEM Makefile
#
#=================================================================================#

PWD=$(shell pwd)
CC = gcc

mkoem_src = $(PWD)/mkoem.c
mkoem_src += $(PWD)/../libs/crc32.c

readoem_src = $(PWD)/readoem.c
readoem_src += $(PWD)/../libs/crc32.c

mkoem:
	$(CC) $(mkoem_src) -o $@

readoem:
	$(CC) $(readoem_src) -DBUILD_BIN -o $@

clean:
	@rm -rf mkoem readoem
