CC     = gcc
CFLAGS = -O2 -g -Wall -Wextra -std=gnu11

TARGET = chase
SRCS   = $(wildcard *.c)
OBJS   = $(SRCS:.c=.o)
HDRS   = $(wildcard *.h)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c $(HDRS)
	$(CC) $(CFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJS)

.PHONY: run clean
