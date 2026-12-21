#pragma once
#include "types.hpp"
#include <list>
#include <map>
#include <functional>
#include <unordered_map>
#include <vector>



class OrderBook {
    public:
        std::vector<Trade> add_order(Order order);
        bool cancel_order(OrderId id);
        std::vector<Trade> modify_order(OrderId id, Price new_price, Quantity new_qty);
        void print_book() const;
    private:
        using OrderList = std::list<Order>;
        using AskBook = std::map<Price, OrderList>; 
        using BidBook = std::map<Price, OrderList, std::greater<Price>>;

        struct OrderLocation {
            Side side;
            Price price;
            OrderList::iterator location; 
        };

        std::unordered_map<OrderId, OrderLocation> order_lookup_;

        AskBook askbook_;
        BidBook bidbook_;
};

