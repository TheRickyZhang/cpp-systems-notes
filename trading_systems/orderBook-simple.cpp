#include <bits/stdc++.h>
using namespace std;

using OrderId = int;
using Price = int64_t;
using Qty = int64_t;
using Ts = uint64_t;

enum class Side { Buy, Sell };

struct Trade {
  OrderId buyId, sellId;
  Price price; // resting order's price
  Qty qty;
};

struct Order {
  OrderId id;
  Side side;
  Price price;
  Qty qty;
  Ts ts;
};

struct Level {
  std::list<Order> queue; // FIFO = time priority; list for stable iterators
  Qty total = 0;          // aggregate resting qty at this price
};

class OrderBook {
public:
  // Match against the opposite side, then rest any remainder. Returns trades in
  // fill order.
  std::vector<Trade> placeOrder(Side side, Price price, Qty qty);

  // --- common follow-ups
  bool cancel(OrderId id);

  // {price, total qty at level}
  std::optional<std::pair<Price, Qty>> bestBid() const;
  std::optional<std::pair<Price, Qty>> bestAsk() const;
  Qty qtyAt(Side side, Price price) const;

private:
  using Bids = std::map<Price, Level, std::greater<Price>>; // begin() = highest
  using Asks = std::map<Price, Level, std::less<Price>>;    // begin() = lowest

  struct Ref { // where a resting order lives, for cancel
    Side side;
    Price price;
    std::list<Order>::iterator it;
  };

  // Walk the opposite book from best outward while `crosses(levelPrice)` holds
  // and incoming.qty > 0; fill FIFO within each level at the level's price;
  // pop filled resting orders (and their index_ entries); erase emptied levels.
  template <class Book, class Crosses>
  void match(Order& incoming, Book& opposite, Crosses crosses,
             std::vector<Trade>& out) {
    Price price = incoming.price;
    Qty& remain = incoming.qty;
    while (incoming.qty > 0 && !opposite.empty()) {
      auto it = opposite.begin();
      auto& [lvlPrice, lvl] = *it;
      if (!crosses(price, lvlPrice))
        break;

      auto& queue = lvl.queue;
      while (incoming.qty > 0 && !queue.empty()) {
        Order& resting = queue.front();
        Qty matched = min(remain, resting.qty);
        Order& buyOrder = incoming.side == Side::Buy ? incoming : resting;
        Order& sellOrder = incoming.side == Side::Buy ? resting : incoming;
        out.push_back(Trade{buyOrder.id, sellOrder.id, lvlPrice, matched});
        resting.qty -= matched;
        remain -= matched;
        lvl.qty -= matched;
        if(resting.qty == 0) {
          // erase idToIterator
          idToIterator.erase(resting.id);
          queue.pop_front();
        }
      }
      if(queue.empty()) it = opposite.erase(it);
    }

    if(incoming.qty > 0 ) {
      if(incoming.side == Side::Buy) {
        rest(incoming, bids_);
      } else {
        rest(incoming, asks_);
      }
    }
  }

  // Append incoming to its own side's level (create if absent), bump total,
  // record Ref.
  template <class Book> void rest(const Order& o, Book& own) {
    Level& lvl = own[o.price];
    lvl.queue.push_back(o);
    lvl.total += o.price;
    idToIterator[o.id] = {o.side, o.price, prev(lvl.queue.end())};
  }

  Bids bids_;
  Asks asks_;
  std::unordered_map<OrderId, Ref> idToIterator;

  OrderId nextId_ = 0;
  Ts clock_ = 0; // monotonically increasing sequence; a real ts is fine too
};
