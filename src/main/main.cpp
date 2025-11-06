#include <atomic>
#include <iostream>
#include <unordered_map>
#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <iostream>
#include <iterator>
#include <sstream>
#include <string>
#include <vector>

#include "orderbook.h"

namespace {
void PrintHelp() {
    std::cout << "Commands:\n"
              << "  add <buy|sell> <price> <volume>\n"
              << "  cancel <orderId>\n"
              << "  get <orderId>\n"
              << "  bestbid\n"
              << "  bestask\n"
              << "  print\n"
              << "  help\n"
              << "  exit\n";
}

std::string ToLower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char ch) {
        return static_cast<char>(std::tolower(ch));
    });
    
    return text;
}
} // namespace

int main() {
    OrderBook order_book;
    std::cout << "Type 'help' to see available commands." << '\n';

    std::string line;
    while (true) {
        std::cout << "> " << std::flush;
        if (!std::getline(std::cin, line)) break;
        if (line.empty()) continue;

        std::istringstream iss(line);
        std::string command;
        iss >> command;
        command = ToLower(command);

        if (command == "exit" || command == "quit") {
            break;
        } else if (command == "help") {
            PrintHelp();
        } else if (command == "print" || command == "prt") {
            order_book.PrintBook();
        } else if (command == "add") {
            std::string side;
            double price = 0.0;
            std::uint32_t volume = 0;
            if (!(iss >> side >> price >> volume)) {
                std::cout << "Usage: add <buy|sell> <price> <volume>" << '\n';
                continue;
            }

            side = ToLower(side);
            Type type;
            if (side == "buy") {
                type = Type::buy;
            } else if (side == "sell") {
                type = Type::sell;
            } else {
                std::cout << "Side must be 'buy' or 'sell'." << '\n';
                continue;
            }

            Order order{0, type, 0, price, volume};
            auto trades = order_book.AddOrder(order);
            if (trades.empty()) {
                std::cout << "Order accepted (ID assigned after matching)." << '\n';
            } else {
                std::cout << "Trades executed:" << '\n';
                for (const auto &trade : trades) {
                    std::cout << "  incoming=" << trade.incoming_id
                              << " resting=" << trade.resting_id
                              << " price=" << trade.price
                              << " vol=" << trade.vol << '\n';
                }
            }
        } else if (command == "cancel") {
            OrderID id = 0;
            if (!(iss >> id)) {
                std::cout << "Usage: cancel <orderId>" << '\n';
                continue;
            }
            if (order_book.CancelOrder(id)) {
                std::cout << "Order " << id << " cancelled." << '\n';
            } else {
                std::cout << "Order " << id << " not found." << '\n';
            }
        } else if (command == "get") {
            OrderID id = 0;
            if (!(iss >> id)) {
                std::cout << "Usage: get <orderId>" << '\n';
                continue;
            }
            auto [found, order] = order_book.GetOrder(id);
            if (!found) {
                std::cout << "Order " << id << " not found." << '\n';
                continue;
            }
            std::cout << "Order " << id << ": "
                      << (order.type == Type::buy ? "BUY" : "SELL")
                      << " price=" << order.price
                      << " vol=" << order.vol << '\n';
        } else if (command == "bestbid") {
            auto [has_bid, price] = order_book.GetBestBid();
            if (has_bid) {
                std::cout << "Best bid: " << price << '\n';
            } else {
                std::cout << "No bids available." << '\n';
            }
        } else if (command == "bestask") {
            auto [has_ask, price] = order_book.GetBestAsk();
            if (has_ask) {
                std::cout << "Best ask: " << price << '\n';
            } else {
                std::cout << "No asks available." << '\n';
            }
        } else {
            std::cout << "Unrecognized command. Type 'help' for a list." << '\n';
        }
    }

    return 0;
}