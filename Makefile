CC = gcc
CFLAGS = -Wall -Wextra -O2
LDFLAGS = -lcurl

TARGET = api_test

.PHONY: all run test clean

all: $(TARGET)

$(TARGET): main.c
	$(CC) $(CFLAGS) main.c -o $(TARGET) $(LDFLAGS)

run: all
	./$(TARGET)

test: run

clean:
	rm -f $(TARGET)
