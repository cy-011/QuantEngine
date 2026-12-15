# QuantEngine

A simulated trading engine written in C, progressively developed
into a quantitative trading research platform.

Built as a university learning and portfolio project.

All trading activity is simulated. QuantEngine does not execute
real-money trades or connect to brokerage accounts.

## How QuantEngine Works

`main.c` runs the menu and stores orders. Each module handles
one part of the program:

| Module | Role |
|---|---|
| `input.c` | Validate user input |
| `order.c` | Add and cancel orders |
| `matching_engine.c` | Match compatible buys and sells |
| `order_book.c` | Organise and display active orders and market prices |

Orders stay in arrival order. The order-book display sorts
separate index lists without moving the original orders.

<details>
<summary>View program flow diagram</summary>

```mermaid
flowchart TD
    Menu["main.c: Menu and order storage"] --> Input["input.c: Validate input"]
    Input --> Choice{"Selected operation"}
    Choice -->|"Add order"| Add["order.c: Read order"]
    Add --> Match["matching_engine.c: Match trades"]
    Match --> Store["order.c: Store remainder"]
    Store --> Menu
    Choice -->|"Cancel order"| Cancel["order.c: Cancel remaining quantity"]
    Cancel --> Menu
    Choice -->|"View book"| Book["order_book.c: Sort views and display summary"]
    Book --> Menu
    Choice -->|"Exit"| Exit["End program"]
```

</details>

### Order State

- A positive quantity means the order is active.
- Matching reduces the remaining quantity.
- Cancellation sets the remaining quantity to zero.
- Matching and display skip zero-quantity orders.
- Filled and cancelled orders remain in the array.
- Orders are lost when the program exits.

Invalid input rejects the current action. End of input exits cleanly.

## Project Status

Phase 1 — CLI and Order Management is complete.
Phase 2 — Order Book is complete.

The CLI supports order entry, cancellation and organised
price-time display, with best bid, best ask and spread.
Automated tests and the final Phase 2 review passed.

Phase 3 — Trade Matching Engine is in progress.
Matching regression tests, recorded executions, trade IDs
and CLI trade history are implemented.

Next: reclaim inactive order storage while preserving
arrival priority.

See [Project Plan](docs/project_plan.md) for progress and next steps.

## Implemented Features

### Order Management

- Buy and sell limit-order entry
- Unique order IDs within each program run
- Prices stored as integer cents
- In-memory order storage using an array
- Cancellation of remaining quantity by order ID

### Command-Line Interface

- Repeating menu for order entry, display and cancellation
- Active order display with empty-book messages
- Clean exit when input ends

### Input Validation

- Shared integer validation for menu choices, prices,
  quantities and cancellation IDs
- Rejection of blank, mixed, decimal, oversized
  and out-of-range input
- Positive prices and quantities required

### Market Orders

- Market buy and sell entry with instrument and quantity selection
- Immediate execution at the best avaiable resting limit prices
- Matching across multiple price levels
- Unfilled quantities reported and cancelled
- Market orders never stored in the resting order book
- Accpeted market orders receive orderIDs
- Safe matching stops when trade storage is full

### Trade Matching

- Automatic matching of compatible limit orders
- Best-price priority followed by arrival priority
- Full fills, partial fills and matching across multiple orders
- Trade details printed to the terminal

### Order Book Functions

- Separate collection of active buy and sell indices
- Buys sorted by highest price first
- Sells sorted by lowest price first
- Arrival priority preserved for equal prices
- Original orders and their storage order remain unchanged
- Best bid, best ask and spread queries
- Explicit unavailable results when either side is missing

Collection, sorting and price queries are integrated into
menu option 3. The display includes separate buy and sell
sections and a market summary.

### Trade History
- Unique trade IDs for recorded executions
- Buy order ID, sell order ID, instrument ID, price and quantity
- Recording before execution quantities are changed
- Safe matching stops when trade storage is full
- Unfilled limit-order remainders preserved after capacity stops
- Execution history available through menu option 5

### Multiple Instruments

- Fixed instrument list: AAPL, MSFT and GOOGL
- Instrument selection for order entry and book display
- Matching restricted to orders for the same instrument
- Separate order books, best bids, best asks and spreads
- Instrument symbols in book headings and trade history
- Order and trade IDs unique across all instruments

