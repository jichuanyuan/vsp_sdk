CC=gcc
INCLUDE=-I$(objtree)/usr/include
OUTPUT=hid-example

all: $(OUTPUT)

$(OUTPUT) :
	$(CC) -O0 -g hid-example.c -o $@ $(INCLUDE)

clean:
	rm $(OUTPUT)
