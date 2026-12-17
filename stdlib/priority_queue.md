# Binary heap (std::priority_queue)
A complete binary tree stored level by level in a vector: no pointers, no gaps.

```
index    0   1  2   3  4  5
value    9   7  8   3  5  6
level    0   1      2
```

- parent(i) = (i - 1) / 2, children(i) = 2i + 1 and 2i + 2
- Invariant (max-heap): parent >= children. Siblings are unordered, so only the top is known.

```
push         append, then sift up: swap with parent while larger          O(log n)
pop          move last to root, then sift down: swap with larger child    O(log n)
make_heap    sift down each i from n/2 - 1 to 0                           O(n), most nodes sit near the bottom
```

Locality: top levels share cache lines, deeper ones cost about a miss per level (i -> 2i). A 4-ary heap halves the height and keeps the children adjacent.
