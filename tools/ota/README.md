# OTA工具

## MKOTA

### 描述

mkota是一个生成ota升级固件的工具。

### 生成固件格式

|内容         |大小(Byte)|
|-------------|----------|
|MAGIC        |4         |
|CHIPID       |4         |
|FW_VERSION   |4         |
|FW_LENGTH    |4         |
|RESERVE      |16        |
|FW           |FW_LENGTH |
|CRC32        |4         |


* MAGIC
    OTA头，固定为0x47584657 ，也就是“GXFW”。
* CHIPID
    FW固件适配的芯片CHIPID
* FW_VERSION
    FW对应的版本号
* FW_LENGTH
    FW长度
* RESERVE
    保留
* FW
   用于烧录的GX8008完整固件包
* CRC32
    MAGIC+CHIPID+FW_VERSION+FW_LENGTH+RESERVE+FW的CRC32校验值

### 使用方法

使用mkota -h可以查看使用方法

```
mkota -h

Usage: mkota [OPTION]...
make binary fot ota upgrade.

Options:
  -t, --chipid <chipid>            compatible chip id
  -s, --imageinfo-offset <offset>  imageinfo offset in firmwall
  -f, --firmwall <file>            firmwall bin file
  -o, --output <file>              place the output into <file>
  -h, --help                       display this help and exit
  -v, --version                    output version information and exit

```

* -t, --chipid <chipid>
    升级固件适配的芯片chipid, -t 0x17341234 表示固件适配chipid为0x17341234的芯片
* -s, --imageinfo-offset <offset>
    imageinfo分区在完整固件中的偏移地址，默认为1M-64k地址
* -f, --firmwall <file>
    指定用于烧录的固件路径，默认为./vsp.bin
* -o, --output <file>
    指定ota升级文件输出路径，默认为./vsp.ota
* -h, --help
    显示帮助信息
* -v, --version
    显示mkota软件版本号

## UNPACKOTA

### 描述

为兼容不同芯片版本ota升级，需要把不同芯片版本的固件整合成一个固件包．因此云端拿到的固件包格式如下：

|内容         |大小(Byte)|　备注　|
|-------------|----------|--------|
|MAGIC        |4         |        |
|CHIPID       |4         |芯片Ａ  |
|FW_VERSION   |4         |        |
|FW_LENGTH    |4         |        |
|RESERVE      |16        |        |
|FW           |FW_LENGTH |        |
|CRC32        |4         |        |
|MAGIC        |4         |        |
|CHIPID       |4         |芯片Ｂ  |
|FW_VERSION   |4         |        |
|FW_LENGTH    |4         |        |
|RESERVE      |16        |        |
|FW           |FW_LENGTH |        |
|CRC32        |4         |        |
|....         |.         |        |
|MAGIC        |4         |        |
|CHIPID       |4         |芯片Ｎ  |
|FW_VERSION   |4         |        |
|FW_LENGTH    |4         |        |
|RESERVE      |16        |        |
|FW           |FW_LENGTH |        |
|CRC32        |4         |        |

unpackota能根据指定的芯片CHIPID,解析出完整升级固件FW.

### 使用方法

使用unpackota -h可以查看使用方法

```
Usage: unpackota [OPTION]...
unpack ota binary.

Options:
  -t, --chipid <chipid>  compatible chip id
  -f, --firmware <file>  ota binary
  -o, --output <file>    place the output into <file>
  -d, --dump-all         dump ota binary info
  -V, --dump-version     dump ota binary version by chipid
  -h, --help             display this help and exit
  -v, --version          output version information and exit

```

* -t, --chipid <chipid>
    指定固件适配的芯片chipid, -t 0x17341234 表示固件适配chipid为0x17341234的芯片
* -f, --firmwall <file>
    指定云端ota升级包
* d, --dump-all
    显示云端ota信息
* -V, --dump-version
    根据chipid，显示完整固件的版本号
* -o, --output <file>
    指定完整固件FW输出路径,默认./vsp.bin
* -h, --help
    显示帮助信息
* -v, --version
    显示mkota软件版本号

## dumpfw.sh

### 描述

dumpfw.sh 脚本结合unpackota和hdiffz工具，根据芯片chip和新老ota文件，dump出完整的固件和差分固件.

### 使用方法

```
    ./dumpfw.sh <chipid> <old ota image> <new ota image>
```
