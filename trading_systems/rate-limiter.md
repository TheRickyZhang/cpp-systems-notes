# Problem: design a rate limiter. This means we should ensure that no more than cnt orders should pass through over t time.

Progression of design:

Single-threaded solution: maintain a queue of timestamps, where we evict old, check size, then push new.
This has a Time-of-check to Time-of-use (TOCTOU) race

We can guard the evict, check, push critical section with a mutex.

However, if we give up some precision, we can improve this to a single atomic operation.
## Apply **GCRA** (generic cell rate algorithm)
which is concise time-bucket representation:

- Key idea is: say all requests take the same time, and represent theoretical arrival time (TAT) as single number that is when we will be done processing all the current requests. We only allow a new request if it is at least TAT - burst, then set TAT = max(TAT, t) + time.
Note that we have flexibility of burst coefficient (tau) depending on how conservative we want to be.
- Tau = 0 -> will always adhere to rate limit, but only allows evenly-spaced, even if bursts would stay under.
- Tau = time interval - t (ex (b-1)*t = 8 for 5 requests over 10 seconds) -> can exceed the limit by 2x, such as a burst that happens at the moment of a saturated interval.

So we cannot match queue semantics directly, but we can adjust tau depending on how well we want to handle bursts.

The main reason of choosing GCRA over the explicit token bucket representation, which both have the same underlying model, is to have less states to do an atomic CAS:
- Do CAS with the computed TAT; if it fails, re-read TAT and try again with new computed


Example code:
```cpp
struct RateLimiter {
  atomic<int64_t> tat; // theoretical arrival time
  
  // t -> current time, T -> request time, tau -> burst time
  void allow(int64_t t, int T, int tau) {
    int observed = tat.load(memory_order_relaxed);
    while(true) {
      int64_t tatStart = max(tat, t);
      if(tatStart - t > tau) return false; // We are booked more than tau into the future
      int ntat = tatStart + T;
      if(tat.compare_exchange_weak(observed, tatStart + T)) return true;
    }
  }
}
```


Now suppose each caller / key gets its own rate limiter.
We now want a map<id, ratelimiter>, but that concurrent access needs to be locked if we don't have a known id -> slot mapping already.

We can use a reader-writer lock, if we have many readers (allow() queries) and few writers (adding/removing rate limiters)
An issue is that a single lock would introduce contention over its memory, 

So we create multiple shards, each has a shared_mutex and map. We want to ensure mutexes are on different cache lines, so apply alignas(64) on the class.

But now, we must handle cleanup, similar to tombstones in open addressing.
The key difficulty is ensuring that cleanup does not conflict with ongoing reads.
We can actually realize that cleaning is essentially a write of "null" on the map, so we can use the same reader-writer lock to guard access.

```cpp
class KeyedRateLimiter {
  struct alignas(64) Shard {
    shared_mutex mu;
    unordered_map<string, RateLimiter> map;
  };
  array<Shard, 64> shards_;

  Shard& shardFor(const string& id) {
    return shards_[hash<string>{}(id) % shards_.size()];
  }

public:
  bool allow(const string& id) {
    Shard& s = shardFor(id);
    int64_t now = nowNs();
    {
      // reading existing entry
      shared_lock lk(s.mu);
      if (auto it = s.map.find(id); it != s.map.end())
        return it->second.allow(now, T, tau);
    }
    // Adding new entry
    unique_lock lk(s.mu);
    return s.map.try_emplace(id).first->second.allow(now, p_);
  }

  // call periodically from one thread
  void cleanup() {
    int64_t now = nowNs();
    for (auto& s : shards_) {
      // Removing entries
      unique_lock lk(s.mu);
      erase_if(s.map, [&](auto& kv) { return kv.second.idle(now); });
    }
  }
};
```

## Additional follow-ups
Per-client limit: evaluate whether we should store inline with the TAT value, or in a separate id -> params map.

Testing concurrent code:
- Extract logic independent of timing out.
- Freeze time and ensure functionality, use start barrier to manipulate ordering
- Use address sanitizer -> address safety, and thread sanitizer -> track happens-before relationships, so notified of any accesses of same memory that aren't ordered

# Reject-rate alert
It is a very similar problem shape to rate limiter, but beware of the key difference.

Instead of orders, we receive rejects which are basically the same thing (items). But now we report an alert based on when the kth previous item occurred, whereas rate limiting is only affected by items that got accepted in the past.

Rate limiter: check, then conditionally write
Alerter: unconditionally write, then check

- We need to maintain an explicit queue, because we cannot compress our state like GCRA
- If we use a fixed-size queue, we need to know whether the kth oldest item is correct; it may be stale or already updated.
- We can use a futex to guard our logic similarly, which is generally fast if rejects are rare, but struggles under bursts.

- To combat contention, we can pack a cycle number into our timestamp that indicates what cycle it is.
- Use fetch_add to advance the monotonically increasing error count -> wait-free


```cpp
bool handleReject(int64_t ts) {
  uint64_t i = next.fetch_add(1);              // claim my slot
  slot[i % n].store(pack(lap(i), ts));         // tag + timestamp in one word

  if (i + 1 < n) return false;                 // warm-up

  uint64_t j = i + 1 - n;                      // oldest ticket in my window
  for (;;) {
    uint64_t w = slot[j % n].load();
    if (lapOf(w) == lap(j)) return ts - tsOf(w) < timespan;  // got it: compare
    if (lapOf(w) >  lap(j)) return true;                      // lapped: alert
    yield();                                                  // not written yet: wait
  }
}
```

Extensions / alternative solutions
If we really care about latency when our reject amount is hit, spin locks may be better

We can make threads push to queue, and have single thread to this measurement logic to determine whether to call handleAlert()
