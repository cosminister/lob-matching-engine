#include "order_book.hpp"
#include "order_pool.hpp"
#include "types.hpp"
#include <iostream>
#include <algorithm>
#include <vector>

std::vector<Trade> OrderBook::add_order(Order order) {
    std::vector<Trade> trades;
    add_order(order, trades);
    return trades;
}

void OrderBook::add_order(Order order, std::vector<Trade>& out_trades) { //Zero-heap allocation version
    out_trades.clear();
    if (order.side == Side::Buy) { 
        while (order.quantity > 0 && best_ask_ <= max_price_) {
            if (order.type == OrderType::Limit && order.price < best_ask_) {
                break; // No match
            }
            PriceLevel& ask_orders = askbook_[best_ask_];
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
                order_lookup_[ask_order->order.id] = nullptr;
                pool_.deallocate(ask_order);
                if (ask_orders.empty()) {
                     while (best_ask_ <= max_price_ && askbook_[best_ask_].empty()) {
                      ++best_ask_;
                    }
                }
            }
           
        }
        if (order.type == OrderType::Limit && order.quantity > 0) {
            auto& orders = bidbook_[order.price]; 
            OrderNode* node = pool_.allocate();
            node->order = order;
            orders.push_back(node);
            if (order.price > best_bid_) {
                best_bid_ = order.price;
            }
            order_lookup_[order.id] = node;

        }
    } else {
        while (order.quantity > 0 && best_bid_ > 0) {
            if (order.type == OrderType::Limit && order.price > best_bid_) {
                break; // No match
            }
            PriceLevel& bid_orders = bidbook_[best_bid_];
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
                order_lookup_[bid_order->order.id] = nullptr;
                pool_.deallocate(bid_order);
                if (bid_orders.empty()) {
                    while (best_bid_ > 0 && bidbook_[best_bid_].empty()) {
                      --best_bid_;
                    }
                }
            }
        }
        if (order.type == OrderType::Limit && order.quantity > 0) {
            auto& orders = askbook_[order.price]; 
            OrderNode* node = pool_.allocate();
            node->order = order;
            orders.push_back(node);
            if (order.price < best_ask_) {
                best_ask_ = order.price;
            }
            order_lookup_[order.id] = node;
        }
    }
}

bool OrderBook::cancel_order(OrderId id) {


    if (id >= order_lookup_.size() || order_lookup_[id] == nullptr) return false;

    OrderNode *node = order_lookup_[id];
    if (node->order.side == Side::Buy) {
        
        PriceLevel &book = bidbook_[node->order.price];
        book.remove(node);
        if (book.empty() && node->order.price == best_bid_) {
            while (best_bid_ > 0 && bidbook_[best_bid_].empty()) {
                --best_bid_;
            }
        }

    } else {
        PriceLevel &book = askbook_[node->order.price];
        book.remove(node);
        if (book.empty() && node->order.price == best_ask_) {
            while (best_ask_ <= max_price_ && askbook_[best_ask_].empty()) {
                ++best_ask_;
            }
        }
    }


    order_lookup_[id] = nullptr;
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
    if (id >= order_lookup_.size() || order_lookup_[id] == nullptr) return;
    OrderNode* node = order_lookup_[id];

    if (new_qty == 0) {
        cancel_order(id); return;
    }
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
    for (Price p = max_price_; p >= best_ask_; --p) {
        if (askbook_[p].empty()) continue;
        Quantity total = 0;
        size_t count = 0;
        for (OrderNode* curr = askbook_[p].head; curr != nullptr; curr = curr->next) {
            total += curr->order.quantity;
            ++count;
        }
        std::cout << p << " | qty: " << total << " (" << count << " orders)\n";
    }
    std::cout << "[BIDS]\n";
    for (Price p = best_bid_; p > 0; --p) {
        if (bidbook_[p].empty()) continue;
        Quantity total = 0;
        size_t count = 0;
        for (OrderNode* curr = bidbook_[p].head; curr != nullptr; curr = curr->next) {
            total += curr->order.quantity;
            ++count;
        }
        std::cout << p << " | qty: " << total << " (" << count << " orders)\n";
    }
}
