#include <stdint.h>

-x == ~x + 1
Shifting by >= 32 bits is UB.

Smaller int values like uint16_t are promoted to int before arithmetic


## Lowest Set Bit
Get: x & -x
Clear: x = x & (x-1)

Builtins:
```cpp
__builtin_popcount(x) // number of set bits
__builtin_clz(x)         // count leading zeroes (to get msb, do 31 - clz)
__builtin_ctz(x)         // count trailing zeroes

```

`<bit>` (C++20, unsigned only), use more often:
```cpp
std::has_single_bit(x) // power of two
std::popcount(x)
std::bit_ceil(x)       // 1 << bit_width(x - 1); 1 << bit_width(x) overshoots when x is a power of two
std::bit_floor(x)      // 1 << (bit_width(x) - 1); bit_floor(x) <= x <= bit_ceil(x)
```

