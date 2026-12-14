Each stream is ordered on its own; the work is in combining them. For a single stream, see [data-stream-with-queries.md](data-stream-with-queries.md).

Ways to combine:

    reduce each stream, then reduce across   per-stream answer + one structure over the answers
    report a range from each, then merge     binary search per stream + k-way merge
    same data on redundant streams           first arrival wins: highest seen + missing ranges

# Reduce each stream, then reduce across

Multiple books publish add(priceLevel, quantity) queries; maintain the bbo for each book and for all books together.
- Update = remove old from multiset, add new to multiset

Why: most updates do not move a book's bbo, so they never reach the top structure. The alternative, one merged book holding every level from every exchange, pays for every update and loses the per-book answers.

Works when the answer decomposes, such as sum() and max()

A book's bbo changing is an arbitrary removal from the top structure:
- Can also use heap with lazy deletion, which has a lower constant factor: pop the top while it is not equal to its book's current bbo. Each push is popped at most once, so log n amortized, but n log n worst case for one query.
- Indexed heap for guaranteed log n: maintain a key -> heap position map, kept in sync by the sift up/down operations. Difficult to implement from scratch.

Bids only, with the multiset:

```cpp
struct Books {
  // quantity is a delta; a level that reaches 0 is removed
  void add(const string& book, int price, int qty) {
    auto& lv = levels[book];

    if(!lv.empty()) bests.erase(bests.find(lv.rbegin()->first)); // remove old best
    if((lv[price] += qty) == 0) lv.erase(price);
    if(!lv.empty()) bests.insert(lv.rbegin()->first);            // add new best
  }

  int best(const string& book) { return levels[book].rbegin()->first; }
  int bestOverall() { return *bests.rbegin(); }

  unordered_map<string, map<int, int>> levels;
  multiset<int> bests;
};
```

Questions:
- How many books? Decides scan versus heap.
- Does the caller need which book has the best price, or only the price?
- Can a book's feed go stale, and should a stale book be left out of the combined bbo?
- Is a combined book that is crossed (bid on one exchange above ask on another) a valid answer?

# Report a range from each, then merge

Track tickers on several exchanges, registered up front. Orders arrive per exchange in increasing time.
Query all orders for one ticker within a time range, across exchanges, in time order.

    A   1  4  7  9
    B   2  3  8
    C   5  6
    query [3, 7]   A: 4 7   B: 3   C: 5 6   ->   3 4 5 6 7

Observations:
- Each exchange is sorted on its own but not against the others, so keep one vector per exchange: adding stays an append.
- The range is then one contiguous slice per exchange, found by binary search.
- Merge the slices with a heap of slice heads. O(E log n + k log E) for E exchanges, k results.

```cpp
struct Order { int t; int exchange; };

struct OrderLog {
  OrderLog(int numExchanges) : books(numExchanges) {}

  void addOrder(int exchange, int t) {
    books[exchange].push_back({t, exchange});
  }

  vector<Order> query(int l, int r) {
    vector<int> pos(books.size());                     // next unread index per book
    priority_queue<pii, vector<pii>, greater<>> heads; // {t, i}

    for(int i = 0; i < books.size(); i++) {
      auto& book = books[i];
      pos[i] = ranges::lower_bound(book, l, {}, &Order::t) - book.begin();
      if(pos[i] < book.size()) heads.push({book[pos[i]].t, i});
    }

    vector<Order> res;
    while(!heads.empty()) {
      auto [t, i] = heads.top(); heads.pop();
      if(t > r) break;

      auto& book = books[i];
      res.push_back(book[pos[i]]);
      pos[i]++;
      if(pos[i] < book.size()) heads.push({book[pos[i]].t, i});
    }
    return res;
  }

  vector<vector<Order>> books; // exchange -> orders by t
};
```

Variants:
- Time increases globally: one vector per ticker, no merge.
- Only a count or volume: prefix sums per exchange.
- Queries only after all inserts: merge once up front.
- Merge while the streams are still arriving: an empty stream is not finished but unknown, so nothing is emitted until every exchange has an event waiting or sends a heartbeat.

Ask: is time ordered globally or per exchange? Output sorted or grouped by exchange? Queries interleaved with inserts? Only new orders, or cancels too?

# Same data on redundant streams

Sequence gap detector: messages carry increasing sequence numbers, but some arrive late and some arrive twice (a second feed, a retransmit).
For each arrival, say whether that sequence number was already seen.

Two redundant feeds reduce to this: send both into one guard, and the second copy of each message is the duplicate.

    seq   last   gaps     result
    5     5      -        new
    6     6      -        new
    9     9      [7,8]    new; 7 and 8 are missing
    7     9      [8,8]    new; fills part of a gap
    6     9      [8,8]    dup: not above last, not missing
    8     9      -        new

Observations:
- Everything up to `last` has been seen except the gaps, so the state is one number plus the missing ranges, not every number seen.
- Above `last`: new, and whatever was skipped becomes a gap. Otherwise new only if it lies in a gap, which it splits.
- A healthy feed has a handful of gaps, so a vector scan is enough. Too many means the feed is broken: alarm or resync instead of tracking them.

```cpp
struct SeqDupGuard {
  SeqDupGuard(int first) : last(first - 1) {}

  bool isDup(int seq) {
    if(seq > last) {
      if(seq > last + 1) gaps.push_back({last + 1, seq - 1});
      last = seq;
      return false;
    }
    for(int i = 0; i < gaps.size(); i++) {
      auto [l, r] = gaps[i];
      if(seq < l || seq > r) continue;

      gaps.erase(gaps.begin() + i);
      if(l < seq) gaps.push_back({l, seq - 1});
      if(seq < r) gaps.push_back({seq + 1, r});
      return false;
    }
    return true;
  }

  int last;         // highest seen
  vector<pii> gaps; // missing ranges, inclusive
};
```

Variants:
- Deliver in sequence order, not arrival order: buffer anything above the next expected number and release it when the gap fills.
- A gap never fills: after a timeout, request a retransmit or resync from a snapshot.
- Many gaps: map of ranges keyed by start, found with upper_bound.
- Lateness bounded by W: ring buffer of seen flags for the last W numbers; anything older counts as a dup.

Ask: is the first sequence number known? Are sequence numbers shared by both feeds, and per symbol or per channel? How long before a gap is given up on?

# Engineering decisions

- One writer per stream: keep per-stream structures single-writer, and combine either on read or in one combining thread fed by queues.
- Number of streams is usually small and fixed, so arrays indexed by stream id replace maps, and a scan often replaces a heap.
- Registration up front means the ticker -> index map is immutable after startup and needs no locking.
