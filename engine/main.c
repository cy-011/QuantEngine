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

    while (choice != 4) {

        printf("\n=== QuantEngine ===\n");
        printf("1. Add buy order\n");
        printf("2. Add sell order\n");
        printf("3. View order book\n");
        printf("4. Exit\n");

        // Read a whole-number menu choice from 1 to 4.
        InputResult result = read_int("Select a choice: ", 1, 4, &choice);

        // Exit the menu loop if input ends.
        if (result == INPUT_END) {
            break;
        }

        // Show an error and repeat the menu if input is invalid.
        if (result == INPUT_INVALID) {
            printf("Please enter a whole number from 1 to 4.\n");
            continue;
        }

        switch (choice) {
            case 1: {
                if (order_count >= MAX_ORDERS) {
                    printf("Order storage is full.\n");
                    break;
                }

                // Create an order and set its side to BUY.
                Order new_order;
                new_order.side = BUY;

                // Accept a positive price that fits in an int.
                InputResult price_result = read_int(
                        "Enter price in cents (1050 = $10.50): ", 
                        1, INT_MAX, &new_order.price_cents);

                if (price_result == INPUT_END) {
                    return 0;
                }

                if (price_result == INPUT_INVALID) {
                    printf("Invalid price. Order was not added.\n");
                    break;
                }

                // Accept a positive quantity that fits in an int.
                InputResult quantity_result = read_int(
                        "Enter quantity: ", 
                        1, INT_MAX, &new_order.quantity);

                if (quantity_result == INPUT_END) {
                    return 0;
                }

                if (quantity_result == INPUT_INVALID) {
                    printf("Invalid quantity. Order was not added.\n");
                    break;
                }
            
                new_order.id = next_order_id; // Assign an ID only after both inputs pass validation.

                match_order(&new_order, orders, order_count); // Match Existing orders before storing this order
                orders[order_count] = new_order; // Store the order with its remaining quantity.

                // Update the stored order count and preapre the next ID.
                order_count++;
                next_order_id++;

                printf("Buy order added. ID: %d\n", new_order.id);
                break;
            }

            case 2: {
                if (order_count >= MAX_ORDERS) {
                    printf("Order storage is full.\n");
                    break;
                }

                // Create an order and set its side to SELL.
                Order new_order;
                new_order.side = SELL;

                // Accept a positive price that fits in an int.
                InputResult price_result = read_int(
                        "Enter price in cents (1050 = $10.50): ", 
                        1, INT_MAX, &new_order.price_cents);

                if (price_result == INPUT_END) {
                    return 0;
                }

                if (price_result == INPUT_INVALID) {
                    printf("Invalid price. Order was not added.\n");
                    break;
                }

                // Accept a positive quantity that fits in an int.
                InputResult quantity_result = read_int(
                        "Enter quantity: ", 
                        1, INT_MAX, &new_order.quantity);

                if (quantity_result == INPUT_END) {
                    return 0;
                }

                if (quantity_result == INPUT_INVALID) {
                    printf("Invalid quantity. Order was not added.\n");
                    break;
                }
            
                new_order.id = next_order_id; // Assign an ID only after both inputs pass validation.

                match_order(&new_order, orders, order_count); // Match Existing orders before storing this order
                orders[order_count] = new_order; // Store the order with its remaining quantity.

                // Update the stored order count and preapre the next ID.
                order_count++;
                next_order_id++;

                printf("Sell order added. ID: %d\n", new_order.id);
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
            case 4:
                printf("Exiting QuantEngine.\n");
                break;

            default:
                printf("Please choose 1, 2, 3, or 4.\n");
        }
    }

    return 0;
}