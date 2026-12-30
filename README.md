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
| `main.c` | Run the CLI and hold order storage, trade history and ID counters |
| `input.c` | Validate whole-number input |
| `instrument.c` | Validate instrument IDs, provide names and read selections |
| `order.c` | Handle limit and market entry, cancellation and compaction |
| `matching_engine.c` | Match orders using instrument isolation and price-time priority |
| `trade.c` | Record executions and display trade history |
| `order_book.c` | Build sorted instrument views and display market summaries |

Orders stay in arrival order. The order-book display sorts
separate index lists without moving the original orders.

<details>
<summary>View program flow diagram</summary>

```mermaid
flowchart TD
    Menu["CLI menu"] --> Choice{"Selected operation"}
    Choice -->|"Add order"| Select["Select instrument and read input"]
    Select --> Match["Match and record executions"]
    Match --> Type{"Order type"}
    Type -->|"Limit"| Store["Store remaining quantity"]
    Type -->|"Market"| Cancel["Cancel unfilled quantity"]
    Store --> Menu
    Cancel --> Menu

    Choice -->|"Cancel order"| Remove["Set remaining quantity to zero"]
    Remove --> Menu
    Choice -->|"View book"| Book["Select instrument and display book"]
    Book --> Menu
    Choice -->|"Trade history"| History["Display recorded executions"]
    History --> Menu
    Choice -->|"Exit"| End["End program"]
```

</details>

### Order State

- A positive remaining quantity means a stored limit order is active.
- Matching reduces remaining quantities.
- Cancellation sets a stored order's quantity to zero.
- Matching and display skip zero-quantity orders.
- Compaction reclaims inactive records before limit-entry capacity checks.
- Market orders execute immediately and never enter resting storage.
- Unfilled market quantites are cancelled.
- Completed trades remain in history when order slots are reclaimed.
- Orders and trade history are lost when the program exits.

Invalid input rejects the current acrtion. End of input exits cleanly.

## Project Status

Phases 1–3 are released as v0.1.0, v0.2.0 and v0.3.0.

Phase 4 implementation and verification are complete.
The v0.4.0 release includes Python event generation,
CSV validation and replay through the C matching engine.

All nine C suites and 25 Python tests pass.
The reviewed release checkpoint is ready for tagging.

Selective C++ integration is deferred to a separately scoped milestone.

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
- Immediate execution at the best available resting limit prices
- Matching across multiple price levels
- Unfilled quantities reported and cancelled
- Market orders never stored in the resting order book
- Accepted market orders receive unique order IDs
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
    engine/instrument.c engine/replay.c -o quantengine
./quantengine
```

Remove the compiled CLI and test executables:

```bash
make clean
```

## Python Market Event Simulator

Requires Python 3.9 or newer. Uses only the Python standard library.

Generate synthetic order events:

```sh
python3 simulator/market_simulator.py \
    --event-count 100 \
    --seed 42 \
    --output events.csv
