Laziness: the kernel defers the frame until first touch. mmap()/brk only record a valid virtual range (a VMA); malloc on top is only bookkeeping.
Page = chunk of virtual memory, frame = chunk of RAM (typically same size). Not the page cache, which is the kernel's cache of file contents ([files-and-io.md](files-and-io.md)).

Dereference path: virtual address -> TLB -> page table walk -> physical frame -> cache hierarchy
- TLB is the cache; the page table is the real record, a sparse tree walked (not searched) by indexing with address bit chunks
- TLB miss != page fault. TLB miss is cheap, since just hardware involved in walking page table.
- No entry in page table = page fault: trap to kernel, which checks the address against the process's VMAs

Possible ways to handle page fault:
- Valid, anonymous (heap, stack): demand zero, allocate a zero-filled frame
- Valid, file-backed (mmap'd file, the executable): copy from page cache, else read from disk (slowest, will sleep)
- Copy-on-write (from fork()): the only case where the PTE is present. A write to the read-only shared frame is a permission fault, and the kernel copies it.
- Invalid: SIGSEGV, a signal whose default action is terminate

Then the kernel writes the PTE and re-executes the instruction, which fills the TLB.

# Pre-touching
Preallocating at startup isn't enough: the first touch of each page still faults. Write one byte per page up front.
- A write, not a read: reading anonymous memory maps the shared zero page, so the first write faults again
- One byte is enough since the mapping is per page
- MAP_POPULATE does the same inside mmap

# Huge pages
In order of importance:
1. TLB reach: entry count is fixed, but each entry covers 2MB instead of 4KB, so fewer TLB misses over a large working set
2. Shorter walk: one fewer level
3. Fewer first-touch faults: one per 2MB

Page-walk caches are the other walk optimization: cache prefix key -> lower levels instead of walking the whole tree.

When implementing:
- Transparent huge pages (mode always, never, or madvise), or explicit hugetlbfs (preferred for lower latency)
- Huge pages = more internal fragmentation (might only use a small amount of a huge page). Also more difficult to get contiguous memory from kernel.

Caches are indexed by physical addresses, as otherwise it would be ambiguous where the same virtual address can map to different physical addresses in different processes.
- An exception is that the L1 cache is virtually indexed, physically tagged because we can guarantee that virtual -> physical mapping keeps the last 12 bits untouched, so they would always go to the same set across different processes
