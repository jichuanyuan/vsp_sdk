#!/bin/bash
#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# mkfw.sh - Create a firmware which includes mcu and dsp
#

[ $# -eq 5 ] || {
    echo "SYNTAX: $0 <mcu image> <mcu offset> <dsp image> <dsp offset> <outputfile>"
    exit 1
}

filesize(){
    stat -c %s $1 | tr -d '\n'
}

MCU="$1"
MCUOFFSET=$2
DSP="$3"
DSPOFFSET="$4"
OUTPUT="$5"

FW_TOTAL_SIZE=$((1*1024*1024-64*1024)) # 1M-64K
MCUSIZE=$(filesize $MCU)
DSPSIZE=$(filesize $DSP)

if [ $MCUSIZE -gt $(($DSPOFFSET-$MCUOFFSET)) ]; then
    echo "mcu image too large"
    exit -1
fi

if [ $DSPSIZE -gt $(($FW_TOTAL_SIZE-$DSPOFFSET)) ]; then
    echo "dsp image too large"
    exit -1
fi

tr '\000' '\377' < /dev/zero | dd of="$OUTPUT" bs=1024 count=960

dd if="$MCU" of="$OUTPUT" bs=1 seek="$MCUOFFSET" conv=notrunc
dd if="$DSP" of="$OUTPUT" bs=1 seek="$DSPOFFSET" conv=notrunc
