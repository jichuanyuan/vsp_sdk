#!/bin/bash
#
# Voice Signal Preprocess
# Copyright (C) 2001-2019 NationalChip Co., Ltd
# ALL RIGHTS RESERVED!
#
# dumpfw.sh - Dump firmware and it's diff package from ota image by chipid.
#    SYNTAX: dumpfw.sh <chipid> <old ota image> <new ota image>
#

[ $# -eq 3 ] || {
	echo ""
	echo "Dump firmware and it's diff package form ota image by chipid."
	echo ""
    echo "   SYNTAX: $0 <chipid> <old ota image> <new ota image>"

    exit 1
}

CHIPID="$1"
OLD_OTA=$2
NEW_OTA="$3"

UNPACK_OTA=./unpackota
HDIFFZ=./hdiffz

check_ota() {
	if [ ! -f $1 ]; then
		echo "$1 does not exist"
		exit -1
	fi

	${UNPACK_OTA} -d -f $1 >/dev/null 2>&1
	if [ $? != 0 ]; then
		echo "$1 file format error"
		exit -1
	fi
}

check_ota $OLD_OTA
check_ota $NEW_OTA

get_fw_version() {
	${UNPACK_OTA} -t $1 -f $2 -V
}

OLD_FW_VERSION=$(get_fw_version $CHIPID $OLD_OTA)
if [ ! ${OLD_FW_VERSION} ] ;then
	echo "${OLD_OTA} does not contain firmware compatible with chipid ${CHIPID}"
	exit -1
fi

NEW_FW_VERSION=$(get_fw_version $CHIPID $NEW_OTA)
if [ ! ${NEW_FW_VERSION} ] ;then
	echo "${NEW_OTA} does not contain firmware that compatible with chipid ${CHIPID}"
	exit -1
fi

version_le() { test "$(echo "$@" | tr " " "\n" | sort -V | head -n 1)" == "$1";  }

if version_le ${NEW_FW_VERSION} ${OLD_FW_VERSION}; then
	echo "new firmware version ${NEW_FW_VERSION} is less than or equal to old firmware version ${OLD_FW_VERSION}"
	exit -1
fi

OLD_FW_BIN=vsp-${OLD_FW_VERSION}.bin
NEW_FW_BIN=vsp-${NEW_FW_VERSION}.bin
DIFF_BIN=vsp-${NEW_FW_VERSION}-${OLD_FW_VERSION}.hpatchz

${UNPACK_OTA} -t ${CHIPID} -f ${OLD_OTA} -o ${OLD_FW_BIN} || exit -1
${UNPACK_OTA} -t ${CHIPID} -f ${NEW_OTA} -o ${NEW_FW_BIN} || exit -1

cmp -s ${OLD_FW_BIN} ${NEW_FW_BIN}
if [ $? == 0 ]; then
	echo ${OLD_FW_BIN} is the same as ${NEW_FW_BIN}
	exit -1
fi

${HDIFFZ} ${OLD_FW_BIN} ${NEW_FW_BIN} ${DIFF_BIN}

