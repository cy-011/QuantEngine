#include <stdio.h>
#include "order.h"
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

        printf("Select a choice: ");
        int result = scanf("%d", &choice);

        if (result == EOF) {
            break;
        }

        if (result != 1) {
            int ch;
            while ((ch = getchar()) != '\n' && ch != EOF) {
                // Discard invalid input.
            }

            printf("Please enter a number from 1 to 4.\n");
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

                // Read the limit price as a whole number of cents.
                printf("Enter price in cents (1050 = $10.50): ");
                int price_result = scanf("%d", &new_order.price_cents);

                if (price_result == EOF) {
                    return 0;
                }

                if (price_result != 1 || new_order.price_cents <= 0) {
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF) {
                    }

                    printf("Invalid price. Order was not added.\n");
                    break;
                }

                // Read the numuber of units the user wants to buy.
                printf("Enter quantity: ");
                int quantity_result = scanf("%d", &new_order.quantity);
                
                if (quantity_result == EOF) {
                    return 0;
                }

                if (quantity_result != 1 || new_order.quantity <= 0) {
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF) {
                    }

                    printf("Invalid quantity. Order was not added.\n");
                    break;
                }
            
                new_order.id = next_order_id; // Assign an ID only after both inputs pass validation.
                orders[order_count] = new_order; // Copy the order into the next available array position.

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

                // Read the limit price as a whole number of cents.
                printf("Enter price in cents (1050 = $10.50): ");
                int price_result = scanf("%d", &new_order.price_cents);

                if (price_result == EOF) {
                    return 0;
                }

                if (price_result != 1 || new_order.price_cents <= 0) {
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF) {
                    }

                    printf("Invalid price. Order was not added.\n");
                    break;
                }

                // Read the numuber of units the user wants to buy.
                printf("Enter quantity: ");
                int quantity_result = scanf("%d", &new_order.quantity);
                
                if (quantity_result == EOF) {
                    return 0;
                }

                if (quantity_result != 1 || new_order.quantity <= 0) {
                    int ch;
                    while ((ch = getchar()) != '\n' && ch != EOF) {
                    }

                    printf("Invalid quantity. Order was not added.\n");
                    break;
                }
            
                new_order.id = next_order_id; // Assign an ID only after both inputs pass validation.
                orders[order_count] = new_order; // Copy the order into the next available array position.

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