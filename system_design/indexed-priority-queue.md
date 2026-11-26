Suppose we have multiple books that publish add(priceLevel, quantity) queries, and we want to maintain bbo for each book and also for all books total.

We can use a multiset.

Another solution is to use heap with lazy deletion to remove stale values, which has lower constant factor.
- Pop the top bbo in heap if it is not equal to the current book's bbo
- Since each push popped at most once, cost is log n amortized (but n log n worst)

The best solution is to index the heap directly to get guaranteed n log n: 
- Maintain key -> heap position map that is kept in sync via sift_up/down operation.
- Difficult to implement from scratch

