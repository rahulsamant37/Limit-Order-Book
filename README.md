# Limit order book in C++

An order book keeps track of people waiting to buy or sell one item. A buy offer is a **bid**, and a sell offer is an **ask**. This program matches incoming orders with those offers and shows the trades they make. Prices are whole-number ticks and quantities count units.

## Run the demo

From the project folder, build with a C++17 compiler and run the example.

```sh
mkdir -p build
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic main.cpp -o build/order_book
./build/order_book demo
```

The demo prints the book after each request, with the highest bid and lowest ask on the top row. When several orders are waiting at the same price, the one that arrived first trades first.

## Follow one trade

In step 4, order #4 is a **market order** to sell 30 units. It takes the best available bid. Order #1 was waiting to buy 50 at 100, so 30 trade at 100 and 20 remain on that bid.

In step 5, order #5 is a **limit order** to sell 40 units for at least 98. It sells 20 at 100, the price offered by the waiting buyer. The next buyer offers 95, so the other 20 units of order #5 wait at 98. Step 6 cancels them. A market order would discard any quantity it could not fill.

Try changing `market_sell_quantity` in step 4 from 30 to 60 units. Predict which two bids it will reach, then rebuild and check the trade lines.

## Read the code

1. Start at `run_demo()`. Each numbered step makes one request and shows the result. [main.cpp](main.cpp)
2. Look at `Order` and `Trade`. In a trade, the **maker** is the order that was waiting and the **taker** is the incoming order. [Types.h](Types.h)
3. Each price level holds a `std::list` of waiting orders and their total quantity. New orders join the back of the list. [PriceLevel.h](PriceLevel.h)
4. Follow `limit_order()` into `match()`. Two sorted maps hold the bid and ask prices. Matching takes the front order at the best eligible price. A lookup table remembers each open order's position in its list so it can be canceled by ID. [MatchingEngine.h](MatchingEngine.h)

The earlier object-pool experiment is a separate file for anyone interested in memory reuse. [ObjectPool.h](ObjectPool.h)

## Book rules

- `MatchingEngine book(100)` has room for 100 waiting orders across both sides. A full book can still make trades.
- Order requests return `true` when accepted. A zero quantity or an ID already waiting in the book returns `false`. A limit order also needs room for any remainder, and the total quantity at its price must fit in a `Quantity`.
- `cancel_order(id)` returns `true` if it removed an order. Its ID can be used again after cancellation or a full fill.
- `get_recent_trades()` lists trades in execution order. `clear_trades()` clears that history.

## Check your changes

After creating the build folder, compile and run the checks. They exercise price and arrival priority, partial fills, cancellations, and book limits.

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic tests/matching_engine_test.cpp -o build/book_tests
./build/book_tests
```

## Run the benchmark

```sh
./build/order_book benchmark
```

Running with no argument also starts the benchmark. It uses a fixed random seed for one million limit, market, and cancel requests. Throughput covers the whole loop, including generating the requests. The latency figures time each book operation. For example, p99 is the time within which 99% of the operations finished.
