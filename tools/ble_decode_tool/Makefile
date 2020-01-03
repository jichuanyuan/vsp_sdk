CC = gcc
CFLAGS = -o
TARGET = ble_decode_tool
OBJ = ble_decode.o

LIB_DIR = lib
LIBS = -lopus

LIB_FLAGS = $(addprefix -L , $(LIB_DIR))
LDFLAGS = $(LIBS) $(LIB_FLAGS)


$TARGET: $(OBJ)
	$(CC) $(CFLAGS) $(TARGET) $(OBJ) $(LDFLAGS)

%.o: %.c
	$(CC) -c $< -o $@

clean:
	rm -rf $(OBJ) $(TARGET) ./*.txt ./*.wav