```

The output path must not already exist. Relative paths are resolved
from the directory where the command is run.

View all options:

```sh
python3 simulator/market_simulator.py --help
```

### Configuration

| Option | Default | Meaning |
|---|---:|---|
| `--event-count` | 100 | Number of events, from 1 to 10000 |
| `--seed` | 42 | Seed used for repeatable generation |
| `--min-price` | 900 | Minimum limit price in cents |
| `--max-price` | 1100 | Maximum limit price in cents |
| `--min-quantity` | 1 | Minimum order quantity |
| `--max-quantity` | 10 | Maximum order quantity |
| `--output` | Required | New CSV output path |

Price and quantity ranges include both endpoints.
Market events use zero for their unused price field.

The generator selects AAPL, MSFT or GOOGL, and BUY or SELL.
Each event has an 80% chance of being LIMIT and a 20% chance
of being MARKET. Small samples may not contain every type.

### CSV Format

```text
event_id,instrument_id,side,order_type,price_cents,quantity
```

Instrument IDs are 1 for AAPL, 2 for MSFT and 3 for GOOGL.
Event IDs describe file order; the C engine assigns order and trade IDs.

The same configuration and seed reproduce the event sequence within
the supported Python version. These events are synthetic test inputs.

## CSV Replay

Build the engine:

```sh
make
```

Replay a generated file:

```sh
./quantengine --replay events.csv
```

The complete file is validated before any event executes.
Each run starts with empty engine storage and fresh ID counters.

Replay reports individual event outcomes, trades and summary totals.
Capacity rejections or matching stops do not prevent later events
from being processed.

| Exit code | Meaning |
|---|---|
| 0 | Replay completed without capacity rejections or stops |
| 1 | Invalid arguments, invalid input file or file-access failure |
| 2 | Replay completed with capacity rejections or matching stops |

Run without arguments to open the interactive menu:

```sh
./quantengine
```

Replay accepts the documented six-column CSV format.
Quoted fields and embedded commas or newlines are unsupported.

## Run Tests

Run all C and Python tests:

```sh
make test
```

This runs nine C suites and 25 Python tests.

Run the Python tests separately:

```sh
make test-python
```

This also builds the C executable required by the replay CLI tests.

Tests cover engine behaviour, submission, CSV parsing and loading,
simulator generation, replay execution, capacity outcomes and
repeatability.

An integration test generates a CSV using the Python simulator
and replays it through the actual C executable.

Tests use temporary files where appropriate.
Interactive display formatting is also checked manually.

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

Orders match only within the same instrument and against the
opposite side.

- Limit buys accept sell prices at or below their limit.
- Limit sells accept buy prices at or above their limit.
- Market orders have no incoming limit-price restriction.
- Incoming buys select the lowest eligible sell price.
- Incoming sells select the highest eligible buy price.
- Equal prices use arrival priority.
- Trades execute at the resting limit order's price.
- Trade quantity is the smaller remaining quantity.
- Each execution is recorded before quantities change.
- Unfilled limit quantities remain available for future trades.
- Unfilled market quantities are cancelled.
- Trade-capacity stops preserve completed executions.

Active resting orders retain their relative arrival order.
The display sorts separate index lists: buys highest first
and sells lowest first, preserving equal-price arrival priority.

## Example

Start a fresh program run.

1. Choose option 2: add an AAPL limit sell at 1000 cents,
   quantity 2.
2. Choose option 2: add another AAPL limit sell at 1050 cents,
   quantity 4.
3. Choose option 6: place an AAPL market buy for quantity 5.
   No price is requested.
4. Choose option 3 and select AAPL to view its book.
5. Choose option 5 to view trade history.

Expected result:

- Order ID 3 buys 2 units from order ID 1 at $10.00.
- It buys another 3 units from order ID 2 at $10.50.
- Both executions appear in trade history with unique trade IDs.
- Sell order ID 2 remains active with quantity 1 at $10.50.
- The market buy never appears in the resting order book.
- Best ask is $10.50; best bid and spread are unavailable.

## Current Project Files

### Simulator

| File | Responsibility |
|---|---|
| `simulator/market_simulator.py` | Generate repeatable synthetic order events and export CSV |

### Engine

| File | Responsibility |
|---|---|
| `engine/main.c` | CLI menu, operation dispatch and display workspaces |
| `engine/order.c` | Order entry, cancellation and storage updates |
| `engine/input.c` | Whole-number input validation |
| `engine/matching_engine.c` | Limit and market matching with recorded executions |
| `engine/order_book.c` | Collection, sorting, best-price queries, spread and organised display |
| `engine/trade.c` | Trade recording and execution-history display |
| `engine/instrument.c` | Instrument validation, symbol/name lookups and CLI selection |
| `engine/replay.c` | Validate CSV files, execute events and calculate replay totals |

### Headers

| File | Responsibility |
|---|---|
| `include/order.h` | Order structure, side/type enums and order-management declarations |
| `include/input.h` | Input result enum and validation declaration |
| `include/matching_engine.h` | Matching function declaration |
| `include/order_book.h` | Order-book function declarations |
| `include/trade.h` | Trade structure and recording/display declarations |
| `include/instrument.h` | Instrument IDs and function declarations |
| `include/replay.h` | Replay event structures, summaries and function declarations |

### Tests

| File | Responsibility |
|---|---|
| `tests/test_order.c` | Cancellation tests |
| `tests/test_order_entry.c` | Order-entry and validation tests |
| `tests/test_order_book.c` | Collection, sorting, price-query and display-preservation assertions, plus visual display checks |
| `tests/test_matching.c` | Limit and market matching, execution records, priority and capacity tests |
| `tests/test_trade.c` | Recorder capacity checks and history-preservation assertions |
| `tests/test_instrument.c` | Instrument validation and symbol/name mapping tests |
| `tests/test_market_order_entry.c` | Market entry, full order storage, capacity stops and rejected-input tests |
| `tests/input/valid_buy.txt` | Scripted input for order-entry tests |
| `tests/input/market_orders.txt` | Scripted input for market-order entry tests |
| `tests/test_market_simulator.py` | Python configuration, generation, CSV export and CLI tests |
| `tests/test_submit_order.c` | Shared submission, state preservation and capacity tests |
| `tests/test_replay.c` | CSV parsing, file loading, replay execution and boundary tests |
| `tests/test_replay_cli.py` | Executable replay tests, exit codes and Python-to-C integration |
| `tests/input/replay_*.csv` | Valid and deliberately malformed replay fixtures |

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

Trade-record assertions verify execution prices, quantities,
order IDs and execution sequence. Tests cover both limit and
market orders, instrument isolation and trade-capacity stops.

#### Instruments — tests/test_instrument.c

- Accept all supported instrument IDs
- Map IDs to the correct symbols and names
- Reject unsupported IDs and return documented fallback text

#### Market Order Entry — tests/test_market_order_entry.c

- Execute with full resting-order storage
- Consume one order ID per accepted market order
- Keep market orders and cancelled remainders out of resting storage
- Preserve completed executions when trade capacity stops matching
- Reject zero and negative quantities without consuming IDs
- Handle end-of-input without changing orders or trade counters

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
- Execution of all nine C suites and 25 Python tests
- Launch and exit of the CLI

### Remaining Coverage

- Comprehensive standalone input-validation tests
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
| 4 | v0.4.0 | Market simulation and Python–C integration |
| 5 | v0.5.0 | Database integration |
| 6 | v1.0.0 | Strategies, backtesting and functional simulator |
| 7 | v2.0.0 | Quantitative analytics, ML and basic dashboard |
| 8 | v3.0.0 | Big data, advanced dashboard and measured optimisation |
| 9 | v4.0.0 | Final portfolio release |

Target milestones:

- April 2027: Fully functional trading simulator.
- August 2027: Internship-ready quantitative research platform.
- May 2028: Final flagship portfolio release.

Phases 1–3 are released as v0.1.0, v0.2.0 and v0.3.0.
Phase 4 is the next planned development phase.

## Documentation

- [Project Plan](docs/project_plan.md)
- [Algorithms](docs/algorithm.md)
- [Development Log](docs/dev_log.md)