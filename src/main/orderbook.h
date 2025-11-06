#ifndef ORDERBOOK_H
#define ORDERBOOK_H

#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>
#include <map>
#include <list>
#include <unordered_map>
#include <functional>
#include <mutex>


using OrderID = uint64_t;
using Price = double;
enum Type {buy,sell};

struct Trade {
    u_int64_t incoming_id;
    u_int64_t resting_id;
    u_int64_t time;
    double price;
    u_int32_t vol;
};

struct Order {
    u_int64_t id;
    Type type;
    u_int64_t time;
    double price;
    u_int32_t vol;
};

class OrderBook {
    public:
        std::vector<Trade> AddOrder(Order new_order);
        bool CancelOrder(OrderID id);
        void PrintBook();
        std::pair<bool, Order> GetOrder(OrderID id);
        std::pair<bool, Price> GetBestBid();
        std::pair<bool, Price> GetBestAsk();
    private:
        mutable std::mutex mutex_;
        using OrderList  = std::list<Order>;
        using OrderIter  = OrderList::iterator;
        
        std::vector<Trade> MatchIncomingOrder(Order& incoming);
        void InsertOrder(Order&& order);

        OrderID nxtID = 1;
        std::map<Price, OrderList, std::greater<Price>> bids;
        std::map<Price, OrderList, std::less<Price>> asks;
        std::unordered_map<OrderID, OrderIter> order_map;
};

#endif
