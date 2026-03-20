#!/bin/bash

FILE_PATH="../../output/flash_map.json"
addr=$(../../scripts/decode_json.sh $FILE_PATH "dsp.fw" )
dec2hex(){
    printf "0x%x" $1
}
addrx=$(dec2hex $addr)

BOOTXCMD="download 0x0 ../../output/mcu_nor.bin;"
BOOTXCMD="$BOOTXCMD download $addrx ../../output/dsp.fw;"
BOOTXCMD="$BOOTXCMD reboot;"

sudo ./bootx -m leo_mini -t u -c $BOOTXCMD

