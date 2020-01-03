all:
	gcc -c *.c
	ar -r libaiwifi.a *.o
	gcc main.c -o test -L. -laiwifi -lm
