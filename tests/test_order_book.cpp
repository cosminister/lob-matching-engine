#include <gtest/gtest.h>
#include "order_book.hpp"
#include "types.hpp"

Order make_limit(OrderId id, Side side, Price price, Quantity qty) {
    return Order{id, price, qty, side, OrderType::Limit, id};
}

Order make_market(OrderId id, Side side, Quantity qty) {
    return Order{id, 0, qty, side, OrderType::Market, id};
}

TEST(OrderBookTest, RestingOrdersNoTrade) {
    OrderBook book;
    auto t1 = book.add_order(make_limit(1, Side::Buy, 10000, 10));
    auto t2 = book.add_order(make_limit(2, Side::Sell, 10100, 10));

    EXPECT_TRUE(t1.empty());
    EXPECT_TRUE(t2.empty());
}

TEST(OrderBookTest, PartialAndFullFill) {
    OrderBook book;
    auto t1 = book.add_order(make_limit(1, Side::Sell, 10100, 10));
    auto t2 = book.add_order(make_limit(2, Side::Buy, 10100, 4));
    auto t3 = book.add_order(make_limit(3, Side::Buy, 10100, 6));
    auto t4 = book.add_order(make_limit(4, Side::Buy, 10100, 1));


    EXPECT_TRUE(t1.empty());

    ASSERT_EQ(t2.size(), 1);        
    EXPECT_EQ(t2[0].quantity, 4);    
    EXPECT_EQ(t2[0].price, 10100);    

    ASSERT_EQ(t3.size(), 1);
    EXPECT_EQ(t3[0].quantity, 6);

    EXPECT_TRUE(t4.empty());
}

TEST(OrderBookTest, MultiLevelSweepAndMakerPrice) {
    OrderBook book;
    auto t1 = book.add_order(make_limit(1, Side::Sell, 10100, 5));
    auto t2 = book.add_order(make_limit(2, Side::Sell, 10200, 10)); 
    auto t3 = book.add_order(make_limit(3, Side::Buy, 10200, 18)); 
    ASSERT_EQ(t3.size(), 2);
    EXPECT_EQ(t3[0].price, 10100);
    EXPECT_EQ(t3[0].quantity, 5);
    EXPECT_EQ(t3[1].price, 10200); 
    EXPECT_EQ(t3[1].quantity, 10);

    auto t4 = book.add_order(make_limit(4, Side::Sell, 10200, 5)); 
    ASSERT_EQ(t4.size(), 1);
    EXPECT_EQ(t4[0].quantity, 3);
}

TEST(OrderBookTest, MarketOrderDoesNotRest) {
    OrderBook book;
    auto t1 = book.add_order(make_limit(1, Side::Sell, 10100, 5));
    auto t2 = book.add_order(make_market(2, Side::Buy, 10));
    auto t3 = book.add_order(make_limit(3, Side::Sell, 1, 5));

    ASSERT_EQ(t2.size(), 1);
    EXPECT_EQ(t2[0].quantity, 5);
    EXPECT_TRUE(t3.empty());
}

TEST(OrderBookTest, CancelOrderEdgeCases) {
    OrderBook book;
    auto t1 = book.add_order(make_limit(1, Side::Buy, 10000, 10));
    EXPECT_TRUE(book.cancel_order(1));
    EXPECT_FALSE(book.cancel_order(1));
    EXPECT_FALSE(book.cancel_order(999));
    
    book.add_order(make_limit(1, Side::Buy, 10000, 10));
    book.add_order(make_limit(2, Side::Sell, 10000, 10));
    EXPECT_FALSE(book.cancel_order(1)); 
    EXPECT_FALSE(book.cancel_order(2));
}

TEST(OrderBookTest, ModifyOrderTimePriority) {
    OrderBook book1; 
    // case A
    book1.add_order(make_limit(1, Side::Buy, 10000, 10));
    book1.add_order(make_limit(2, Side::Buy, 10000, 10));
    book1.modify_order(1, 10000, 5);
    auto t1 = book1.add_order(make_limit(3, Side::Sell, 10000, 5));
    ASSERT_EQ(t1.size(), 1);
    EXPECT_EQ(t1[0].buy_order_id, 1);

    // case B
    OrderBook book2;
    book2.add_order(make_limit(3, Side::Buy, 10000, 10));
    book2.add_order(make_limit(4, Side::Buy, 10000, 10));
    book2.modify_order(3, 10000, 15);
    auto t2 = book2.add_order(make_limit(5, Side::Sell, 10000, 10));
    ASSERT_EQ(t2.size(), 1);
    EXPECT_EQ(t2[0].buy_order_id, 4);

    // case C
    book2.modify_order(3, 0, 0);
    EXPECT_FALSE(book2.cancel_order(3));
}
