CC = clang
PYTHON = python3
CFLAGS = -Wall -Wextra -std=c11
CPPFLAGS = -Iinclude

TARGET = quantengine
SOURCES = engine/main.c engine/order.c engine/matching_engine.c engine/input.c engine/order_book.c engine/trade.c engine/instrument.c engine/replay.c
HEADERS = include/order.h include/matching_engine.h include/input.h include/order_book.h include/trade.h include/instrument.h include/replay.h

TEST_TARGET = test_order
TEST_SOURCES = tests/test_order.c engine/order.c engine/matching_engine.c engine/input.c engine/trade.c engine/instrument.c

ENTRY_TEST_TARGET = test_order_entry
ENTRY_TEST_SOURCES = tests/test_order_entry.c engine/order.c engine/matching_engine.c engine/input.c engine/trade.c engine/instrument.c

BOOK_TEST_TARGET = test_order_book 
BOOK_TEST_SOURCES = tests/test_order_book.c engine/order_book.c engine/instrument.c engine/input.c
BOOK_TEST_HEADERS = include/order_book.h include/order.h include/input.h include/trade.h include/instrument.h

MATCH_TEST_TARGET = test_matching
MATCH_TEST_SOURCES = tests/test_matching.c engine/matching_engine.c engine/trade.c engine/instrument.c engine/input.c
MATCH_TEST_HEADERS = include/matching_engine.h include/order.h include/input.h include/trade.h include/instrument.h

TRADE_TEST_TARGET = test_trade
TRADE_TEST_SOURCES = tests/test_trade.c engine/trade.c engine/instrument.c engine/input.c
TRADE_TEST_HEADERS = include/trade.h include/instrument.h include/input.h

INSTRUMENT_TEST_TARGET = test_instrument
INSTRUMENT_TEST_SOURCES = tests/test_instrument.c engine/instrument.c engine/input.c
INSTRUMENT_TEST_HEADERS = include/instrument.h include/input.h

MARKET_ENTRY_TEST_TARGET = test_market_order_entry
MARKET_ENTRY_TEST_SOURCES = tests/test_market_order_entry.c engine/order.c engine/matching_engine.c engine/input.c engine/trade.c engine/instrument.c

SUBMIT_TEST_TARGET = test_submit_order
SUBMIT_TEST_SOURCES = tests/test_submit_order.c engine/order.c engine/matching_engine.c engine/input.c engine/trade.c engine/instrument.c

REPLAY_TEST_TARGET = test_replay
REPLAY_TEST_SOURCES = tests/test_replay.c engine/replay.c engine/order.c engine/matching_engine.c engine/trade.c engine/instrument.c engine/input.c
REPLAY_TEST_HEADERS = include/replay.h $(HEADERS)

.PHONY: all run clean test test-python

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SOURCES) -o $(TARGET)

run: $(TARGET)
	./$(TARGET)

$(TEST_TARGET): $(TEST_SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TEST_SOURCES) -o $(TEST_TARGET)
	
$(ENTRY_TEST_TARGET): $(ENTRY_TEST_SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(ENTRY_TEST_SOURCES) -o $(ENTRY_TEST_TARGET)

$(BOOK_TEST_TARGET): $(BOOK_TEST_SOURCES) $(BOOK_TEST_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(BOOK_TEST_SOURCES) -o $(BOOK_TEST_TARGET)

$(MATCH_TEST_TARGET): $(MATCH_TEST_SOURCES) $(MATCH_TEST_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(MATCH_TEST_SOURCES) -o $(MATCH_TEST_TARGET)

$(TRADE_TEST_TARGET): $(TRADE_TEST_SOURCES) $(TRADE_TEST_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(TRADE_TEST_SOURCES) -o $(TRADE_TEST_TARGET)

$(INSTRUMENT_TEST_TARGET): $(INSTRUMENT_TEST_SOURCES) $(INSTRUMENT_TEST_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(INSTRUMENT_TEST_SOURCES) -o $(INSTRUMENT_TEST_TARGET)

$(MARKET_ENTRY_TEST_TARGET): $(MARKET_ENTRY_TEST_SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(MARKET_ENTRY_TEST_SOURCES) -o $(MARKET_ENTRY_TEST_TARGET)

$(SUBMIT_TEST_TARGET): $(SUBMIT_TEST_SOURCES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(SUBMIT_TEST_SOURCES) -o $(SUBMIT_TEST_TARGET)

$(REPLAY_TEST_TARGET): $(REPLAY_TEST_SOURCES) $(REPLAY_TEST_HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $(REPLAY_TEST_SOURCES) -o $(REPLAY_TEST_TARGET)

test: $(TEST_TARGET) $(ENTRY_TEST_TARGET) $(BOOK_TEST_TARGET) \
      $(MATCH_TEST_TARGET) $(TRADE_TEST_TARGET) \
      $(INSTRUMENT_TEST_TARGET) $(MARKET_ENTRY_TEST_TARGET) \
      $(SUBMIT_TEST_TARGET) $(REPLAY_TEST_TARGET)
	./$(TEST_TARGET)
	./$(ENTRY_TEST_TARGET) < tests/input/valid_buy.txt
	./$(BOOK_TEST_TARGET)
	./$(MATCH_TEST_TARGET)
	./$(TRADE_TEST_TARGET)
	./$(INSTRUMENT_TEST_TARGET)
	./$(MARKET_ENTRY_TEST_TARGET) < tests/input/market_orders.txt
	./$(SUBMIT_TEST_TARGET)
	./$(REPLAY_TEST_TARGET)
	$(MAKE) test-python

test-python:
	$(PYTHON) -m unittest discover -s tests -p "test_market_simulator.py" -v

clean:
	rm -f $(TARGET) $(TEST_TARGET) $(ENTRY_TEST_TARGET) \
	    $(BOOK_TEST_TARGET) $(MATCH_TEST_TARGET) $(TRADE_TEST_TARGET) \
	    $(INSTRUMENT_TEST_TARGET) $(MARKET_ENTRY_TEST_TARGET) \
	    $(SUBMIT_TEST_TARGET) $(REPLAY_TEST_TARGET)