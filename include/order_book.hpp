#pragma once
#include "types.hpp"
#include "order_pool.hpp"
#include <vector>



class OrderBook {
    public:

        explicit OrderBook(Price max_price = 20000, size_t max_orders = 300000)
        : max_price_(max_price),
          best_bid_(0),
          best_ask_(max_price + 1),
          pool_(max_orders),
          order_lookup_(max_orders + 1, nullptr),
          askbook_(max_price + 1),
          bidbook_(max_price + 1) {}

        void add_order(Order order, std::vector<Trade>& out_trades);
        void modify_order(OrderId id, Price new_price, Quantity new_qty, std::vector<Trade>& out_trades);

        std::vector<Trade> add_order(Order order);
        bool cancel_order(OrderId id);
        std::vector<Trade> modify_order(OrderId id, Price new_price, Quantity new_qty);
        void print_book() const;
    private:
        using OrderList = PriceLevel;
        using AskBook = std::vector<PriceLevel>; 
        using BidBook = std::vector<PriceLevel>;

        Price max_price_;
        Price best_bid_;
        Price best_ask_;

        OrderPool pool_;

        std::vector<OrderNode*> order_lookup_;

        AskBook askbook_;
        BidBook bidbook_;
};

