#include "order_matcher/core/order_book.h"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <iterator>
#include <mutex>
#include <utility>

namespace {
std::uint64_t CurrentTimeInNanos() {
    using namespace std::chrono;
    return static_cast<std::uint64_t>(
        duration_cast<nanoseconds>(steady_clock::now().time_since_epoch()).count());
}
}  // namespace

std::vector<Trade> OrderBook::AddOrder(Order new_order) {
    std::scoped_lock lock(mutex_);
    new_order.id = nxtID++;
    new_order.time = CurrentTimeInNanos();

    auto trades = MatchIncomingOrder(new_order);
    if (new_order.vol > 0) {
        InsertOrder(std::move(new_order));
    }
    return trades;
}

bool OrderBook::CancelOrder(OrderID id) {
    std::scoped_lock lock(mutex_);

    auto map_it = order_map.find(id);
    if (map_it == order_map.end()) return false;

    auto it = map_it->second;
    const auto price = it->price;

    if (it->type == Type::buy) {
        auto price_it = bids.find(price);
        if (price_it != bids.end()) {
            price_it->second.erase(it);
            if (price_it->second.empty()) bids.erase(price_it);
        }
    } else {
        auto price_it = asks.find(price);
        if (price_it != asks.end()) {
            price_it->second.erase(it);
            if (price_it->second.empty()) asks.erase(price_it);
        }
    }

    order_map.erase(map_it);
    return true;
}

void OrderBook::PrintBook() {
    std::scoped_lock lock(mutex_);
    std::cout << "ASKS:\n";
    for (const auto& [p, o] : asks) {
        for (const auto& od : o) {
            std::cout << " SELL " << od.vol << " : " << p << "ID: " << od.id << '\n';
        }
    }
    std::cout << "BIDS:\n";
    for (const auto& [p, o] : bids) {
        for (const auto& od : o) {
            std::cout << " SELL " << od.vol << " : " << p << "ID: " << od.id << '\n';
        }
    }
}

std::pair<bool, Order> OrderBook::GetOrder(OrderID id) {
    std::scoped_lock lock(mutex_);
    auto it = order_map.find(id);
    if (it == order_map.end()) return {false, {}};
    return {true, *it->second};
}

std::pair<bool, Price> OrderBook::GetBestBid() {
    std::scoped_lock lock(mutex_);
    if (bids.empty()) return {false, {}};
    return {true, bids.begin()->first};
}

std::pair<bool, Price> OrderBook::GetBestAsk() {
    std::scoped_lock lock(mutex_);
    if (asks.empty()) return {false, {}};
    return {true, asks.begin()->first};
}

std::vector<Trade> OrderBook::MatchIncomingOrder(Order& inc) {
    std::vector<Trade> trades;

    const bool consume_asks = (inc.type == Type::buy);

    auto match_side = [&](auto& book, auto price_crosses) {
        while (inc.vol > 0 && !book.empty()) {
            auto best = book.begin();
            const Price bp = best->first;

            if (!price_crosses(bp)) break;

            auto& resting_list = best->second;
            for (auto resting_it = resting_list.begin(); resting_it != resting_list.end() && inc.vol > 0;) {
                auto& resting_order = *resting_it;
                const std::uint32_t traded_volume = std::min(inc.vol, resting_order.vol);
                trades.push_back(
                    Trade{inc.id, resting_order.id, CurrentTimeInNanos(), bp, traded_volume});

                inc.vol -= traded_volume;
                resting_order.vol -= traded_volume;

                if (resting_order.vol == 0) {
                    order_map.erase(resting_order.id);
                    resting_it = resting_list.erase(resting_it);
                } else {
                    ++resting_it;
                }
            }

            if (resting_list.empty()) book.erase(best);
        }
    };

    if (consume_asks) {
        match_side(asks, [&](Price bp) { return inc.price >= bp; });
    } else {
        match_side(bids, [&](Price bp) { return inc.price <= bp; });
    }

    return trades;
}

void OrderBook::InsertOrder(Order&& order) {
    auto insert_into = [&](auto& book, Order&& ord) {
        auto iter = book.find(ord.price);
        if (iter == book.end()) iter = book.emplace(ord.price, OrderList{}).first;
        auto& order_list = iter->second;
        order_list.push_back(std::move(ord));
        auto it = order_list.end();
        --it;
        order_map[it->id] = it;
    };

    if (order.type == Type::buy) {
        insert_into(bids, std::move(order));
    } else {
        insert_into(asks, std::move(order));
    }
}
