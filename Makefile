CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -Iinclude
SRCS    = src/main.c src/table.c src/calculate.c src/parser.c src/hashmap.c
OBJS    = $(SRCS:.c=.o)
TARGET  = csvreader

.PHONY: all clean san test

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

san: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g
san: clean all

test: $(TARGET)
	cd tests && sh run_tests.sh ../$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET)
	rm -rf tests/tmp
