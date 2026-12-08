#include <stdio.h>
#include <limits.h>

#include "order.h"
#include "input.h"
#include "matching_engine.h"

#define MAX_ORDERS 100

int main() {

    Order orders[MAX_ORDERS];
    int order_count = 0;
    int next_order_id = 1;


    int choice = 0;

    while (choice != 5) {

        printf("\n=== QuantEngine ===\n");
        printf("1. Add buy order\n");
        printf("2. Add sell order\n");
        printf("3. View order book\n");
        printf("4. Cancel order\n");
        printf("5. Exit\n");

        // Read a whole-number menu choice from 1 to 4.
        InputResult result = read_int("Select a choice: ", 1, 5, &choice);

        // Exit the menu loop if input ends.
        if (result == INPUT_END) {
            break;
        }

        // Show an error and repeat the menu if input is invalid.
        if (result == INPUT_INVALID) {
            printf("Please enter a whole number from 1 to 5.\n");
            continue;
        }

        switch (choice) {
            case 1: {
                
                InputResult result = add_order(
                    BUY, orders, MAX_ORDERS, 
                    &order_count, &next_order_id
                );

                if (result == INPUT_END) {
                    return 0;
                }

                break;
            }

            case 2: {
              
                InputResult result = add_order(
                    SELL, orders, MAX_ORDERS, 
                    &order_count, &next_order_id
                );

                if (result == INPUT_END) {
                    return 0;
                }
                break;
            }
            
            case 3: {
                // Handle an empty order book.
                if (order_count == 0) {
                    printf("No orders in the order book.\n");
                    break;
                }
                printf("\n=== Order Book ===\n");

                int active_count = 0;

                // Visit each stored order.
                for (int i = 0; i < order_count; i++) {

                    // Hide orders that have been completely filled.
                    if (orders[i].quantity == 0) {
                        continue;
                    }

                    active_count++;

                    printf("ID: %d | ", orders[i].id);

                    // Display each order's side.
                    if (orders[i].side == BUY) {
                        printf("BUY");                       
                    } else {
                        printf("SELL");
                    }

                    // Convert whole cents into dollars and cents.
                    printf(" | Price: $%d.%02d | Quantity: %d\n", 
                            orders[i].price_cents / 100,
                            orders[i].price_cents % 100,
                            orders[i].quantity);
                }

                // This also handles an empty book before any orders are added.
                if (active_count == 0) {
                    printf("No active orders in the book.\n");
                }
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
            case 5:
                printf("Exiting QuantEngine.\n");
                break;

            default:
                printf("Please choose 1, 2, 3, 4, or 5.\n");
        }
    }

    return 0;
}