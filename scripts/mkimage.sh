#!/bin/bash
#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# mkimage.sh - Create an image which includes mcu and dsp
#

[ $# -eq 6 ] || {
    echo "SYNTAX: $0 <total image size> <mcu image> <mcu offset> <dsp image> <dsp offset> <outputfile>"
    exit 1
}

filesize(){
    stat -c %s $1 | tr -d '\n'
}

TOTAL_IMAGE_SIZE=$1
MCU="$2"
MCUOFFSET=$3
DSP="$4"
DSPOFFSET=$5
OUTPUT="$6"

IMAGEINFO_SIZE=65536 # 64K
MCU_DSP_SIZE=$(($TOTAL_IMAGE_SIZE-$IMAGEINFO_SIZE)) # TOTAL_IMAGE_SIZE-64K
MCUSIZE=$(filesize $MCU)
DSPSIZE=$(filesize $DSP)
DD_COUNT=$(((MCU_DSP_SIZE)/1024))

if [ $MCUSIZE -gt $(($DSPOFFSET-$MCUOFFSET)) ]; then
    echo "mcu image too large"
    exit -1
fi

if [ $DSPSIZE -gt $(($MCU_DSP_SIZE-$DSPOFFSET)) ]; then
    echo "dsp image too large"
    exit -1
fi

tr '\000' '\377' < /dev/zero | dd of="$OUTPUT" bs=1024 count=$DD_COUNT

dd if="$MCU" of="$OUTPUT" bs=1 seek="$MCUOFFSET" conv=notrunc
dd if="$DSP" of="$OUTPUT" bs=1 seek="$DSPOFFSET" conv=notrunc