### Automated Tests

- Order cancellation
- Order entry and input rejection
- Active-order index collection and capacity handling
- Price-time sorting and original-order preservation
- All test suites available through make test

## Requirements

- Clang with C11 support
- Make

## Build and Run

From the project root:

```bash
make
make run
```

Alternatively, compile and run directly:

```bash
clang -Wall -Wextra -std=c11 -Iinclude \
    engine/main.c engine/order.c engine/matching_engine.c \
    engine/input.c engine/order_book.c engine/trade.c \
    engine/instrument.c -o quantengine
./quantengine
```

Remove the compiled CLI and test executables:

```bash
make clean
```

## Run Tests

```sh
make test
```

Runs automated cancellation, order-entry and order-book tests.
Tests use C assertions, with scripted input for order entry.

## Usage

The menu currently provides:

1. Add buy order
2. Add sell order
3. View order book
4. Cancel order
5. View trade history
6. Add market buy order
7. Add market sell order
8. Exit

Enter prices as whole cents:

- 1000 means $10.00.
- 1050 means $10.50.

Enter quantities as positive whole numbers.

Orders remain in memory until the program exits.

## Matching Rules

Orders can trade when the buy limit price is at least
the sell limit price.

- Incoming buys select the lowest compatible sell price.
- Incoming sells select the highest compatible buy price.
- Equal prices use arrival priority.
- Trades execute at the existing order's price.
- Trade quantity is the smaller remaining quantity.
- Unfilled quantities remain available for future trades.
- Filled orders are hidden from the active order display.

Original orders remain in arrival order for matching.
The display sorts separate index lists: buys highest first
and sells lowest first, preserving equal-price arrival priority.

## Example

1. Add a sell order: price 1000, quantity 6.
2. Add a buy order: price 1050, quantity 10.
3. View the order book.

Expected result:

- A trade executes for 6 units at $10.00.
- The sell order is filled.
- The buy order remains with quantity 4 at its $10.50 limit.

## Current Project Files

### Engine

| File | Responsibility |
|---|---|
| `engine/main.c` | CLI menu, operation dispatch and display workspaces |
| `engine/order.c` | Order entry, cancellation and storage updates |
| `engine/input.c` | Whole-number input validation |
| `engine/matching_engine.c` | Limit-order matching and trade output |
| `engine/order_book.c` | Collection, sorting, best-price queries, spread and organised display |
| `engine/trade.c` | Trade recording and execution-history display |
| `engine/instrument.c` | Instrument validation, symbol/name lookups and CLI selection |

### Headers

| File | Responsibility |
|---|---|
| `include/order.h` | Order structure, side enum and order-management declarations |
| `include/input.h` | Input result enum and validation declaration |
| `include/matching_engine.h` | Matching function declaration |
| `include/order_book.h` | Order-book function declarations |
| `include/trade.h` | Trade structure and recording/display declarations |
| `include/instrument.h` | Instrument IDs and function declarations |

### Tests

| File | Responsibility |
|---|---|
| `tests/input/valid_buy.txt` | Scripted input for order-entry tests |
| `tests/test_order.c` | Cancellation tests |
| `tests/test_order_entry.c` | Order-entry and validation tests |
| `tests/test_order_book.c` | Collection, sorting, price-query and display-preservation assertions, plus visual display checks |
| `tests/test_matching.c` | Limit-order matching and quantity-conservation tests |
| `tests/test_trade.c` | Recorder capacity checks and history-preservation assertions |
| `tests/test_instrument.c` | Instrument validation and symbol/name mapping tests |

### Documentation

| File | Responsibility |
|---|---|
| `README.md` | Project overview, setup and usage |
| `docs/project_plan.md` | Requirements, milestones and progress |
| `docs/algorithm.md` | Function designs, algorithms and test cases |
| `docs/dev_log.md` | Development decisions and verified results |

### Build and Repository Settings

| File | Responsibility |
|---|---|
| `Makefile` | Build, run, test and clean commands |
| `.gitignore` | Exclude compiled executables and generated files |

## Validation

### Automated Tests

#### Cancellation — tests/test_order.c

- Cancel an active order without changing other orders
- Reject repeated cancellation of an inactive order
- Handle unknown IDs and empty storage
- Cancel an order with remaining quantity after a partial fill
- Preserve order IDs, sides and prices

