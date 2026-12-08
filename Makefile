CC = clang
CFLAGS = -Wall -Wextra -std=c11
CPPFLAGS = -Iinclude

TARGET = quantengine
SOURCES = engine/main.c engine/order.c engine/matching_engine.c engine/input.c
HEADERS = include/order.h include/matching_engine.h include/input.h

TEST_TARGET = test_order
TEST_SOURCES = tests/test_order.c engine/order.c engine/matching_engine.c engine/input.c

ENTRY_TEST_TARGET = test_order_entry
ENTRY_TEST_SOURCES = tests/test_order_entry.c engine/order.c engine/matching_engine.c engine/input.c

.PHONY: all run clean test

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TEST_SOURCES) -o $(TEST_TARGET)
	
$(ENTRY_TEST_TARGET): $(ENTRY_TEST_SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(ENTRY_TEST_SOURCES) -o $(ENTRY_TEST_TARGET)

test: $(TEST_TARGET) $(ENTRY_TEST_TARGET)
	./$(TEST_TARGET)
	./$(ENTRY_TEST_TARGET) < tests/input/valid_buy.txt

clean:
	rm -f $(TARGET) $(TEST_TARGET) $(ENTRY_TEST_TARGET)
	