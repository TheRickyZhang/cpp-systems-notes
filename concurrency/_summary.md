# Concurrent vs parallel
- Concurrent: tasks in progress over the same stretch, possibly taking turns on one core
- Parallel: running at the same instant, on different cores

Threads share memory, not a core: the scheduler spreads them across cores. Locks are still needed on one core, since OS threads are preempted anywhere.

Key question:
How do you make multi-threaded systems deterministic?

- Try to make scheduling irrelevant by giving each thread a predetermined chunk of work, and make combination step deterministic
- Introduce sequence numbers
- Partition mutable state among threads

# Lock vs Lock-free

| | Lock ([locks.md](locks.md)) | Lock-free ([atomics_and_memory_order.md](atomics_and_memory_order.md)) |
|---|---|---|
| What | Use a mutual exclusion primitive to ensure exclusive access. Simpler correctness. | Built from atomic operations with progress guarantee. Think of smaller scale locks on a fundamental per-thread level. |
| Preserve invariant by | Holding lock | Atomic logic. Often needs extra data. |
| Block with | std::condition_variable | atomic::wait() / sleep() |
| Issues | Deadlock, ordering, priority inversion, convoying (long processes increase average wait) | ABA problem, starvation, hazard pointers for dynamic memory |
| Use when | Low contention, small critical section | Simple enough to reason about. Can have bad tail latency since not wait-free. |
