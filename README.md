# QuantEngine

A simulated trading engine written in C, progressively developed
into a quantitative trading research platform.

Built as a university learning and portfolio project.

All trading activity is simulated. QuantEngine does not execute
real-money trades or connect to brokerage accounts.

## How QuantEngine Works

QuantEngine stores orders in memory. The CLI handles user choices,
order management creates or cancels orders, and the matching engine
executes compatible simulated trades.

```mermaid
flowchart TD
    Start["main.c: Initialise orders and counters"] --> Menu["Display menu"]
    Menu --> Input["input.c: Validate menu input"]
    Input --> Choice{"User choice"}

    Choice -->|"Add buy or sell"| Add["order.c: add_order"]
    Add --> Validate["Validate price and quantity"]
    Validate --> Match["matching_engine.c: Match compatible orders"]
    Match --> Store["Store order and remaining quantity"]
    Store --> Counters["Increment order count and next ID"]
    Counters --> Menu

    Choice -->|"View book"| Display["main.c: Display orders with quantity above zero"]
    Display --> Menu

    Choice -->|"Cancel"| ID["Read and validate order ID"]
    ID --> Cancel["order.c: cancel_order"]
    Cancel --> Find{"Order exists and is active?"}
    Find -->|"Yes"| Zero["Set remaining quantity to zero"]
    Find -->|"No"| Message["Report missing or inactive order"]
    Zero --> Menu
    Message --> Menu

    Choice -->|"Exit"| End["End program"]
```

### Order State

- A positive quantity means the order is active.
- Matching reduces the remaining quantity.
- Cancellation sets the remaining quantity to zero.
- Matching and display skip zero-quantity orders.
- Filled and cancelled orders remain in the array.
- Orders are lost when the program exits.

Invalid input rejects the current action. End of input exits cleanly.

## Project Status

Phase 1 — CLI and Order Management is in progress.

Basic order display and limit-order matching from later phases
were implemented early. Cancellation and automated cancellation
and order-entry tests are implemented. The final Phase 1 review
remains pending.

See [Project Plan](docs/project_plan.md) for progress and next steps.

## Implemented Features

- Repeating command-line menu
- Buy and sell limit-order entry
- Unique order IDs within each program run
- Prices represented as integer cents
- Reusable integer input validation for menu choices, prices and quantities
- Rejection of blank, mixed, decimal, oversized and out-of-range input
- Clean exit when input ends
- In-memory order storage using an array
- Active order display
- Empty-book messages
- Automatic limit-order matching
- Best-price priority followed by arrival priority
- Full fills, partial fills and multiple matches
- Trade details printed to the terminal
- Cancellation of remaining order quantity by ID
- Automated cancellation and order-entry tests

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
    engine/main.c engine/order.c engine/matching_engine.c engine/input.c -o quantengine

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

Runs automated cancellation and order-entry tests using C
assertions and scripted standard input.

## Usage

The menu currently provides:

1. Add buy order
2. Add sell order
3. View order book
4. Cancel order
5. Exit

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

The current array preserves arrival order.
Matching searches the array for the best compatible order;
the displayed book is not sorted by price.

## Example

1. Add a sell order: price 1000, quantity 6.
2. Add a buy order: price 1050, quantity 10.
3. View the order book.

Expected result:

- A trade executes for 6 units at $10.00.
- The sell order is filled.
- The buy order remains with quantity 4 at its $10.50 limit.

## Current Project Files

| Path | Responsibility |
|---|---|
| engine/main.c | Menu, operation dispatch and active order display |
| engine/order.c | Buy/sell order entry, cancellation, matching calls and storage updates |
| engine/input.c | Reads and validates whole-number input |
| engine/matching_engine.c | Limit-order matching and trade output |
| include/order.h | Order structure, side definitions and order-management declarations |
| include/input.h | Input result enum and function declaration |
| include/matching_engine.h | Matching function declaration |
| Makefile | Build, run, test and clean commands |
| docs/project_plan.md | Progress, requirements and next steps |
| docs/algorithm.md | Objectives, inputs, outputs and algorithms |
| docs/dev_log.md | Development history and learning notes |
| tests/test_order.c | Automated cancellation tests |
| tests/test_order_entry.c | Automated order-entry tests |
| tests/input/valid_buy.txt | Scripted input for order-entry tests |

## Validation

Manual checks have covered:

- Menu input and exit behaviour
- Empty and populated order display
- Buy and sell creation
- Sequential order IDs
- Basic invalid price and quantity input
- Full and partial fills
- Incompatible prices
- Incoming buys and sells
- Best-price priority
- Arrival priority at equal prices
- Matching across multiple price levels
- Same-side orders remaining unmatched
- Empty display after all orders are filled
- Makefile build, run and clean commands
- Rejection of mixed input, decimals, blank lines and out-of-range integers
- Acceptance of surrounding whitespace
- Rejection of 150-digit input followed by successful valid input
- End-of-input handling at menu, price and quantity prompts

Automated tests cover:
- Cancellation of active and already inactive orders.
- Unknown IDs and an empty order book.
- Cancellation of an order with partially filled remaining quantity.
- Valid buy and sell entry with sequential IDs.
- Zero and negative prices and quantities.
- Alphabetic, mixed, decimal and out-of-range price input.
- Valid minimum and maximum integer prices and quantities.
- Storage capacity rejection.
- A valid order receiving the next unused ID after rejected input.
- End of input at price and quantity prompts.

Comprehensive standalone input-validation and matching tests
remain pending.

## Current Limitations

- Orders are lost when the program exits.
- Storage is limited to 100 accepted orders per run.
- Filled and cancelled orders still occupy array slots.
- Filled and cancelled orders are not distinguished by an explicit status.
- Trades are printed but not stored as transaction records.
- Trade IDs are not implemented.
- Only limit orders are supported.
- Orders represent one implicit financial instrument.
- Best bid, best ask and spread displays are not implemented.
- No performance benchmarks have been measured.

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

Version numbers are planned milestones, not existing releases.
The schedule is flexible around university commitments.

## Documentation

- [Project Plan](docs/project_plan.md)
- [Algorithms](docs/algorithm.md)
- [Development Log](docs/dev_log.md)