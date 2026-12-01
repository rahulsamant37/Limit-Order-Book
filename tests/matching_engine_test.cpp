#include <cstdlib>
#include <iostream>
#include <limits>

#include "../MatchingEngine.h"

void check(bool passed, const char* message) {
    if (!passed) {
        std::cerr << "Check failed: " << message << '\n';
        std::exit(1);
    }
}

void check_trade(const Trade& trade, OrderID maker, OrderID taker, Price price, Quantity quantity) {
    check(trade.maker_id == maker && trade.taker_id == taker, "order IDs in trade");
    check(trade.price == price && trade.quantity == quantity, "price and quantity in trade");
}

void price_and_time_priority() {
    MatchingEngine book(3);
    book.limit_order(1, 105, 6, Side::Sell);
    book.limit_order(9, 100, 4, Side::Sell);
    book.limit_order(2, 100, 5, Side::Sell);

    // Buy the two offers at 100 in arrival order. Leave the last 3 units bidding at 102.
    check(book.limit_order(10, 102, 12, Side::Buy), "crossing limit order accepted in a full book");
    const auto& buy_trades = book.get_recent_trades();
    check(buy_trades.size() == 2, "limit stops before the offer at 105");
    check_trade(buy_trades[0], 9, 10, 100, 4);
    check_trade(buy_trades[1], 2, 10, 100, 5);
    book.clear_trades();

    book.market_order(11, 10, Side::Sell);
    const auto& sell_trades = book.get_recent_trades();
    check(sell_trades.size() == 1, "market sell takes the remaining bid");
    check_trade(sell_trades[0], 10, 11, 102, 3);
    check(!book.cancel_order(11), "unused market quantity leaves the book");
    check(book.cancel_order(1), "offer at 105 is still waiting");
}

void cancellations_and_duplicate_ids() {
    MatchingEngine book(3);
    book.limit_order(1, 100, 5, Side::Buy);
    book.limit_order(2, 100, 6, Side::Buy);
    book.limit_order(3, 100, 7, Side::Buy);
    check(!book.limit_order(2, 95, 20, Side::Sell), "duplicate limit order rejected before matching");
    check(!book.market_order(3, 20, Side::Sell), "duplicate market order rejected before matching");
    check(book.cancel_order(2), "cancel the middle of the queue");
    check(!book.cancel_order(2), "cancel an already removed order");

    book.market_order(2, 8, Side::Sell);
    const auto& trades = book.get_recent_trades();
    check(trades.size() == 2, "only the two remaining orders trade");
    check_trade(trades[0], 1, 2, 100, 5);
    check_trade(trades[1], 3, 2, 100, 3);
    check(book.cancel_order(3), "cancel a partially filled order");
    check(!book.cancel_order(1), "a filled order has already left the book");
}

void capacity_and_price_limits() {
    MatchingEngine book(2);
    const Price low = std::numeric_limits<Price>::lowest();
    const Price high = std::numeric_limits<Price>::max();
    check(book.limit_order(1, low, 1, Side::Buy), "first price level");
    check(book.limit_order(2, high, 2, Side::Buy), "second price level");
    check(!book.limit_order(3, 100, 1, Side::Buy), "full book rejects an extra waiting order");

    book.market_order(3, 4, Side::Sell);
    const auto& trades = book.get_recent_trades();
    check(trades.size() == 2, "market sell reaches both prices");
    check_trade(trades[0], 2, 3, high, 2);
    check_trade(trades[1], 1, 3, low, 1);
    check(book.limit_order(4, 0, 1, Side::Sell), "a zero-price limit can wait in the book");
    check(book.cancel_order(4), "cancel the zero-price limit");
}

void quantity_limits() {
    MatchingEngine book(2);
    check(!book.limit_order(1, 100, 0, Side::Buy), "empty limit order rejected");
    check(!book.market_order(1, 0, Side::Buy), "empty market order rejected");
    const Quantity maximum = std::numeric_limits<Quantity>::max();
    book.limit_order(1, 100, maximum, Side::Buy);
    check(!book.limit_order(2, 100, 1, Side::Buy), "total quantity at a price must fit");
    book.market_order(2, maximum, Side::Sell);
    const auto& trades = book.get_recent_trades();
    check(trades.size() == 1, "original order survives a rejected addition");
    check_trade(trades[0], 1, 2, 100, maximum);
}

int main() {
    price_and_time_priority();
    cancellations_and_duplicate_ids();
    capacity_and_price_limits();
    quantity_limits();
    std::cout << "All matching engine checks passed.\n";
}
