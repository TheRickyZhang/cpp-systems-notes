# What the compiler may and may not do
O0, O1, O2, O3 = optimization aggression

Note that even on O3, compiler must still preserve semantics of the program, which may miss some optimizations.

For instance, floating point addition is not associative, so cannot pipeline this effectively:
```cpp
vector<double> v = {...};
double a = 0.0;
for(int i = 0; i < n; i++) {
  a += v[i];
}
```

However, we can still manually separate into 4 accumulators, which will produce same sum in real math, but not necessarily in floating point math:
```cpp
vector<double> v = {...};
double a1{}, a2{}, a3{}, a4{};
for(int i = 0; i < n; i += 4) {
  a1 += v[i];
  a2 += v[i+1];
  a3 += v[i+2];
  a4 += v[i+3];
}
double a = a1 + a2 + a3 + a4;
```

## Contract Programming / Undefined Behavior
Example that has slightly different behavior on different platforms: right-shifting a negative integer, left-shifting by more than 31 bytes
Can use assume() or __built_in_unreachable to indicate to compiler

- Compilers often quite bad at optimizing operations that involve memory reads and writes.
- Use __restrict__ to indicated pointers don't overlap

# Calls
## Function Inlining
We generally prefer to inline to avoid the overhead pushing/popping from the stack, which usually requires knowledge that some registers' contents won't change.

Inlining is more difficult with:

## Tail Call Elimination

# Code layout
`[[unlikely]]`
- Attribute that modifies compiler-generated machine code layout (totally separate from branch predictor CPU)
- Instead of inlining the calls, we have a jump on the unlikely condition to a totally separate section, so that the "hot" code is contiguous
- Which improves instruction fetching / branch prediction as a result

# Whole program and target
- Static libraries can use link-time optimization, though to be safe with optimizations you can have header-only
- Tell compiler what targets to support with -march. You can also use pragmas to just optimize a single compilation unit, or have multiversioned functions
- -fprofile-generate -> .gcda flog data -> -fprofile-use -> ~10-20% speedup
