#include "order_book.hpp"
#include "order_pool.hpp"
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
            OrderNode* ask_order = ask_orders.head;
            Quantity traded_qty = std::min(order.quantity, ask_order->order.quantity);
            out_trades.emplace_back(Trade {
                order.id,
                ask_order->order.id,
                ask_order->order.price,
                traded_qty
            });
            
            order.quantity -= traded_qty;
            ask_order->order.quantity -= traded_qty;
            if (ask_order->order.quantity == 0) {
                ask_orders.remove(ask_order);
                order_lookup_.erase(ask_order->order.id);
                pool_.deallocate(ask_order);
                if (ask_orders.empty()) {
                    askbook_.erase(best_ask);
                }
            }
           
        }
        if (order.type == OrderType::Limit && order.quantity > 0) {
            auto& orders = bidbook_[order.price]; 
            OrderNode* node = pool_.allocate();
            node->order = order;
            orders.push_back(node);
            order_lookup_[order.id] = node;

        }
    } else {
        while (order.quantity > 0 && !bidbook_.empty()) {
            auto best_bid = bidbook_.begin();
            if (order.type == OrderType::Limit && order.price > best_bid->first) {
                break; // No match
            }
            auto& bid_orders = best_bid->second;
            OrderNode* bid_order = bid_orders.head;
            Quantity traded_qty = std::min(order.quantity, bid_order->order.quantity);
            out_trades.emplace_back(Trade {
                bid_order->order.id,
                order.id,
                bid_order->order.price,
                traded_qty
            });

            order.quantity -= traded_qty;
            bid_order->order.quantity -= traded_qty;
            if (bid_order->order.quantity == 0) {
                bid_orders.remove(bid_order);
                order_lookup_.erase(bid_order->order.id);
                pool_.deallocate(bid_order);
                if (bid_orders.empty()) {
                    bidbook_.erase(best_bid);
                }
            }
        }
        if (order.type == OrderType::Limit && order.quantity > 0) {
            auto& orders = askbook_[order.price]; 
            OrderNode* node = pool_.allocate();
            node->order = order;
            orders.push_back(node);
            order_lookup_[order.id] = node;
        }
    }
}

bool OrderBook::cancel_order(OrderId id) {
    auto it = order_lookup_.find(id);
    if (it == order_lookup_.end()) return false;
    OrderNode* node = it->second;
    if (node->order.side == Side::Buy) {
    auto book_it = bidbook_.find(node->order.price);
    book_it->second.remove(node);
    if (book_it->second.empty()) bidbook_.erase(book_it);
    } else {
        auto book_it = askbook_.find(node->order.price);
        book_it->second.remove(node);
        if (book_it->second.empty()) askbook_.erase(book_it);
    }

    order_lookup_.erase(it);
    pool_.deallocate(node);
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
    OrderNode* node = it->second;
    Price old_price = node->order.price;
    Quantity old_qty = node->order.quantity;
    if (new_price == old_price && new_qty <= old_qty) {
        node->order.quantity = new_qty;
        return;
    } 
    Order modified = node->order;
    cancel_order(id);
    modified.price = new_price;
    modified.quantity = new_qty;
    add_order(modified, out_trades); 
}

void OrderBook::print_book() const {
    std::cout << "=== ORDER BOOK === \n[ASKS]\n";
    for (auto it = askbook_.rbegin(); it != askbook_.rend(); ++it) {
        Quantity total = 0;
        size_t count = 0;
        for (OrderNode* curr = it->second.head; curr != nullptr; curr = curr->next) {
            total += curr->order.quantity;
            ++count;
        }
        std::cout << it->first << " | qty: " << total << " (" << count << " orders)\n";
    }
    std::cout << "[BIDS]\n";
    for (const auto& [price, orders] : bidbook_) {
        Quantity total = 0;
        size_t count = 0;
        for (OrderNode* curr = orders.head; curr != nullptr; curr = curr->next) {
            total += curr->order.quantity;
            ++count;
        }
        std::cout << price << " | qty: " << total << " (" << count << " orders)\n";
    }
}
