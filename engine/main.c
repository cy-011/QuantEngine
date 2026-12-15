#include <stdio.h>
#include <limits.h>

#include "order.h"
#include "input.h"
#include "trade.h"
#include "order_book.h"
#include "matching_engine.h"
#include "instrument.h"

#define MAX_ORDERS 100
#define MAX_TRADES 1000

int main() {

    Order orders[MAX_ORDERS];
    // Workspce for organised views; original orders stay in arrival order.
    int buy_indices[MAX_ORDERS];
    int sell_indices[MAX_ORDERS];

    int order_count = 0;
    int next_order_id = 1;
    // Keep execution history and tradeIDs for this program run.
    Trade trades[MAX_TRADES];
    int trade_count = 0;
    int next_trade_id = 1;

    int choice = 0;

    while (choice != 8) {

        printf("\n=== QuantEngine ===\n");
        printf("1. Add buy order\n");
        printf("2. Add sell order\n");
        printf("3. View order book\n");
        printf("4. Cancel order\n");
        printf("5. View trade history\n");
        printf("6. Add market buy order\n");
        printf("7. Add market sell order\n");
        printf("8. Exit\n");

        // Read a whole-number menu choice from 1 to 8.
        InputResult result = read_int("Select a choice: ", 1, 8, &choice);

        // Exit the menu loop if input ends.
        if (result == INPUT_END) {
            break;
        }

        // Show an error and repeat the menu if input is invalid.
        if (result == INPUT_INVALID) {
            printf("Please enter a whole number from 1 to 8.\n");
            continue;
        }

        switch (choice) {
            case 1:
            case 2: {
                int instrument_id;

                // Select the instrument before reading order details.
                InputResult result = select_instrument(&instrument_id);

                if (result == INPUT_END) {
                    return 0;
                }

                // Return to the main menu after an invalid selection.
                if (result == INPUT_INVALID) {
                    break;
                }

                // Menu choice 1 is buy; choie 2 is sell
                OrderSide side = choice == 1 ? BUY : SELL;

                result = add_order(
                    side, instrument_id,
                    orders, MAX_ORDERS, &order_count, &next_order_id,
                    trades, MAX_TRADES, &trade_count, &next_trade_id
                );

                if (result == INPUT_END) {
                    return 0;
                }

                break;
            }
            
            case 3: {
                int instrument_id;

                // Select which instrument's book to display.
                InputResult result = select_instrument(&instrument_id);

                if (result == INPUT_END) {
                    return 0;
                }

                if (result == INPUT_INVALID) {
                    break;
                }

                // Rebuild this instrument's stored views and market summary.
                display_order_book(
                    orders, order_count, instrument_id,
                    buy_indices, sell_indices, MAX_ORDERS
                );

                break;
            }    

            case 4: {
                int order_id;

                // Accept a positive order ID.
                InputResult result = read_int(
                    "Enter order ID to cancel: ", 1, INT_MAX, &order_id
                );

                if (result == INPUT_END) {
                    return 0;
                }

                if (result == INPUT_INVALID) {
                    printf("Invalid order ID.\n");
                    break;
                }

                // Find the order and cancel its remaining quantity.
                cancel_order(orders, order_count, order_id);
                break;

            }      

            case 5: {
                // Display recorded executions without changing history.
                display_trade_history(trades, trade_count);
                break;
            }
            
            case 6:
            case 7: {
                int instrument_id;

                // Market orders still belong to one selected instrument.
                InputResult result = select_instrument(&instrument_id);

                if (result == INPUT_END) {
                    return 0;
                }

                if (result == INPUT_INVALID) {
                    break;
                }

                // Choice 6 buys; choice 7 sells.
                OrderSide side = choice == 6 ? BUY : SELL;

                result = add_market_order(
                    side, instrument_id,
                    orders, order_count, &next_order_id,
                    trades, MAX_TRADES, &trade_count, &next_trade_id
                );

                if (result == INPUT_END) {
                    return 0;
                }

                break;
            }

            case 8:
                printf("Exiting QuantEngine.\n");
                break;

            default:
                printf("Please choose 1 - 8.\n");
        }
    }

    return 0;
}