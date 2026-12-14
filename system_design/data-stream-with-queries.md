# Base problem

Stream of values at monotonic times; want the largest value seen within the last N seconds.

Monotonic deque: values decreasing front to back.
- Push: pop the back while it is <= the new value, then append. A popped entry is older and no larger, so it leaves the window first and can never be the answer.
- Query: pop the front while it is older than now - N; the front is the max.
- O(1) amortized, since each entry is pushed and popped once.

The deque holds exactly the suffix maxima: the max of everything from time t onward is the first entry with time >= t.
```cpp
struct Stream {
  Stream (int lookback) : lookback(lookback) {};

  void push(int x, int t) {
    while(!q.empty() && q.front().first <= t - lookback) {
      q.pop_front();
    }
    while(!q.empty() && q.back().second <= x) {
      q.pop_back();
    }
    q.push_back({t, x});
  }
  int queryMax() {
    assert(!q.empty());
    return q.front().second;
  }

  deque<pii> q;
  int lookback;
};

```

# Max order tracker

Support addOrder and cancelOrder, which arrive in increasing ids.
Support max order query.

Observations:
- We must still store every order, because with enough cancels any one of them could be left as the max.
- Any ids <= the order but were not cancelled can never be cancelled, so we can roll them up into one cumulative max.
- For efficiency, still retain the monotonic queue to ge the largest value not folded up. Then our result is max(cumulativeMax, monotonic.front())

```cpp
struct Stream {
  void addOrder(int x, int t) {
    q.push_back({t, x});
    while(!mono.empty() && mono.back().second <= x) mono.pop_back();
    mono.push_back({t, x});
  }
  void cancelOrder(int t) {
    while(!q.empty() && q.front().first <= t) {
      auto [tt, y] = q.front();
      if(tt != t) cumulativeMax = max(cumulativeMax, y);
      q.pop_front();
    }
    while(!mono.empty() && mono.front().first <= t) mono.pop_front();
  }

  // mono is empty once the newest order is cancelled
  int queryMax() {
    return mono.empty() ? cumulativeMax : max(cumulativeMax, mono.front().second);
  }

  int cumulativeMax = INT_MIN;
  deque<pii> mono;
  deque<pii> q;
};
```

With a lookback, skipped orders expire too, so we change cumulativeMax into a second monotonic queue (very clever!!)

For more bug-free implementation, keep this invariant: all three queues hold only in-window orders, so expiry is the same pop on each and cancel never has to think about time.

```cpp
void pushMono(deque<pii>& mono, int t, int x) {
  while(!mono.empty() && mono.back().second <= x) mono.pop_back();
  mono.push_back({t, x});
}
void popThrough(deque<pii>& d, int t) {
  while(!d.empty() && d.front().first <= t) d.pop_front();
}
int frontOr(deque<pii>& mono, int fallback) {
  return mono.empty() ? fallback : mono.front().second;
}

struct Stream {
  Stream(int lookback) : lookback(lookback) { }

  void addOrder(int x, int t) {
    popThrough(monoBefore, t - lookback);
    popThrough(q, t - lookback);
    popThrough(monoAfter, t - lookback);

    q.push_back({t, x});
    pushMono(monoAfter, t, x);
  }

  void cancelOrder(int t) {
    while(!q.empty() && q.front().first <= t) {
      auto [tt, y] = q.front();
      if(tt != t) pushMono(monoBefore, tt, y);
      q.pop_front();
    }
    popThrough(monoAfter, t);
  }

  int queryMax() {
    return max(frontOr(monoBefore, INT_MIN), frontOr(monoAfter, INT_MIN));
  }

  int lookback;
  deque<pii> monoBefore; // skipped, still in window
  deque<pii> q;          // everything > last cancel, still in window
  deque<pii> monoAfter;  // maxima of q
};
```

# How the requirements can move

Assumes exact answers and timestamps arriving in order.

Three choices fix the structure: how elements leave (rows), the kind of aggregate (columns), and what a query ranges over (one table each).

    invertible    sum, count, xor, sum of squares: an element can be subtracted back out
    selectable    min, max: the answer is one of the elements, so dominated ones can be pruned
    associative   gcd, matrix product: neither of the above

    never             nothing is removed
    FIFO              oldest leaves first: lookback, last N, contiguous cancels
    LIFO              newest leaves first: undo
    skips             cancels in increasing id; a skipped element never leaves
    skips + lookback  same, and everything expires by age
    arbitrary         cancel any id; amending a value is a cancel plus an add

## Query over everything live

                      invertible                selectable                 associative
    never             running                   running                    running
    FIFO              full + running            mono                       2-stack
    LIFO              stack + running           prefix stack               prefix stack
    skips             full + running            full + mono + cumulative   2-stack + cumulative
    skips + lookback  full + skipped + running  full + 2 mono              two 2-stacks
    arbitrary         hash map + running        multiset / heap            segment tree

    running       one value, updated on every add and remove
    cumulative    one value over the elements that can no longer leave
    full          deque of every element that can still be cancelled
    skipped       deque of skipped elements, kept only to know when they expire
    mono          monotonic deque: full with dominated entries pruned
    prefix stack  each entry stores the aggregate of itself and everything below
    2-stack       queue made of two prefix stacks; when the front one is empty, pour the back one into it

All O(1) amortized, except arbitrary with selectable or associative, which is O(log n); see "Best price across books" in [multiple-data-streams-with-queries.md](multiple-data-streams-with-queries.md).

In the skips rows the 2-stack also serves as full, since popping it returns the element.

## Query over a suffix (last w, with w chosen per query)

                      invertible                selectable                 associative
    FIFO              prefix sums               mono                       segment tree
    LIFO              prefix sums               sparse table               segment tree
    skips             2 prefix sums             full + 2 mono              segment tree
    arbitrary         Fenwick tree              segment tree               segment tree

    prefix sums   deque of running totals; a suffix is the last total minus the one before the cutoff
    sparse table  indexed by right endpoint, so push and pop each touch one column of log n entries

O(log n) per query: binary search for the cutoff, then read the answer at that entry.

- Never is FIFO without eviction; a lookback is just the longest w allowed, so both collapse into the rows above.
- Mono holds exactly the suffix maxima, which is why it answers any suffix. It fails for LIFO because removing the newest element would have to restore what it pruned.
- Skips uses one structure for skipped elements and one for cancellable ones; a suffix starting inside the skipped part is that part's suffix plus all of the cancellable part.

## Engineering decisions

- A single add can pop n entries. If the worst case matters more than the average, a segment tree over a ring buffer gives O(log n) on every operation.
- With a bound on live elements, every deque becomes a preallocated ring buffer; dense ids index directly as id minus the front id.
- With a bounded value domain (price ticks), arbitrary + selectable can be a count per level instead of a heap.
- Expiry only runs on add, so a query answers as of the last add; pass `now` to the query if it can come later.
- Many symbols and both sides: one tracker per (symbol, side), min for asks and max for bids.
- Concurrent readers: single writer publishes the current answer in an atomic.
