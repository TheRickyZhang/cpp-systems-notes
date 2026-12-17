# Locks
Scope: the C++ API, i.e. what each type guarantees and when to use it. How a mutex is implemented underneath (futex, 0 / 1 / 2 states, when the kernel is involved) is in [os-networking/futex-and-wakeups.md](../os-networking/futex-and-wakeups.md).

Lower -> higher level; each layer is built on the one above it in the table.

| Layer | Types | Role |
|---|---|---|
| Mutex | `mutex`, `shared_mutex` | The actual mutual exclusion lock |
| RAII wrapper | `scoped_lock`, `unique_lock`, `shared_lock` | Holds a mutex for a scope |
| Waiting | `condition_variable` | Sleep/wait on top of a `unique_lock`: [condition-variables.md](condition-variables.md) |

## Mutexes

### std::mutex
Is the actual mutual exclusive lock.
- Usually not accessed directly, put in unique_lock or scoped_lock.
- The standard specifies only the contract, not representation. On Linux (glibc) it is a futex with states 0/1/2
- See [futex-and-wakeups.md](../os-networking/futex-and-wakeups.md#mutex-on-a-futex-three-states)

### std::shared_mutex
Reader-writer lock: many readers (shared) or one writer (exclusive).
- Implementation-wise, involves a reader count, a flag for active writer, and waiting writers
- Pros: Use when reads are frequent and having parallel readers helps
- Cons: possible writer starvation and less predictable performance

## RAII wrappers
Exclusive wrappers call `lock()`, shared ones call `lock_shared()`, so which wrapper works with which mutex depends on the interface the mutex supports. Examples: [locks.cpp](locks.cpp).

| Wrapper | Mode | Works with | State | Adds |
|---|---|---|---|---|
| `scoped_lock` (C++17) | exclusive | both | `M&` each | Locks many at once, deadlock-free. Replaces `lock_guard` |
| `unique_lock` | exclusive | both | `M*`, `bool owns` | Unlock/relock, defer, movable |
| `shared_lock` | shared | `shared_mutex` only | `M*`, `bool owns` | Shared-mode `unique_lock` |

## Deadlock
Needs all four conditions (Coffman); break any one to prevent it.

```
Condition           Meaning                                Break it with
Mutual exclusion    one holder at a time                   lock-free / immutable data
Hold and wait       hold one lock, wait for another        take all locks at once (scoped_lock)
No preemption       a lock can't be taken away             try_lock, release everything on failure
Circular wait       A waits on B, B waits on A             global lock order
```

`scoped_lock(a, b)` calls `std::lock`: lock one, `try_lock` the rest, on failure release all and retry. So argument order doesn't matter.
