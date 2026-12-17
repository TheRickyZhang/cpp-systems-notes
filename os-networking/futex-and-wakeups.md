# Mutex / futex
Scope: how locks are built underneath, on Linux. The C++ API (what a mutex guarantees, which wrapper to use) is in [concurrency/locks.md](../concurrency/locks.md).

Three separate layers:
- Mutex: the contract, which is Platform-independent.
- Futex: the Linux kernel's sleep / wake mechanism. Not a lock, and knows nothing about locks.
- 0 / 1 / 2 scheme: glibc's way of building the mutex contract from a futex. Not guaranteed by the standard; Windows / macOS use other primitives, and a spinlock meets the same contract with no futex.

## Futex
### Why it exists
Problem: thread B wants a lock that thread A holds. What should B do until A releases it?

1. Spin (loop checking the lock in user space)
   - B occupies a core doing nothing useful
2. Sleep, by asking the kernel (only the scheduler can stop running a thread and resume it later)
   - Costs a syscall (~100s of ns+)
   - Old approach: the lock itself lives in the kernel (e.g. System V semaphores), so every lock and unlock is a syscall

Futex: lock state lives in user memory.
- Uncontended (nobody waiting): one atomic op, no kernel
- Contended: syscall to sleep / wake

Lost wakeup: if A unlocks and wakes between B's check and B's sleep, B sleeps forever. So `futex_wait` rechecks the value and sleeps as one atomic step.

### What it is

- Futex = a kernel wait queue named by a user-space address, via the `futex(2)` syscall.
- Futex word = the 32-bit int at that address (we often refer to this as a "futex"; don't get confused)
  - Stores both the queue address and value
- For `int x`: the kernel uses the address (&) to pick the queue, and its value to compare in wait
- Queues are created on first wait and dropped when empty; no create / destroy syscalls

Two operations:
- `futex_wait(addr, expected)`: atomically check `*addr == expected`, and if so sleep on addr's queue; else return immediately
- `futex_wake(addr, n)`: wake up to n sleepers on addr's queue

So this shape can provide the underlying impl for many different use cases:

| Caller | Value means | Calls |
|---|---|---|
| mutex lock, contended | 0 / 1 / 2 lock state | `futex_wait(addr, 2)` |
| semaphore acquire, empty | available count | `futex_wait(addr, 0)` |
| condition variable wait | notify sequence number | `futex_wait(addr, seq_read)` |
| `atomic<int>::wait(old)` | your value | `futex_wait(addr, old)` |

C++20 `atomic::wait` / `notify_*` is the portable wrapper across different operating systems.

## Mutex on a futex: three states
0 = unlocked
1 = locked, no waiters
2 = locked, maybe waiters

Two atomic operations are used:
- `compare_exchange(expected, new)`: write `new` only if the value is `expected`; returns whether it did
- `exchange(new)`: write `new` unconditionally; returns the old value

```cpp
enum { UNLOCKED = 0, LOCKED = 1, CONTENDED = 2 };
std::atomic<int> state{UNLOCKED};

void lock() {
    // Fast path, no kernel
    int expected = UNLOCKED; // must be an lvalue, overwritten on failure but unused

    // atomically: UNLOCKED -> LOCKED, else no-op
    bool took_it = state.compare_exchange_strong(expected, LOCKED);
    if (took_it) return;

    // Slow path: someone else holds it
    while (true) {
        int old = state.exchange(CONTENDED);
        if (old == UNLOCKED) return;       // was free, so our write took it
        futex_wait(&state, CONTENDED);     // held: sleep unless state already changed
    }
}

void unlock() {
    int old = state.exchange(UNLOCKED);
    if (old == CONTENDED) futex_wake(&state, 1);   // LOCKED means no waiters: skip the syscall
}
```

Trace, A holds the lock while B arrives:
```
A lock     compare_exchange(0, 1) succeeds    state = 1   A holds
B lock     compare_exchange(0, 1) fails
           exchange(2) returns 1              state = 2   B sleeps
A unlock   exchange(0) returns 2              state = 0   A wakes B
B wakes    exchange(2) returns 0              state = 2   B holds
B unlock   exchange(0) returns 2              state = 0   wakes nobody
```

## Mutex vs spinlock
Sleeping costs two context switches (~µs each). Spin ([spinlock.cpp](../concurrency/spinlock.cpp)) only when the wait is shorter than that and the holder is sure to be running: a critical section of a few instructions, threads pinned to their own cores.
- If the holder is preempted, every spinner burns its whole timeslice
- Adaptive mutex: spin briefly, then `futex_wait`

