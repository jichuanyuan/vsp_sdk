# usb_boot 功能用于无flash的方案从usb启动

## 该功能需要使用专用的bootx工具
```
tools/usb_boot$ md5sum bootx 
d12ace84bc16d2c6fe02456815de7078  bootx
```

## 该功能需要在`makemenu config`中使能如下选项
```
[*] Enable BOOT TOOL(boot from usb/uart)
```
### 使能该项后，编译会生成如下输出
```
vsp$ ls output/
dsp_dtcm.h  dsp.elf  dsp.fw  dsp_ptcm.h  dsp_sram.h  mcu.boot  mcu.elf
```

## 摁住boot键重启设备，再使用如下命令即可usb boot
```
sudo ./bootx -b ./output/mcu.boot -t u -c dspload ./output/dsp.fw
```



