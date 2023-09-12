#
# Voice Signal Preprocess
# Copyright (C) 2001-2023 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# Makefile: Algorithm Source Code
#
#=================================================================================#
alg_objs    += $(SRC_DIR)/src/usr_alg/usr_alg.o

# Create Library for usr_alg/*.c
build:$(SRC_DIR)/lib/libusr_alg.a
vpa/example_lib/lib/libusr_alg.a:$(alg_objs)
	@echo [$(notdir $(AR)) archiving $@]
	@$(AR) $(ARFLAGS) $@ $^