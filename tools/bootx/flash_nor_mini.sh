#!/bin/bash

BOOTXCMD="download 0x0 ../../output/mcu_nor.bin;"
BOOTXCMD="$BOOTXCMD download 0x100000 ../../output/dsp.fw;"
BOOTXCMD="$BOOTXCMD reboot;"

sudo ./bootx -m leo_mini -t u -c $BOOTXCMD

