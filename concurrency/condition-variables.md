A condition variable solves the problem of not doing wasted work when a thread is blocked by some condition

Conceptually, a condition variable is just a list of threads. It is always used with a lock, but the lock isn't included within the condition variable because the lock is tied to the data it protects, not the condition, so it is possible for it to be used with multiple condition variables.

Here is the typical structure of usage:
We have producer threads and consumer threads, and shared state is passed as references to both.
The canonical answer is a MPMC queue. The shared state is the queue, ie buffer and head/tail indices.

The producer:
- Locks
- Modifies shared state (pushes item to queue)
- Notifies the condition variable
- Unlocks

(Note that notifying the condition variable often moved outside lock release for performance, since otherwise cv might be notified, but the producer still holds lock)

The consumer:
- Locks
- While the predicate is false, cv.wait. (only proceed if queue is not empty and we hold lock)
- Process item

Mainly use cv.wait(lock, predicate), which is same as while(!predicate) { cv.wait(lock); }
- `lock` must be a `unique_lock`: wait unlocks while sleeping and relocks on wake
- The while loop is required, since the predicate can be false on return:
  - Spurious wakeups: woken with the condition still false
  - Stolen wakeups: a third thread takes the mutex between notify and reacquire
- After that, it is guaranteed that predicate = true, and that we hold the lock.

Example: https://en.cppreference.com/w/cpp/thread/condition_variable.html
- We have a worker and main thread; we can "pass" to worker thread by setting ready = true in a lock, then cv.notify_one(). Then, it passes the cv.wait(lock, [](){return ready;}), which does work then "sends back" to main by setting processed = true, lock.unlock(), cv.notify_one(). Main has cv.wait(lock, [](){return processed;}). Finally worker.join() -> merge process back.

## Semaphore alternative
`std::counting_semaphore`: when the predicate is just a count, it replaces mutex + cv + counter.
- `acquire()` waits until count > 0 then decrements; `release()` increments and wakes
- No owner, unlike a lock: any thread can release
- `binary_semaphore` = max count 1

