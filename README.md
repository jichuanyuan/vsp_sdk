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

工具链下载地址：https://yunpan.360.cn/surl_yQCJPzYN97w （提取码：cadc）

量产芯片的 CORE(支持浮点)下载地址：https://yunpan.360.cn/surl_yQCJMyAN65C （提取码：cf27）

## Windows：

工具链下载地址：https://yunpan.360.cn/surl_yQCJvMeSrEB （提取码：cda9） 

量产芯片的 CORE(支持浮点)下载地址：https://yunpan.360.cn/surl_yQCJ2mQ9eNX （提取码：7900）

## 2. MCU工具链和安装
下载地址:
工具链下载地址：https://ai.nationalchip.com/api/v1/assets/32/download 

安装:

a. sudo mkdir -p /opt/csky-abiv2-elf/; cd /opt/csky-abiv2-elf/; 新建并进入路径

b. sudo tar xvf csky-elfabiv2-tools-x86_64-minilibc-3.8.12.tar.gz; 解压到当前路径

d. 然后需要编辑 ~/.profile或者 ~/.bashrc，将/opt/csky-abiv2-elf/bin加入到PATH路径中

## 3. ARM工具链安装
sudo apt-get install gcc-arm-linux-gnueabihf