#### Order Entry — tests/test_order_entry.c

- Accept buy and sell orders with sequential IDs
- Reject zero and negative prices and quantities
- Reject alphabetic, mixed, decimal and out-of-range prices
- Accept minimum and maximum valid prices and quantities
- Reject orders when storage is full
- Preserve checked order state and counters after rejection
- Assign the next unused ID after rejected input
- Handle end of input at price and quantity prompts

#### Order Book — tests/test_order_book.c

- Collect active buys and sells separately
- Exclude zero-quantity orders
- Handle empty, buy-only, sell-only and mixed books
- Preserve arrival order during collection
- Handle exact, insufficient and zero output capacity
- Leave output unchanged when capacity is insufficient
- Sort buys highest first and sells lowest first
- Preserve arrival priority at equal prices
- Handle empty, single-entry, sorted and reverse-sorted lists
- Preserve original orders during collection and sorting

#### Matching — tests/test_matching.c

- Incoming buy and sell matching
- Empty storage and same-side or inactive-order exclusion
- Incompatible and equal-price orders
- Full fills, partial fills and multiple matches
- Best-price and equal-price arrival priority
- Quantity conservation and preserved order fields

Execution prices and multi-trade sequence are currently
checked visually; trade-record assertions are planned.

#### Trade Recording - tests/test_trade.c

- Correct record fields and sequential tradeIDs
- Earlier records preserved when appending
- Exact, full and zero-capacity storage
- History display preserves every recorded field

History text price formatting are checked visually.

### Manual Checks

#### CLI and Order Management

- Menu selection, invalid choices and exit behaviour
- Buy and sell creation with sequential IDs
- Cancellation by ID and exclusion from subsequent matching
- Empty and populated order displays
- Empty display after all active orders are filled or cancelled

#### Input Validation

- Reject mixed input, decimals, blank lines and out-of-range values
- Accept surrounding whitespace
- Reject a 150-digit line, then accept subsequent valid input
- Exit cleanly when input ends at menu, price or quantity prompts

#### Matching

- Full fills, partial fills and incompatible prices
- Incoming buy and sell orders
- Best-price priority and arrival priority at equal prices
- Matching across multiple price levels
- Same-side orders remaining unmatched

#### Build Verification

- Clean rebuild of the CLI and test executables
- Execution of all four automated test suites
- Launch and exit of the CLI

### Remaining Coverage

- Comprehensive standalone input-validation tests
- Automated execution-price and trade-sequence assertions using trade records
- Automated assertions for display text and formatting

## Current Limitations

- Orders are lost when the program exits.
- Order storage has 100 slots. Filled and cancelled records are
  reclaimed before each new order's capacity check.
- New limit orders are rejected if all 100 slots remain active.
- Filled and cancelled orders are not distinguished by an explicit status.
- Only limit and market orders are supported.
- Market orders cancel any quantity that cannot execute immediately.
- Instruments are limited to a fixed list: AAPL, MSFT and GOOGL.
- All instrument prices use simulated USD values.
- No performance benchmarks have been measured.
- Trade history is held in memory and lost when the program exits.
- Trade storage is limited to 1000 executions per run.
- Exhausted trade storage prevents further executions

## Roadmap

| Phase | Target | Main deliverable |
|---|---|---|
| 1 | v0.1.0 | CLI and order management |
| 2 | v0.2.0 | Organised order book |
| 3 | v0.3.0 | Expanded matching and trade records |
| 4 | v0.4.0 | Market simulation and selective C++ integration |
| 5 | v0.5.0 | Database integration |
| 6 | v1.0.0 | Strategies, backtesting and functional simulator |
| 7 | v2.0.0 | Quantitative analytics, ML and basic dashboard |
| 8 | v3.0.0 | Big data, advanced dashboard and measured optimisation |
| 9 | v4.0.0 | Final portfolio release |

Target milestones:

- April 2027: Fully functional trading simulator.
- August 2027: Internship-ready quantitative research platform.
- May 2028: Final flagship portfolio release.

v0.1.0 and v0.2.0 are existing release tags.
v0.3.0 is the current development target.

## Documentation

- [Project Plan](docs/project_plan.md)
- [Algorithms](docs/algorithm.md)
- [Development Log](docs/dev_log.md)