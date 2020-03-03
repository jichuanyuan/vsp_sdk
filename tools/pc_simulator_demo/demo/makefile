all:
	gcc -o main.elf main.c linux_port.c message.c crc32.c -I./include -L./lib -laiwifi -lopus -lm -lasound -lpthread -no-pie
clean:
	rm output/* main.elf -f
