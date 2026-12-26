#include "order_book.hpp"
#include "types.hpp"
#include <iostream>
#include <algorithm>
#include <iterator>
#include <vector>

std::vector<Trade> OrderBook::add_order(Order order) {
    std::vector<Trade> trades;
    add_order(order, trades);
    return trades;
}

void OrderBook::add_order(Order order, std::vector<Trade>& out_trades) { //Zero-heap allocation version
    out_trades.clear();
    if (order.side == Side::Buy) { 
        while (order.quantity > 0 && !askbook_.empty()) {
            auto best_ask = askbook_.begin();
            if (order.type == OrderType::Limit && order.price < best_ask->first) {
                break; // No match
            }
            auto& ask_orders = best_ask->second;
            auto& ask_order = ask_orders.front();
            Quantity traded_qty = std::min(order.quantity, ask_order.quantity);
            out_trades.emplace_back(Trade {
                order.id,
                ask_order.id,
                ask_order.price,
                traded_qty
            });
            
            order.quantity -= traded_qty;
            ask_order.quantity -= traded_qty;
            if (ask_order.quantity == 0) {
                order_lookup_.erase(ask_order.id);
                ask_orders.pop_front();
                if (ask_orders.empty()) {
                    askbook_.erase(best_ask);
                }
            }
           
        }
        if (order.type == OrderType::Limit && order.quantity > 0) {
            auto& orders = bidbook_[order.price]; 
            orders.push_back(order);
            order_lookup_.try_emplace(order.id, order.side, order.price, std::prev(orders.end()));
        }
    } else {
        while (order.quantity > 0 && !bidbook_.empty()) {
            auto best_bid = bidbook_.begin();
            if (order.type == OrderType::Limit && order.price > best_bid->first) {
                break; // No match
            }
            auto& bid_orders = best_bid->second;
            auto& bid_order = bid_orders.front();
            Quantity traded_qty = std::min(order.quantity, bid_order.quantity);
            out_trades.emplace_back(Trade {
                bid_order.id,
                order.id,
                bid_order.price,
                traded_qty
            });

            order.quantity -= traded_qty;
            bid_order.quantity -= traded_qty;
            if (bid_order.quantity == 0) {
                order_lookup_.erase(bid_order.id);
                bid_orders.pop_front();
                if (bid_orders.empty()) {
                    bidbook_.erase(best_bid);
                    
                }
            }
        }
        if (order.type == OrderType::Limit && order.quantity > 0) {
            auto& orders = askbook_[order.price]; 
            orders.push_back(order);
            order_lookup_.try_emplace(order.id, order.side, order.price, std::prev(orders.end()));
        }
    }
}

bool OrderBook::cancel_order(OrderId id) {
    auto it = order_lookup_.find(id);
    if (it == order_lookup_.end()) return false;
    OrderLocation orderloc = it->second;
    if (orderloc.side == Side::Buy) {
        OrderList& list = bidbook_.find(orderloc.price)->second;
        list.erase(orderloc.location);
        if (list.empty()) bidbook_.erase(orderloc.price);
    } else {
        OrderList& list = askbook_.find(orderloc.price)->second;
        list.erase(orderloc.location);
        if (list.empty()) askbook_.erase(orderloc.price); 
    }
    order_lookup_.erase(it);
    return true; 
}

std::vector<Trade> OrderBook::modify_order(OrderId id,  Price new_price, Quantity new_qty) {
    std::vector<Trade> trades;
    modify_order(id, new_price, new_qty, trades);
    return trades;
      
}

void OrderBook::modify_order(OrderId id, Price new_price, Quantity new_qty, std::vector<Trade>& out_trades) {
    out_trades.clear();
    auto it = order_lookup_.find(id);
    if (it == order_lookup_.end()) return;
    if (new_qty == 0) {
        cancel_order(id); return;
    }
    const auto& orderloc = it->second;
    Price old_price = orderloc.price;
    Quantity old_qty = orderloc.location->quantity;
    if (new_price == old_price && new_qty <= old_qty) {
        orderloc.location->quantity = new_qty;
        return;
    } 
    Order modified = *(orderloc.location);
    cancel_order(id);
    modified.price = new_price;
    modified.quantity = new_qty;
    add_order(modified, out_trades); 
}

void OrderBook::print_book() const {
    std::cout << "=== ORDER BOOK === \n" 
        << "[ASKS]\n";
    for (auto it = askbook_.rbegin(); it != askbook_.rend(); ++it) {
        
        Quantity total = 0; 
        for (auto const& order : it->second) {
            total += order.quantity;
        }

        std::cout << it->first << " | qty: " << total << " (" << it->second.size() << " orders)\n";

    }
    std::cout << "[BIDS]\n";
    for (const auto& [price, orders] : bidbook_) {
        Quantity total = 0; 
        for (auto const& order : orders) {
            total += order.quantity;
        }

        std::cout << price << " | qty: " << total << " (" << orders.size() << " orders)\n";

    }
}