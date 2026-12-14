NUMA = non-uniform memory access
- It is an access model; most often referred to as NUMA system / machine / node
- Memory on closer nodes is faster to access than that of further nodes
- Uniform memory access is simpler, but NUMA becomes worth it when scaling up, particularly in high-throughput multithreaded systems.

Instruction Set Architecture (ISA): The vocabulary/guidelines associated with hardware
- x86-64 (Intel, AMD): legacy/mature, is a bit messy and power-inefficient
- ARMv9 (Apple+): efficient and well-designed, weaker memory model (be more specific with memory orderings)
- RISC-V: (Open Source): Good for academia, embedded, research
Microarchitecture: specific design of an ISA
A good analogy is between the C++ standard and various implementation of the standard

# Machine word
Machine word = width of a general-purpose register (64 bits on x86-64 / AArch64)

Consequences:
- Pointers: must fit in a register, so pointer size = word size; same for `size_t`, `ptrdiff_t`, `uintptr_t`. `int` stays 32 bits
- Addressable memory: word is only an upper bound on virtual address space. x86-64 uses 48 of the 64 bits (57 with 5-level paging); physical address width is separate again
- Arithmetic: <= word is one instruction; wider (`__int128`) takes several (`add` + `adc`, `mul` result split across `rdx:rax`)
- Atomics: aligned word-sized load/store is one instruction, so cannot tear. 16 bytes needs `cmpxchg16b`
- Calling convention: args <= word go in a register; System V passes structs up to two words in registers, hence "pass small things by value"
- Alignment: pointers force 8-byte struct alignment; `malloc` aligns to two words
- Word-at-a-time: bitset ops and `strlen`/`memcpy`-style loops handle 8 bytes per step (the /64 factor)
- Complexity: word-RAM model assumes O(1) ops on words of >= log n bits, which is why indexing / hashing an int is O(1)

Not the same as "word" in instruction and type names, which is a frozen historical size:
x86 / Windows   WORD = 16 (8086 register), DWORD = 32, QWORD = 64; hence `dword ptr`, `qword ptr`, `movq`
ARM             word = 32, doubleword = 64

SIMD = single instruction, multi data
Implemented with larger-size SIMD registers, widths depend on instruction set:
SSE = 128 bits (4 ints/instruction), AVX2 = 256 bits, AVX-512 = 512 bits, aka xmm/ymm/zmm registers. Remember to specify -march=X for the right machine architecture

Larger registers generally better but can sometimes require more shuffling.

# Some notes from Algorithmica
x86 lea instruction = load effective address, does ax + b for a = 2, 4, 8, so actually helps with multiplying by 3, 5, and 9 faster

Conditional jump = uses special flags register populated by previous instructions such as cmp.
Many instructions also read/write FLAGS register as byproduct, which can be leveraged by compilers

push, pop, call, ret are syntactic sugar for the underlying stack mechanisms
