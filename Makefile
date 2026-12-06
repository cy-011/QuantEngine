CC = clang
CFLAGS = -Wall -Wextra -std=c11
CPPFLAGS = -Iinclude

TARGET = quantengine
SOURCES = engine/main.c engine/matching_engine.c
HEADERS = include/order.h include/matching_engine.h

.PHONY: all run clean

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET)
	