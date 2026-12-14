Illustrative Problem: Tail-call optimization with Fibonacci

Start from a naive Fibonacci implementation, then improve to a tail-recursive version. Explain time and space costs along the way.
Naive:
```cpp
int fib(int n) {
  if(n < 2) return n;
  return fib(n-1) + fib(n-2);
}
```
## Time complexity: O(f(n))
imagine the function calls as a binary tree. Each node is a function call, with leaves resolving to base case. Since the base case is always 1s or 0s, we have f(n) one leaves, and <= f(n) zero leaves. (We can also remove zero case to have exactly f(n) leaves). Since # non-leaf nodes = # leaf nodes - 1, we thus have O(4 * f(n)) nodes, and O(4 * f(n)) time, where it is known that f(n) grows with (golden ratio) ^ n.

## Space complexity: O(n)
execution resolves through dfs on this tree. Thus only the max height of the tree of calls are active at once, and each call pays a [stack frame](#what-needs-a-stack-slot) which has constant space, so we have O(n) space.

Optimized:
```cpp
int fib(int n, int x, int y) {
  if(n == 0) return x;
  return fib(n-1, y, x + y);
}
int fib(int n) {
  return fib(n, 0, 1);
}
```

Idea of tail call optimization: a tail call is a call whose result we return unchanged, with nothing left to run after (here it is to the same function, i.e. tail recursion). The callee can then reuse the caller's stack frame, if the compiler does this optimization ([how](#how-the-frame-is-reused)). To move the + into the call, use n to count steps and pass in x+y, similar to iteration.

## Time Complexity: O(n)
The optimized code compiles to a loop: each step overwrites n, x, y in place, which is constant work. So O(n) time.

## Space Complexity: O(1)
Only if the compiler does the optimization (not guaranteed; GCC/Clang do at -O2), otherwise still O(n).


# In-depth discussion
What is a stack frame?

The stack region belonging to one active call (so naive fib has up to n at once).

For the first fib version, a given frame has:
- The return address: the instruction after the `call`. So fib(4)'s `call` pushes it as the start of fib(3)'s stack frame
- Any locals that need to survive an internal function call. Here, that would be n and the value of fib(n-1), since n is used in n-2, and fib(n-1) must be added to fib(n-2) at the end. fib(n-2) does not need a slot in the stack frame, since we will already get its value in the return register, and we just need to then add fib(n-1) to that return register before `ret`.

Nuance: the compiler may use callee-saved registers instead of slots, but saving those takes frame space too. ([details](#what-needs-a-stack-slot))

## What needs a stack slot
Intuitively, every function has a known stack frame size at compile-time. Actually adding/removing it from the stack happens at runtime.
Generally, anything of the usage pattern:

```cpp
int a;
call();
use a;
```

will require a slot allocated to a.
The compiler is conservative: if the call is guarded by runtime branch, the slot is reserved whether or not call() happens.

## How the frame is reused
Intuition:
main() { f(x) } -> f(x) { return g(x+1); } can be simplified to just: main() { g(x+1); }
- With a recursive call the stack frames have the same layout, so reuse is trivial.
- In general it requires that nothing runs after the call (e.g. destructors) and no pointer to a local is passed along.

So instead of `call` (push return address, jump) and later `ret`, we overwrite our arguments (not needed anymore) and `jmp`. So the return location in main, for instance, stays the same.


Tail calls are particularly important in functional languages as a stand-in for loops.
They are generally never the best unique alternative, compared to plain loops.
