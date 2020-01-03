#!/bin/bash
#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# merge_bk3266_image.sh - Merge bk3266 and gx8008 images
#

[ $# -eq 3 ] || {
    echo "SYNTAX: $0 <BK3266_flash_image version> <BK3266_flash_image_crc.bin> <vsp.bin>"
    exit 1
}

filesize(){
    stat -c %s $1 | tr -d '\n'
}

BK3266_FIRMWARE_SIZE=1048576
VSP_BIN_MIN_SIZE=2097152
BK3266_FIRMWARE="./.fw.bin"
BK3266_FIRMWARE_IMAGEINFO="./.fw_imageinfo.bin"
TOOLS_MKIMAGEINFO="../tools/imageinfo/mkimageinfo"
BK3266_IMAGE_VERSION="$1"
BK3266_BIN="$2"
VSP_BIN="$3"
VSP_MERGE_BIN="./vsp_merge.bin"

VSP_BIN_SIZE=$(filesize $VSP_BIN)
BK3266_BIN_SIZE=$(filesize $BK3266_BIN)
BK3266_FIRMWARE_IMAGEINFO_OFFSET=$((($VSP_BIN_SIZE)/2-65536-512))
BK3266_FIRMWARE_OFFSET=$((($VSP_BIN_SIZE)/2-65536))
DD_COUNT=$((($BK3266_FIRMWARE_SIZE)/1024))

if [ $VSP_BIN_SIZE -lt $(($VSP_BIN_MIN_SIZE)) ]; then
    echo "$VSP_BIN too small"
    exit -1
fi

if [ $BK3266_BIN_SIZE -gt $(($BK3266_FIRMWARE_SIZE)) ]; then
    echo "$BK3266_BIN too large"
    exit -1
fi

if [ ! -f "$TOOLS_MKIMAGEINFO" ];then
    echo "$TOOLS_MKIMAGEINFO does not exist"
    exit -1
fi

# Generate BK3266 upgrade firmware
if [ -f "$BK3266_FIRMWARE" ];then
    rm -f $BK3266_FIRMWARE
fi
tr '\000' '\377' < /dev/zero | dd of="$BK3266_FIRMWARE" bs=1024 count=$DD_COUNT
dd if="$BK3266_BIN" of="$BK3266_FIRMWARE" bs=1 seek=0 conv=notrunc

# Generate BK3266 upgrade firmware imageinfo
$TOOLS_MKIMAGEINFO -S $BK3266_IMAGE_VERSION -f $BK3266_FIRMWARE -o $BK3266_FIRMWARE_IMAGEINFO

# Merge BK3266 upgrade firmware & imageinfo to vsp.bin
cp -f $VSP_BIN $VSP_MERGE_BIN
dd if="$BK3266_FIRMWARE_IMAGEINFO" of="$VSP_MERGE_BIN" bs=1 seek="$BK3266_FIRMWARE_IMAGEINFO_OFFSET" conv=notrunc
dd if="$BK3266_FIRMWARE" of="$VSP_MERGE_BIN" bs=1 seek="$BK3266_FIRMWARE_OFFSET" conv=notrunc
rm -f $BK3266_FIRMWARE $BK3266_FIRMWARE_IMAGEINFO
