#include "orderbook.h"
#include <iostream>
#include <cstdint>
#include <cstddef>
#include <vector>
#include <map>
#include <list>
#include <unordered_map>
#include <functional>
#include <chrono>


//kinda tired ill work on this tmrw
std::vector<Trade> OrderBook::AddOrder(Order new_order){
    new_order.id = nxtID++;
    new_order.time = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::nanoseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
    std::cout<<"BUY(1)/SELL(2): \n";
    int opt;
    if(!std::cin>>opt) return;
    new_order.type = (opt==1)?Type::buy:Type::sell;
    std::cout<<"PRICE: \n";
    std::cin>>new_order.price;
    std::cout<<"VOL: \n";
    std::cin>>new_order.vol;
    if(new_order.type == Type::buy){
        for(const auto& [p, o]: asks){
            
        }
    } else {

    }
}

bool OrderBook::CancelOrder(OrderID id){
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
    auto it = order_map.find(id);
    if(it == order_map.end()) return {false, {}};
    return {true, *it->second};
};

std::pair<bool, Price> OrderBook::GetBestBid(){
    if(bids.empty()) return {false, {}};
    return {true, bids.begin()->first};
};

std::pair<bool, Price> OrderBook::GetBestAsk(){
    if(asks.empty()) return {false, {}};
    return {true, asks.begin()->first};
};