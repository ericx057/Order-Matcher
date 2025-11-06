#include "orderbook.h"

#include <cstdint>
#include <cstddef>
#include <vector>
#include <map>
#include <list>
#include <unordered_map>
#include <functional>

std::vector<Trade> OrderBook::AddOrder(Order new_order){
    // Matching logic not implemented yet; return empty trade list for now.
    return {};
}

bool OrderBook::CancelOrder(OrderID id){
    auto map_it = order_map.find(id);
    if(map_it == order_map.end()) return false;

    auto it = map_it -> second;
    const auto price = it -> price;

    if(it->type == Type::buy){
        auto price_it = bids.find(price);
        if(price_it!=bids.end()){
            price_it->second.erase(it);
            if(price_it->second.empty()) bids.erase(price_it);
        }
    } else {
        auto price_it = asks.find(price);
        if(price_it!=asks.end()){
            price_it->second.erase(it);
            if(price_it->second.empty()) asks.erase(price_it);
        }
    }

    order_map.erase(map_it);
    return true;
}