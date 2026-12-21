#pragma once
#include <cstdint>

using OrderId   = uint64_t;
using Price     = int64_t;   
using Quantity  = uint32_t;
using Timestamp = uint64_t;

enum class Side : uint8_t {
    Buy,
    Sell
};

enum class OrderType : uint8_t {
    Limit,
    Market
};

struct Order {
    OrderId id;
    Price price;
    Quantity quantity;
    Side side;
    OrderType type;
    Timestamp timestamp;
};

struct Trade {
    OrderId buy_order_id;
    OrderId sell_order_id;
    Price price;
    Quantity quantity;
};