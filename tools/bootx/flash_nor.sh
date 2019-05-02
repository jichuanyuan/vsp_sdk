#!/bin/bash

source ../../.config

BOOTXCMD="download 0x0 ../../output/mcu_nor.bin;"
#OOTXCMD="download 0x0 ../../output/ugreen/mcu_nor.bin;"
#BOOTXCMD="$BOOTXCMD download 0x100000 ../../output/ugreen/dspv2.fw;"
#OOTXCMD="$BOOTXCMD download 0x300000 ../../output/ugreen/output_config_8K.bin;"
#BOOTXCMD="download 0x0 ../../output/mcu_nor_ugreen.bin;"
#BOOTXCMD="download 0x0 ../../output/mcu_nor.bin;"
#BOOTXCMD="$BOOTXCMD download 0x100000 ../../output/dsp_kongtiao.fw;"
#BOOTXCMD="$BOOTXCMD download 0x100000 ../../output/dspv2.fw;"
#BOOTXCMD="$BOOTXCMD download 0x300000 ../../output/output_config_8K.bin;"
BOOTXCMD="$BOOTXCMD reboot;"

./bootx -m leo -t u -c $BOOTXCMD

