#ifndef ORDER_MATCHER_CORE_ORDER_BOOK_H
#define ORDER_MATCHER_CORE_ORDER_BOOK_H

#include <cstdint>
#include <cstddef>
#include <functional>
#include <list>
#include <map>
#include <mutex>
#include <unordered_map>
#include <vector>

using OrderID = std::uint64_t;
using Price = double;
enum Type { buy, sell };

struct Trade {
    std::uint64_t incoming_id;
    std::uint64_t resting_id;
    std::uint64_t time;
    double price;
    std::uint32_t vol;
};

struct Order {
    std::uint64_t id;
    Type type;
    std::uint64_t time;
    double price;
    std::uint32_t vol;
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
    using OrderList = std::list<Order>;
    using OrderIter = OrderList::iterator;

    std::vector<Trade> MatchIncomingOrder(Order& incoming);
    void InsertOrder(Order&& order);

    OrderID nxtID = 1;
    std::map<Price, OrderList, std::greater<Price>> bids;
    std::map<Price, OrderList, std::less<Price>> asks;
    std::unordered_map<OrderID, OrderIter> order_map;
};

#endif  // ORDER_MATCHER_CORE_ORDER_BOOK_H
