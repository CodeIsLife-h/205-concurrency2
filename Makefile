CC = gcc
CFLAGS = -Wall -Wextra -pthread -std=c11
TARGET = hotdog_manager
SOURCE = hotdog_manager.c

$(TARGET): $(SOURCE)
	$(CC) $(CFLAGS) -o $(TARGET) $(SOURCE)

clean:
	rm -f $(TARGET) log.txt

.PHONY: clean

