使用方法：
    1.执行make;生成可执行文件hid-example;
    2.执行 ./hid-example 执行主机代码;代码的默认设备号为/dev/hidraw2;
    3.可插拔设备，执行 ls /dev/hidraw* 获取设备的设备号
    4.在执行的时候可加入设备参数；例如：./hid-example /dev/hidraw3