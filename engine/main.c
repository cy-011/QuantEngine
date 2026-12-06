#include <stdio.h>
#include "order.h"

int main() {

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
            case 1:
                printf("Add buy order selected.\n");
                break;
            
            case 2:
                printf("Add sell order selected.\n");
                break;
            
            case 3:
                printf("view order book selected.\n");
                break;
            
            case 4:
                printf("Exiting QuantEngine.\n");
                break;

            default:
                printf("Please choose 1, 2, 3, or 4.\n");
        }
    }

   


    return 0;
}