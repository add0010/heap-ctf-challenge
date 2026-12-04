CC      ?= gcc
CFLAGS  ?= -O0 -g -no-pie -fno-stack-protector -Wall
TARGET   = heap_note
SRC      = heap_note.c

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGET)
