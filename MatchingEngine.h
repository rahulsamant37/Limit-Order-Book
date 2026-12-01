#pragma once

#include <algorithm>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <iterator>
#include <limits>
#include <list>
#include <map>
#include <optional>
#include <unordered_map>
#include <vector>

#include "PriceLevel.h"

class MatchingEngine {
public:
    explicit MatchingEngine(std::size_t max_orders) : max_orders_(max_orders) {}

    // Each entry in open_orders_ points into this book's own queues.
    MatchingEngine(const MatchingEngine&) = delete;
    MatchingEngine& operator=(const MatchingEngine&) = delete;

    bool limit_order(OrderID id, Price price, Quantity quantity, Side side) {
        if (quantity == 0 || open_orders_.count(id) != 0) {
            return false;
        }

        const Quantity remaining = match(id, quantity, side, price);
        if (remaining == 0) {
            return true;
        }
        return add_to_book({id, price, remaining, side});
    }

    bool market_order(OrderID id, Quantity quantity, Side side) {
        if (quantity == 0 || open_orders_.count(id) != 0) {
            return false;
        }

        match(id, quantity, side, std::nullopt); // A market order has no price limit.
        return true;
    }

    bool cancel_order(OrderID id) {
        auto entry = open_orders_.find(id);
        if (entry == open_orders_.end()) {
            return false;
        }

        auto order = entry->second;
        auto& levels = (order->side == Side::Buy) ? bids_ : asks_;
        auto level = levels.find(order->price);
        level->second.total_quantity -= order->quantity;
        level->second.orders.erase(order);
        open_orders_.erase(entry);
        if (level->second.orders.empty()) {
            levels.erase(level);
        }
        return true;
    }

    const std::vector<Trade>& get_recent_trades() const { return trades_; }
    void clear_trades() { trades_.clear(); }
    void print_visual(int depth = 5) const;

private:
    Quantity match(OrderID id, Quantity remaining, Side side, std::optional<Price> limit_price) {
        auto& opposite = (side == Side::Buy) ? asks_ : bids_;
        while (remaining > 0 && !opposite.empty()) {
            // Prices are sorted low to high. Buy at the lowest ask, sell at the highest bid.
            auto best = (side == Side::Buy) ? opposite.begin() : std::prev(opposite.end());
            const Price price = best->first;
            if (limit_price.has_value()) {
                const bool within_limit = (side == Side::Buy) ? price <= *limit_price : price >= *limit_price;
                if (!within_limit) {
                    break;
                }
            }

            PriceLevel& level = best->second;
            Order& maker = level.orders.front();
            const Quantity fill = std::min(remaining, maker.quantity);
            trades_.push_back({maker.id, id, price, fill});
            remaining -= fill;
            maker.quantity -= fill;
            level.total_quantity -= fill;

            if (maker.quantity == 0) {
                open_orders_.erase(maker.id);
                level.orders.pop_front();
                if (level.orders.empty()) {
                    opposite.erase(best);
                }
            }
        }
        return remaining;
    }

    bool add_to_book(const Order& order) {
        if (open_orders_.size() == max_orders_) {
            return false;
        }

        auto& levels = (order.side == Side::Buy) ? bids_ : asks_;
        PriceLevel& level = levels[order.price];
        if (order.quantity > std::numeric_limits<Quantity>::max() - level.total_quantity) {
            return false;
        }

        try {
            auto& position = open_orders_[order.id];
            position = level.orders.insert(level.orders.end(), order);
        } catch (...) {
            // If storage runs out, discard the unfinished entry.
            open_orders_.erase(order.id);
            if (level.orders.empty()) {
                levels.erase(order.price);
            }
            throw;
        }
        level.total_quantity += order.quantity;
        return true;
    }

    std::size_t max_orders_;
    std::map<Price, PriceLevel> bids_;
    std::map<Price, PriceLevel> asks_;
    // A list iterator remembers an order's position, even when its neighbors change.
    std::unordered_map<OrderID, std::list<Order>::iterator> open_orders_;
    std::vector<Trade> trades_;
};

inline void MatchingEngine::print_visual(int depth) const {
    std::cout << "\n   Bid qty  Bid price | Ask price  Ask qty\n";
    auto bid = bids_.rbegin();
    auto ask = asks_.begin();
    for (int row = 0; row < depth && (bid != bids_.rend() || ask != asks_.end()); ++row) {
        if (bid != bids_.rend()) {
            std::cout << std::setw(10) << bid->second.total_quantity << ' ' << std::setw(10) << bid->first;
            ++bid;
        } else {
            std::cout << std::setw(21) << "";
        }
        std::cout << " | ";
        if (ask != asks_.end()) {
            std::cout << std::setw(9) << ask->first << ' ' << std::setw(8) << ask->second.total_quantity;
            ++ask;
        }
        std::cout << '\n';
    }
    if (bids_.empty() && asks_.empty()) {
        std::cout << "   (empty book)\n";
    }
}
