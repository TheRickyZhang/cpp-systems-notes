"Cost of jumping" for random access is the prefetcher

# Array vs linked list
Big-O favors the list for middle insert / erase (O(1) vs O(n)); the array usually wins anyway:
- Traversal: array addresses are predictable, so lines are prefetched and loads overlap. A list's next address is known only after the previous load finishes (pointer chasing): up to a miss per node, one at a time.
- Finding the insert position in a list is that slow O(n) walk; the array's shift is a memmove.
- Density: a list node adds two pointers and an allocator header, and each is its own malloc.

List wins when you already hold the iterator (LRU, order queue at a price level), need stable references, or elements are expensive to move. Intrusive lists drop the separate allocation.
