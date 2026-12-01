#pragma once

#include <cstdint>

using OrderID = std::uint64_t;
using Price = std::int64_t;
using Quantity = std::uint64_t;

enum class Side { Buy, Sell };

struct Order {
    OrderID id;
    Price price;
    Quantity quantity;
    Side side;
};

// The maker was already waiting. The taker is the incoming order.
struct Trade {
    OrderID maker_id;
    OrderID taker_id;
    Price price;
    Quantity quantity;
};
