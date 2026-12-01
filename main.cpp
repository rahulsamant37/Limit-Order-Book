#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "MatchingEngine.h"

void show_result(MatchingEngine& book) {
    for (const Trade& trade : book.get_recent_trades()) {
        std::cout << "  Trade of " << trade.quantity << " at " << trade.price
                  << " between resting order #" << trade.maker_id
                  << " and incoming order #" << trade.taker_id << '\n';
    }
    book.clear_trades();
    book.print_visual();
}

void run_demo() {
    MatchingEngine book(100);
    std::cout << "Limit order book demo\n";

    std::cout << "\n1. Order #1 offers to buy 50 units at 100.\n";
    book.limit_order(1, 100, 50, Side::Buy);
    show_result(book);

    std::cout << "\n2. Order #2 offers to buy 100 units at 95.\n";
    book.limit_order(2, 95, 100, Side::Buy);
    show_result(book);

    std::cout << "\n3. Order #3 offers to sell 75 units at 105.\n";
    book.limit_order(3, 105, 75, Side::Sell);
    show_result(book);

    const Quantity market_sell_quantity = 30;
    std::cout << "\n4. Order #4 sells " << market_sell_quantity << " units at the best available price.\n";
    book.market_order(4, market_sell_quantity, Side::Sell);
    show_result(book);

    std::cout << "\n5. Order #5 offers to sell 40 units at 98 or higher.\n";
    book.limit_order(5, 98, 40, Side::Sell);
    show_result(book);

    std::cout << "\n6. Cancel the rest of order #5.\n";
    book.cancel_order(5);
    show_result(book);
}

void run_benchmark() {
    constexpr std::size_t operation_count = 1'000'000;
    MatchingEngine book(operation_count);
    std::mt19937 generator(42); // Repeat the same workload on each run.
    std::uniform_int_distribution<int> actions(0, 9);
    std::uniform_int_distribution<Price> prices(9900, 10100);
    std::uniform_int_distribution<Quantity> quantities(1, 100);

    using Clock = std::chrono::steady_clock;
    std::vector<long long> latencies;
    latencies.reserve(operation_count);
    std::size_t trade_count = 0;

    const auto start = Clock::now();
    for (OrderID id = 1; id <= operation_count; ++id) {
        const int action = actions(generator);
        const Price price = prices(generator);
        const Quantity quantity = quantities(generator);
        const Side side = (id % 2 == 0) ? Side::Buy : Side::Sell;

        const auto before = Clock::now();
        if (action == 0) {
            book.cancel_order(id > 10 ? id - 10 : 0);
        } else if (action == 1) {
            book.market_order(id, quantity, side);
        } else {
            book.limit_order(id, price, quantity, side);
        }
        const auto after = Clock::now();
        latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(after - before).count());

        trade_count += book.get_recent_trades().size();
        book.clear_trades();
    }
    const double seconds = std::chrono::duration<double>(Clock::now() - start).count();
    const double mean_ns = std::accumulate(latencies.begin(), latencies.end(), 0.0) / operation_count;
    std::sort(latencies.begin(), latencies.end());

    std::cout << std::fixed << std::setprecision(2)
              << "Limit order book benchmark\n"
              << "Operations       " << operation_count << '\n'
              << "Trades           " << trade_count << '\n'
              << "Elapsed time     " << seconds << " s\n"
              << "Throughput       " << operation_count / seconds / 1e6 << " million operations/s\n"
              << "Mean latency     " << mean_ns << " ns\n"
              << "p50 latency      " << latencies[operation_count / 2 - 1] << " ns\n"
              << "p99 latency      " << latencies[operation_count * 99 / 100 - 1] << " ns\n"
              << "p99.9 latency    " << latencies[operation_count * 999 / 1000 - 1] << " ns\n";

    std::cout << "\nBest 10 price levels on each side\n";
    book.print_visual(10);
}

int main(int argc, char** argv) {
    const std::string mode = (argc == 1) ? "benchmark" : argv[1];
    if (argc <= 2 && mode == "benchmark") {
        run_benchmark();
    } else if (argc == 2 && mode == "demo") {
        run_demo();
    } else {
        std::cerr << "Usage: " << argv[0] << " [demo|benchmark]\n";
        return 1;
    }
}
