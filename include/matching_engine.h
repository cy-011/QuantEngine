#ifndef MATCHING_ENGINE_H
#define MATCHING_ENGINE_H

#include "order.h"
#include "trade.h"

typedef enum {
    MATCH_COMPLETE,        // Filled, or no compatible order remains.
    MATCH_TRADE_CAPACITY   // Another execution could not be recorded 
} MatchResult;

// Match the incoming order and record every execution before
// Changing quantities. Preserve earlier trades if capacity is reached.
MatchResult match_order(
    Order *incoming,
    Order orders[],
    int order_count,
    Trade trades[],
    int trade_capacity,
    int *trade_count,
    int *next_trade_id
);

#endif