#pragma once

#include <list>

#include "Types.h"

struct PriceLevel {
    // Orders at one price wait in arrival order, oldest at the front.
    std::list<Order> orders;
    Quantity total_quantity = 0;
};
