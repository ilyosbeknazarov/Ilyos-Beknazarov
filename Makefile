CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -O2
TARGET = fsutil
SRCS = src/main.c src/fs_ops.c

all: $(TARGET)

$(TARGET): $(SRCS) src/fs_ops.h
	$(CC) $(CFLAGS) $(SRCS) -o $(TARGET)

clean:
	rm -f $(TARGET) $(TARGET).exe
