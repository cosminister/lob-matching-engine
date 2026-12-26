#pragma once
#include "types.hpp"
#include "order_pool.hpp"
#include <map>
#include <functional>
#include <unordered_map>
#include <vector>



class OrderBook {
    public:
        void add_order(Order order, std::vector<Trade>& out_trades);
        void modify_order(OrderId id, Price new_price, Quantity new_qty, std::vector<Trade>& out_trades);

        std::vector<Trade> add_order(Order order);
        bool cancel_order(OrderId id);
        std::vector<Trade> modify_order(OrderId id, Price new_price, Quantity new_qty);
        void print_book() const;
    private:
        using OrderList = PriceLevel;

        using AskBook = std::map<Price, OrderList>; 
        using BidBook = std::map<Price, OrderList, std::greater<Price>>;

        // struct OrderLocation {
        //     Side side;
        //     Price price;
        //     OrderList::iterator location; 
        // };
        
        OrderPool pool_;
        std::unordered_map<OrderId, OrderNode*> order_lookup_;

        AskBook askbook_;
        BidBook bidbook_;
};

