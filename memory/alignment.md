Know the terminology: cache coherence is a fundamental mechanism that ensures all processors have the same view of memory (all cores agree on the value of a cache line).
- MESI is the standard protocol.

False sharing is the large performance penalty that cache coherence causes when different threads modify variables independently on the same cache line.
- Same cost as real contention: an atomic goes from ~20ns uncontended to ~200ns when its line bounces between cores.

To prevent false sharing, such as a SPSC queue, use:
```cpp
alignas(hardware_destructive_interference_size)
```

To encourage sharing for data that should be accessed together, use:
```cpp
alignas(hardware_constructive_interference_size)
```
Note that while it is very natural for this to be universally applicable in single-threaded structs, it has downside of over-aligning them, so we can't use it everywhere.

Note that in most cases both equal sizeof(L1 cache), but when compiling to multiple targets we can have constructive <= destructive.
