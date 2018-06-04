# 配置
1. cp configs/mpw_release_def.config .config
2. make menuconfig

# Led
参考 cpu/test/led_test.c 例子通过 ioctl 的方式控制led

# PARAM
参考 cpu/test/opt_test.c 例子通过 ioctl 的方式将 选项参数 从 cpu 端送到 dsp、mcu 端。dsp 端通过钩子函数 VspSetParam 接收传送过来的选项参数信息。


# 操作系统
操作系统宜选择Ubuntu 14.04 LTS或16.04 LTS，其他版本没有测试过。
如果选择安装64位版Ubuntu，则需要安装32位支持包：

~$ sudo dpkg --add-architecture i386

~$ sudo apt-get update

~$ sudo apt-get install libc6:i386 libncurses5:i386 libstdc++6:i386 libx11-6:i386 gtk2-engines:i386 lib32ncurses5 lib32z1 libxtst6:i386 libgtk2.0-0:i386 lib32ncurses5 libcanberra-gtk3-0:i386

## 1. Dsp工具链和CORE

## Linux：

工具链下载地址：https://yunpan.360.cn/surl_yQpjJcGT6G9 （提取码：2f16）（有效期至： 2018-07-08 14:13:05 ） 

量产芯片的 CORE(支持浮点)下载地址：https://yunpan.360.cn/surl_yQpjZejpuF2 （提取码：2f69）（有效期至： 2018-07-08 14:13:54 ）

MPW 芯片的 CORE 下载地址：外网链接: https://yunpan.360.cn/surl_yQpjVSAWwEK （提取码：55ad）（有效期至： 2018-07-08 14:14:21 ）

## Windows：

工具链下载地址：https://yunpan.360.cn/surl_yQpjcQSVDfp （提取码：57b8）（有效期至： 2018-07-08 14:16:05 ） 

量产芯片的 CORE(支持浮点)下载地址：https://yunpan.360.cn/surl_yQpjdpMQsXw （提取码：c165）（有效期至： 2018-07-08 14:17:26 ）

## 2. MCU工具链和安装
下载地址:
工具链下载地址：https://yunpan.360.cn/surl_yQpjjRcHQ7z （提取码：d635）（有效期至： 2018-07-08 14:14:56 ） 

安装:

a. cd /opt

b. sudo tar xvf ~/toolchain/csky-abiv2-elf-tools-i386-minilibc-20160308.tar.bz2

d. 然后需要编辑 ~/.profile或者 ~/.bashrc，将/opt/csky-abiv2-elf/bin加入到PATH路径中

## 3. ARM工具链安装
sudo apt-get install gcc-arm-linux-gnueabihf
