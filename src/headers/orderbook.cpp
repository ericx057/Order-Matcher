#include "orderbook.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <iterator>
#include <utility>
#include <mutex>

//time handler
std::uint64_t currtime() {
    return static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );

//assign id, timestamp, try to match
std::vector<Trade> OrderBook::AddOrder(Order new_order){
    std::scoped_lock lock(mutex_);
    new_order.id = nxtID++;
    new_order.time = currtime();
    
    auto trades = MatchIncomingOrder(new_order);
    if(new_order.vol>0) InsertOrder(std::move(new_order));
    return trades;
}

bool OrderBook::CancelOrder(OrderID id){
    std::scoped_lock lock(mutex_);
    //find order by ID, if not found return false
    auto map_it = order_map.find(id);
    if(map_it == order_map.end()) return false;

    //get stored iterator and price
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

void OrderBook::PrintBook(){
    std::scoped_lock lock(mutex_);
    std::cout<<"ASKS:\n";
    for(const auto&[p, o]: asks){
        for(const auto& od: o){
            std::cout<<" SELL "<< od.vol << " : " << p << "ID: " <<od.id<<'\n';
        }
    }
    std::cout<<"BIDS:\n";
    for(const auto&[p, o]: bids){
        for(const auto& od: o){
            std::cout<<" SELL "<< od.vol << " : " << p << "ID: " <<od.id<<'\n';
        }
    }
}

std::pair<bool, Order> OrderBook::GetOrder(OrderID id){
    std::scoped_lock lock(mutex_);
    auto it = order_map.find(id);
    if(it == order_map.end()) return {false, {}};
    return {true, *it->second};
};

std::pair<bool, Price> OrderBook::GetBestBid(){
    std::scoped_lock lock(mutex_);
    if(bids.empty()) return {false, {}};
    return {true, bids.begin()->first};
};

std::pair<bool, Price> OrderBook::GetBestAsk(){
    std::scoped_lock lock(mutex_);
    if(asks.empty()) return {false, {}};
    return {true, asks.begin()->first};
};

std::vector<Trade> OrderBook::MatchIncomingOrder(Order& inc){
    std::vector<Trade> trades;

    const bool temp = (inc.type == Type::buy); //true means consume ask book

    auto match_side = [&](auto& book, auto price_crosses){
        while(inc.vol>0 && !book.empty()){
            auto best = book.begin();
            const Price bp = best->first;

            if(!price_crosses(bp)) break;

            auto& rl = best->second;
            for(auto ri = rl.begin(); ri != rl.end() && inc.vol>0; ){
                auto& ro = *ri;
                const std::uint32_t tv = std::min(inc.vol, ro.vol);
                trades.push_back(Trade{inc.id, ro.id, currtime(), bp, tv}); //record match

                inc.vol -= tv;
                ro.vol -= tv;

                if(ro.vol == 0){
                    order_map.erase(ro.id);
                    ri = rl.erase(ri);
                } else {
                    ++ri;
                }
            }

            if(rl.empty()) book.erase(best);
        }
    };

    if(temp){
        match_side(asks, [&](Price bp){ return inc.price >= bp;});
    } else {
        match_side(bids, [&](Price bp){ return inc.price <= bp;});
    }

    return trades;
}

void OrderBook::InsertOrder(Order&& order){
    auto insert_into = [&](auto& book, Order&& ord){
        auto iter = book.find(ord.price);
        if(iter == book.end()) iter = book.emplace(ord.price, OrderList{}).first;
        auto& ol = iter->second;
        ol.push_back(std::move(ord));
        auto it = ol.end();
        --it;
        order_map[it->id] = it;
    };

    if(order.type ==Type::buy){
        //insert into bid levels
        insert_into(bids, std::move(order));
    } else {
        //insert into ask levels
        insert_into(asks, std::move(order));
    }
}