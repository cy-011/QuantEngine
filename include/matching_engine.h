#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include "order.h"


// Match an incoming order against existing order
// Update the remaining quantities on both sides.
void match_order(Order *incoming, Order orders[], int order_count);

#endif