# MKOEM

## 简介
mkoem是一个生成OEM分区的工具。

## OEM分区
OEM区域包含一些完整固件相关信息，固定6K大小。格式定义如下：
|内容                 |大小(Byte)|
|---------------------|----------|
|MAGIC                |4         |
|OEM_VERSION          |4         |
|HARDWARE_VERSION     |4         |
|VID                  |2         |
|PID                  |2         |
|SN                   |8         |
|SOFTWARE_VERSION     |4         |
|MCU+DSP固件区CRC32值 |4         |
|OEM区CRC32值         |4         |
|RESV                 |-         |


* MAGIC
    OEM头，固定为0x4F454D48 ，也就是“OEMH”。
* OEM_VERSION
    OEM区域版本号，修改OEM区域格式，需要更新OEM_VERSION。
* HARDWARE_VERSION
    硬件版本号。
* VID
    供应商ID。
* PID
    产品识别码（PID）。
* SN
    产品序列号。
* SOFTWARE_VERSION
    GX8008完整固件对应的版本号
* MCU+DSP固件区CRC32值
    记录了MCU+DSP固件区的CRC32校验值，保证MCU+DSP固件区的完整性。
* OEM区CRC32值
    记录了OEM区的CRC32校验值，保证OEM区的完整性。
* RESV
    保留

## 使用方法
使用mkoem -h可以查看使用方法

```
mkoem
Please specify software version by -S

Usage: mkoem [OPTION]...
make oem binary.

Options:
  -H, --hard-version <verison>   set hardware version
  -S, --soft-version <verison>   set sotfware version
  -N, --sn <serial number>       set serial number
  -V, --vender-id <vid>          set vender id
  -P, --product-id <pid>         set product id
  -f, --firmwall <file>          software bin file
  -o, --output <file>            place the output into <file>
  -h, --help                     display this help and exit
  -v, --version                  output version information and exit

```

* -H, --hard-version <verison>
    指定硬件版本号，如-H 0x010201 表示版本号1.2.1
* -S, --soft-version <verison>
    指定软件版本号，如-S 0x010301 表示版本号1.3.1
* -N, --sn <serial number>
    指定产品序列号，用户自定义格式
* -V, --vender-id <vid>
    指定供应商ID 如 -V 0x3a04
* -P, --product-id <pid>
    指定供应商ID 如 -P 0x1a24
* -f, --firmwall <file>
    指定了MCU+DSP固件路径，用于计算了MCU+DSP固件CRC32校验值
* -o, --output <file>
    指定OEM分区bin文件保存路径
* -h, --help
    显示帮助信息
* -v, --version
    显示mkoem软件版本号
