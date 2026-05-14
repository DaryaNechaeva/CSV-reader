CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -Iinclude

SRCS    = src/main.c src/table.c src/calculate.c src/parser.c src/hashmap.c
OBJS    = $(SRCS:.c=.o)
TARGET  = csvreader

TEST_SRC = tests/test.c
TEST_BIN = test-unit
TEST_OBJS = $(filter-out src/main.o, $(OBJS))

.PHONY: all clean san test test-san

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST_BIN): $(TEST_SRC) $(TEST_OBJS)
	$(CC) $(CFLAGS) -o $@ $^

test: $(TEST_BIN) $(TARGET)
	./$(TEST_BIN)
	cd tests && sh run_tests.sh ../$(TARGET)

san: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g
san: clean all
	@echo "Program built with sanitizers. Run manually to see errors:"
	@echo "  ./csvreader <your_csv_file>"

test-san: CFLAGS += -fsanitize=address,undefined -fno-omit-frame-pointer -g
test-san: clean $(TEST_BIN) $(TARGET)
	./$(TEST_BIN)
	cd tests && sh run_tests.sh ../$(TARGET)

clean:
	rm -f $(OBJS) $(TARGET) $(TEST_BIN)
	rm -rf tests/tmp
