#!/bin/bash

source ../../.config

BOOTXCMD="download 0x0 ../../output/mcu_nor.bin;"
BOOTXCMD="$BOOTXCMD download $CONFIG_VSP_UAC_LOAD_DSP_FROM ../../output/dsp.fw;"
BOOTXCMD="$BOOTXCMD reboot;"

./bootx -m leo -t u -c $BOOTXCMD

