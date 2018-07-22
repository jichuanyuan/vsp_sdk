#!/bin/bash

BOOTXCMD="$BOOTXCMD download 0x000000 ../../output/mcu_nand.bin;"
#BOOTXCMD="$BOOTXCMD download 0x200000 ../../output/mcu_main.bin;"
#BOOTXCMD="$BOOTXCMD download 0x100000 ../../output/dsp.bin;"
BOOTXCMD="$BOOTXCMD reboot;"

echo $BOOTXCMD
./bootx -m leo -t u -c $BOOTXCMD

