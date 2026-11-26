Pretty generic but approximately:
Given stream of values at monotonic times
Want to find the largest value seen within last N seconds before.
-> can just have queue, but maintain monotonic ordering to discard irrelevant entries

If varying the length of query window, use binary search to find the corresponding stopping points

Expand to min, average, etc.




