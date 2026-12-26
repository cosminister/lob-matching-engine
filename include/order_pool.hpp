#pragma once
#include "types.hpp"
#include <cstddef>
#include <new>
#include <stdexcept>
#include <vector>

struct OrderNode {
    Order order;
    OrderNode* prev = nullptr;
    OrderNode* next = nullptr;
};

class OrderPool {
    private: 
        std::vector<OrderNode> pool_;
        OrderNode* free_head_ = nullptr;
    public:
        explicit OrderPool(size_t capacity = 300000) {
            pool_.resize(capacity);
            for (size_t i = 0; i < capacity - 1; i++) {
                pool_[i].next = &pool_[i + 1];
            }
            pool_[capacity - 1].next = nullptr;

            free_head_ = &pool_[0];
        }

        OrderNode* allocate() {
            if (!free_head_) throw std::bad_alloc();
            OrderNode* node = free_head_;
            free_head_ = node->next;
            node->prev = nullptr;
            node->next = nullptr;
            return node;
        }
        void deallocate(OrderNode* node) {
            if (!node) return;
            node->prev = nullptr;
            node->next = free_head_;
            free_head_ = node;
        }

        OrderPool(const OrderPool&) = delete;
        OrderPool& operator=(const OrderPool&) = delete;
};

struct PriceLevel {
    OrderNode* head = nullptr;
    OrderNode* tail = nullptr;

    bool empty() const {
        return head == nullptr;
    }

    OrderNode* front() const {
       return head;
    }

    void push_back(OrderNode* node) {
        node->prev = tail;
        node->next = nullptr;
        if(!tail) {
            head = tail = node;
        } else {
            tail->next = node;
            tail =  node;
        }
    } 
    void remove(OrderNode* node) {
        if (node->prev) node->prev->next = node->next;
        else head = node->next;
        if (node->next) node->next->prev = node->prev;
        else tail = node->prev;

        node->prev = nullptr; node->next = nullptr;
    }
};