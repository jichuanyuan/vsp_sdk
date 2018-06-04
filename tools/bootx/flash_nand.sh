#!/bin/bash

BOOTXCMD="download 0x0 ../../output/mcu_nand.bin;reboot;"
#BOOTXCMD="download 0x100000 ../../output/dsp.bin;"

./bootx -m leo -t u -c $BOOTXCMD

