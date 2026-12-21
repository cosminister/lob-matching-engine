#include <iostream>
#include <vector>
#include "order_book.hpp"
#include "types.hpp"

void print_order(const Order& order) {
    std::cout << "[Order #" << order.id << "] "
              << (order.side == Side::Buy ? "BUY  " : "SELL ")
              << order.quantity << " @ " << order.price << '\n';
}

void print_trades(const std::vector<Trade>& trades) {
    for (const auto& trade : trades) {
        std::cout << "["
        << trade.buy_order_id << " | " 
        << trade.sell_order_id << " | " 
        << trade.price << " | " 
        << trade.quantity <<"] \n";
    }
}

int main() {
    std::vector<Order> incoming_orders;
    OrderBook orderbook;

    incoming_orders.reserve(10);

    incoming_orders.push_back(Order{
        .id = 1,
        .price = 10200,
        .quantity = 10,
        .side = Side::Sell,
        .type = OrderType::Limit,
        .timestamp = 1
    });

    incoming_orders.push_back(Order{
        .id = 2,
        .price = 10100,
        .quantity = 5,
        .side = Side::Sell,
        .type = OrderType::Limit,
        .timestamp = 2
    });

    incoming_orders.push_back(Order{
        .id = 3,
        .price = 9900,
        .quantity = 8,
        .side = Side::Buy,
        .type = OrderType::Limit,
        .timestamp = 3
    });

    incoming_orders.push_back(Order{
        .id = 4,
        .price = 10000,
        .quantity = 12,
        .side = Side::Buy,
        .type = OrderType::Limit,
        .timestamp = 4
    });
    incoming_orders.push_back(Order{
        .id = 5,
        .price = 10100,
        .quantity = 3,
        .side = Side::Buy,
        .type = OrderType::Limit,
        .timestamp = 5
    });
    incoming_orders.push_back(Order{
        .id = 6,
        .price = 10200,
        .quantity = 15,
        .side = Side::Buy,
        .type = OrderType::Market,
        .timestamp = 6
    });
    

    if (orderbook.cancel_order(1000)) std::cout << "SUCCESS";
    else std::cout<<"FAIL";
    
    orderbook.print_book(); 


    return 0;
}
