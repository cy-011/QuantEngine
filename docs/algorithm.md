# QuantEngine Algorithms

## Add an Order

1. Check whether order storage is full.
2. Set the order side to BUY or SELL.
3. Read the price in cents.
4. Reject invalid or non-positive prices.
5. Read the quantity.
6. Reject invalid or non-positive quantities.
7. Assign the next order ID.
8. Match the incoming order against existing orders.
9. Store the incoming order with its remaining quantity.
10. Increase the order count and next order ID.
11. Display confirmation.

## Match an Order

1. Repeat while the incoming order has quantity remaining:
   a. Search existing orders.
   b. Skip filled orders and orders on the same side.
   c. Skip orders whose prices are incompatible.
   d. Select the best compatible price:
      - Lowest sell price for an incoming buy.
      - Highest buy price for an incoming sell.
   e. At equal prices, keep the earliest order.
   f. If no compatible order exists, stop matching.
   g. Set trade quantity to the smaller remaining quantity.
   h. Use the existing order's price as the trade price.
   i. Subtract the trade quantity from both orders.
   j. Display the trade.

## Display the Order Book

1. Set the active order count to zero.
2. Visit each stored order.
3. Skip orders with zero remaining quantity.
4. Count and display each active order.
5. If no active orders exist, display an empty-book message.