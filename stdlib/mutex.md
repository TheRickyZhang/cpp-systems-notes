This is about std::mutex, which is heavier than the general mutex concept.

A minimal mutex is 4 bytes, which occurs in languages like rust. But we prefer to have additional fields to provide more functionality:

- Owner thread id -> int: who owns this lock? Useful for cases like recursive locking, error-checking, recovering if the original locking thread died.
- Number of users: for bookkeeping, organization
- Recursion count -> int: only for recursive mutexes, though this is usually a design smell that can be reworked
- Spin budget: for adaptive mutexes that spin a while before sleeping

C++ pays at runtime; rust makes most misuse impossible, but has some risk.
