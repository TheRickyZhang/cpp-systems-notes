# Hash map
`hash(key) % cap` picks a bucket. Collision = two keys in one bucket.

Load factor = n / cap. Past the max, allocate a bigger array (~2x) and reinsert everything: O(n), amortized O(1) like vector. `reserve(n)` up front avoids the latency spike.

## Chaining: what `std::unordered_map` is forced into
Bucket = linked list of heap nodes. Two promises in the standard force this:
- References and pointers to elements survive a rehash. So each element needs a spot that never moves, its own node; a rehash just relinks nodes.
- A bucket API (`bucket(key)`, walk one bucket), which assumes a list per bucket.

Amortized O(1) is not a reason: open addressing gets it too.

Iterators, unlike references, are invalidated by a rehash. An iterator is a position in the walk (some implementations carry the bucket index to know where `++` goes), and a rehash reshuffles the order. The element didn't move; its place in the order did. libstdc++ iterators are bare node pointers and often survive, but that isn't promised.

Cost: one allocation and one pointer chase per element. Max load 1.0.

## Open addressing: give up the promise
One flat array of slots. Hash to a slot; if taken, probe forward until the key or an empty slot. No per-element allocation, far fewer cache misses. But a rehash moves every entry, so references dangle.
- Python dict takes this route: objects are already pointers, so a slot is just hash + key ptr + value ptr, kept at most ~2/3 full. Since 3.6 it's split into a sparse index table and a dense entry array in insertion order, which is why dicts are ordered, and saves memory.
- In C++: `absl::flat_hash_map`, `boost::unordered_flat_map` (no bucket API either). `absl::node_hash_map` keeps reference stability.

## Swiss table, one fix at a time
Start from plain open addressing with linear probing. Each step fixes a problem left by the one before.

**1. Tags.** Problem: every slot you step past costs a full key compare (for strings, a pointer chase and a memcmp), and nearly all are misses. Slots are big, so a probe sequence spans many cache lines.
Fix: a separate array of one control byte per slot (struct of arrays): empty, or a 7-bit fingerprint of the hash. Compare your key's fingerprint against the tags; do the real key compare only on a tag match (~1 in 128 false hits). Most probes become a 1-byte check in a small array that stays in cache.

**2. SIMD groups.** Problem: still one tag at a time: load, compare, branch, and branches on random data mispredict.
Fix: 16 tags per group. One load, one compare → 16-bit match mask; another → empty mask. Walk the match mask's set bits. The probe sequence now steps over groups, not slots (Abseil jumps between groups quadratically); within a group, it's that one compare.

**Stopping rule.** A group on the path with an empty slot and no match means the key is absent. Insert and lookup walk the same group sequence, and insert takes the first free slot on it, so a present key would have landed in that empty slot. This needs only the shared path, not linear probing, plus one invariant: the slot was empty back then too, i.e. a full slot never reverts to empty.

**3. Tombstones.** Problem: erase breaks that invariant. A and B have overlapping paths; A's group was full, so B went on to a later group. Erase A by emptying its slot, and lookup(B) stops at that fake gap and misses.
Fix: erase leaves a tombstone, neither full nor empty.
- Lookup: not empty and never matches, so keep going
- Insert: may reuse it, but only after a full lookup to an empty slot; otherwise a copy of the key further along gets duplicated. Remember the first tombstone passed and insert there.

**4. Rehash in place.** Problem: under churn (size flat, many inserts and erases), empties drain toward zero: erase never creates one, and most new keys fill a real empty rather than a tombstone.
- Hits don't care: a key's distance was fixed at insert, and the tombstones in front replace keys lookup walked past anyway
- Misses, and every insert (it must prove absence first), stop only at an empty, so they scan further and further

Fix: count real elements and non-empty slots (difference = tombstones). When non-empty reaches max load (7/8), rehash: at the same size if real elements alone are well under it, else grow. Always growing would bloat a map that holds 1000 keys forever. 7/8 is affordable because a group check is so cheap.

**5. Overflow byte (Boost).** Problem: a miss still runs until an empty slot, and tombstones push that further out until the cleanup.
A tombstone only answers "should lookup keep going past this group?" Boost stores that answer directly.
Fix: group = 15 slots + 1 overflow byte. An insert that finds a group full and moves on sets one of its 8 bits, chosen by its hash. New stopping rule: no match and my bit clear → stop, even in a full group.
- A mini Bloom filter: each bit covers 1/8 of hashes. Clear = nothing like me went past; set = maybe, keep probing. A false maybe costs a probe, never a wrong answer.
- Slots are only full or empty, so erase just empties the slot. It leaves the bits, which record that something passed, and a delete doesn't undo that history.
- Misses usually stop at the first group (~7 in 8), which is mostly why Boost wins benchmarks. Cost: bits only clear on rehash, so after churn misses get a little longer.

## Takeaways
- Scan a small dense array, touch the big data rarely
- A cheap filter before the expensive check
- SIMD to replace per-element branches
- Giving up a guarantee (reference stability) is what buys the layout

## Open addressing sketch
```cpp
// There are also typename KeyEqual and Allocator, but these are the important ones.
template<typename Key, typename T, typename Hash>
class unordered_map {
  struct Bucket {
    enum State : uint8_t {
      Empty, Full, Tomb
    };
    // Align storage for <K, V>
  };

  // We choose open addressing over separate chaining for speed, locality.
  vector<Bucket> mp;
  int n;
  float max_load;
  Hash h;
  int tombs;

  /*
   * resolve key logic:
   * T find(Key k)
   *   int pos = hash(k) % cap;
   *   f(i, cap-1)
   *     j = probe(pos, i);
   *     if(full(j) && key matches)
   *        return mp[j];
   *     else if(empty(j))
   *        return null;
   */

  /*
   * void insert(Key k, T v)
   *    ... resolve key
   *    mp[x] = v;
   *    n++;
   */

  /*
  * iterator<T> erase(Key k)
  *   ... resolve key
  *   mp[x] = Tomb;
  *   n--;
  *   tombs++;
  */

  // These will invalidate iterators:
  // Rehash if tombs gets too large proportional to cap
  // Resize if map gets too large, similar to vector.

  // Any single operation or rehash should have strong exception guarantee, so long as hash / KeyEqual are noexcept.
};
```
