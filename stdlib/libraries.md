Main libraries:
gcc/gnu lib -> libstdc++ (linux): simplicity, ABI stability
llvm/clang lib -> libc++ -> (macos): compactness, cleverness
msvc -> MSVC stl -> (windows)

Generally, macos has more concise structures, but gives up some performance compared to linux.

Common differences:
## std::string
gcc = 32 bytes, inline 15 bytes, will store a pointer to its inline storage
clang = 24 bytes, inline 22 bytes, has single bit for whether inline or not

## std::deque
gcc -> 512 byte block size / 1 element, low wasted space for small deques
Total is 80 bytes
clang -> 4096 byte block size / 16 elements, fewer allocations and doesn't degrade to linked list
Total is 48 bytes

(Note: deque iterators are very heavy at 32 bytes!)

## std::unordered_map
gcc -> 16/24 bytes per node, will skip hash for fast types
clang -> 24 bytes per node, always stores hash

gcc -> 56 bytes handle, adds two caching fields
clang -> 40 bytes per handle

## std::map
gcc -> 48 bytes, contains an extra right pointer which allows O(1) end access instead of O(log n). Also contains a comparator field which is entirely useless (should be folded with no_unique_address if not for ABI stability)
clang -> 24 bytes
