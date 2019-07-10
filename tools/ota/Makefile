#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: OTA Makefile
#
#=================================================================================#

PWD=$(shell pwd)
CC = gcc

mkota_src = $(PWD)/mkota.c
mkota_src += $(PWD)/../imageinfo/readimageinfo.c
mkota_src += $(PWD)/../libs/crc32.c

unpackota_src = $(PWD)/unpack_ota.c
unpackota_src += $(PWD)/../libs/crc32.c

mkota:
	$(CC) $(mkota_src) -o $@

unpackota:
	$(CC) $(unpackota_src) -o $@

clean:
	@rm -rf mkota unpackota
