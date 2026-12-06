# QuantEngine

A limit order book and matching engine written in C.
Built as a learning and portfolio project.

## Current Features

- Command-line menu for buy and sell limit orders
- Unique order IDs
- Prices represented integer cents
- Basic price and quantity validation
- Orders stored in memory
- Matching using price priority, then arrival order
- Full and partial fills
- Trade output and active order display 

## Matching Rules

A trade can occur when the buy limit price is at least
the sell limit price.

- Incoming buys match the lowest available sell price first.
- Incoming sells match the highest available buy price first.
- Orders at the same price are matched in arrival order.
- Trades execute at the existing order's price.
- Unfilled quantities remain available for future trades.

## Requirements

- Clang with C11 support
- Make

## Build and Run

Run these commands from the project folder:

```bash
make
make run
```
Remove the compiled executable:

```bash
make clean
```

## Usage

1. Select a menu option.
2. Enter the price in cents: 1050 means $10.50.
3. Enter a positive integer quantity.
4. Select option 3 to view active orders.
5. Select option 4 to exit.

## Example

An existing sell order offers 6 units at $10.00.
An incoming buy order requests 10 units at a limit of $10.50.

The engine trades 6 units at $10.00.
The buy order remains with 4 units available.

## Project Files

| Path | Purpose |
|---|---|
| `engine/main.c` | Menu, input, storage, and order display |
| `engine/matching_engine.c` | Matching and trade execution |
| `include/order.h` | Order structure and side definitions |
| `include/matching_engine.h` | Matching function declaration |
| `docs/project_plan.md` | Phase 1 objectives and checklist |
| `Makefile` | Build, run, and clean commands |

## Current Limitations

- Orders are lost when the program exits.
- Storage is limited to 100 accepted orders per run.
- Filled orders still occupy storage slots.
- Input validation does not yet reject every malformed
  or out-of-range numeric input.
- Trades are printed but are not saved as trade history.
- Order cancellation and modification are not implemented.

## Manual Checks

Matching was checked manually for:

- Full and partial fills
- Incompatible prices
- Incoming buy and sell orders
- Best price priority
- Arrival priority at equal prices
- Matching across multiple price levels
- Orders on the same side remaining unmatched