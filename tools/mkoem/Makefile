#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: MKOEM Makefile
#
#=================================================================================#

cc = gcc
deps = $(shell find . -name "*.h")
src =  $(shell find . -name "*.c")
obj = $(src:%.c=%.o)

%.o: %.c $(deps)
	$(cc) -c $< -o $@

mkoem: $(obj)
	$(cc) $(obj) -o $@

clean:
	@rm -rf $(obj) mkoem
