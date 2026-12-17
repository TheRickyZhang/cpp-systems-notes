# std::map vs std::unordered_map
`map`: red-black tree, O(log n), sorted. `unordered_map`: chained hash table ([unordered_map.md](unordered_map.md)), O(1) average, O(n) worst.

Tree wins when you need:
- Order: sorted iteration, `lower_bound` / range queries, min / max
- A worst-case bound: no rehash spike, no bad hash degrading to O(n)
- A key with a cheap `<` but no good hash (pair, tuple)
- Iterators that stay valid across inserts

Both allocate a node per element.

## Alternatives
`std::flat_map` (C++23), `boost::container::flat_map`: sorted vector, binary search.
- Contiguous, no allocation per element
- Cost: insert / erase are O(n) and invalidate iterators, so for read-mostly maps

Handle sizes: [libraries.md](libraries.md).
