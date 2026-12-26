#include <cstddef>
#include <cstdint>
#include <numeric>
#include <random>
#include <iostream>
#include "order_book.hpp"
#include "types.hpp"
#include <vector>
#include <chrono>
#include <algorithm>

enum class CmdType {AddLimit, AddMarket, Cancel, Modify};
struct Command {
    CmdType type;
    Order order;
    OrderId target_id;
    Price new_price;
    Quantity new_qty;
};

std::vector<Command> generate_workload(size_t count, uint32_t seed = 1105) {

    std::mt19937 rng(seed);
    std::uniform_int_distribution<int> action_dist(0, 99);
    std::uniform_int_distribution<Price> price_dist(9950, 10050); 
    std::uniform_int_distribution<int> side_dist(0, 1); //buy : 0, sell : 1
    std::uniform_int_distribution<Quantity> qty_dist(1, 50);

    int action, side;
    Order order;
    Price price;
    Quantity quantity; 
    OrderId currentId = 1, targetId;
    std::vector<Command> workload;
    workload.reserve(count);

    for (size_t i = 1; i <= count; i++) {
        action = action_dist(rng);
        if (currentId ==  1 || action < 65) {
            price = price_dist(rng);
            quantity = qty_dist(rng);
            side = side_dist(rng);
            order = Order{currentId++, price, quantity, (side == 0)?Side::Buy:Side::Sell, OrderType::Limit, static_cast<uint64_t>(i)};
            workload.emplace_back(CmdType::AddLimit, order, 0, 0, 0);
        } else if (action < 70) {
            quantity = qty_dist(rng);
            side = side_dist(rng);
            order = Order{currentId++, 0, quantity, (side == 0)?Side::Buy:Side::Sell, OrderType::Market, static_cast<uint64_t>(i)};
            workload.emplace_back(CmdType::AddMarket, order, 0, 0, 0); 
        } else if (action < 95) {
            std::uniform_int_distribution<OrderId> id_dist(1, currentId - 1);
            targetId = id_dist(rng);
            workload.emplace_back(CmdType::Cancel, Order{}, targetId, 0, 0);
        } else {
            std::uniform_int_distribution<OrderId> id_dist(1, currentId - 1); 
            targetId = id_dist(rng);
            price = price_dist(rng);
            quantity = qty_dist(rng);
            workload.emplace_back(CmdType::Modify, Order{}, targetId, price, quantity);
        }
    }


    return workload;  
}

inline void execute_command(OrderBook& book, const Command& command, size_t& total_trades, size_t& cancelled, std::vector<Trade> trades_buffer) {
    if (command.type == CmdType::AddLimit || command.type == CmdType::AddMarket) {
        book.add_order(command.order, trades_buffer);
        total_trades += trades_buffer.size();
    } else if (command.type == CmdType::Cancel) {
        if (book.cancel_order(command.target_id)) cancelled++;
    } else if (command.type == CmdType::Modify) {
        book.modify_order(command.target_id, command.new_price, command.new_qty, trades_buffer); 
        total_trades += trades_buffer.size();
    }
}

int main() {
    const size_t warmup_ops = 10000;
    const size_t bench_ops = 200000;
    auto workload = generate_workload(warmup_ops + bench_ops);
    
    OrderBook orderbook;
    size_t total_trades;
    size_t cancelled;
    total_trades = 0;
    cancelled = 0; 

    std::vector<Trade> trades_buffer;
    trades_buffer.reserve(1024);
    //Warm up
    for (size_t i = 0; i < warmup_ops; i++) {
        execute_command(orderbook, workload[i], total_trades, cancelled, trades_buffer);
    }

    std::vector<int64_t> latencies;
    latencies.reserve(bench_ops);

    total_trades = 0;
    cancelled = 0; 

    auto total_start = std::chrono::steady_clock::now();
    
    for (size_t i = warmup_ops; i < warmup_ops + bench_ops; i++) {
        auto t0 = std::chrono::steady_clock::now();
        execute_command(orderbook, workload[i], total_trades, cancelled, trades_buffer);
        auto t1 = std::chrono::steady_clock::now();
        latencies.push_back(std::chrono::duration_cast<std::chrono::nanoseconds>(t1 - t0).count());
    }
    auto total_end = std::chrono::steady_clock::now();

    std::sort(latencies.begin(), latencies.end());
    auto total_time_ms = std::chrono::duration<double, std::milli>(total_end - total_start).count();
    auto total_time_sec = std::chrono::duration<double>(total_end - total_start).count();
    size_t n = latencies.size();

    std::cout << "TOTAL TIME(ms) : " << total_time_ms << "\n"
    << "THROUGHPUT(ops/sec) : " <<  n / total_time_sec << "\n"
    << "AVERAGE(ns) : " << std::accumulate(latencies.begin(), latencies.end(), 0LL) / n <<  "\n"
    << "p50(ns) : " << latencies[static_cast<size_t>(n * 0.50)] << "\n"
    << "p99(ns) : " << latencies[static_cast<size_t>(n * 0.99)] << "\n"
    << "p999(ns) : " << latencies[static_cast<size_t>(n * 0.999)] << "\n"
    << "MAX : " << latencies.back() << "\n" << "----------\n"
    << "Total trades : " << total_trades << "\n" 
    << "Cancelled : " << cancelled << "\n";

}




