Walk through compilation -> running main():

Compilation:
- Preprocessing (removed with modules)
- Lexing -> tokens
- Parsing -> AST
- Semantic analysis: type checking, name lookup
- IR generation: lower AST to IR
- Optimization
- Code Generation: machine code, register allocation, instruction scheduling
- Assembly: object file, links includes libraries

Then, ./a.out -> shell forks, execs ./a.out with argv, envp
- Kernel reads file header (ELF), mmaps the segments into the new address space
- In dynamically linked executable, loads interpreter
- linked runs in userspace: loads shared libraries, and does relocations: patches addresses based on where the definition lives
- Jumps to entry point, runs global constructors, then runs main

Note HFT prefers static (copied inline), since it avoids an extra load that the PLT/GOT need to lazily bind

Everything else prefers dynamic, since it allows for memory sharing and shorter compile times on updates.


Compile source file -> object file
Object file is basically machine code with holes in it that need to be filled:
- machine code + variable sections like globals and constants.
- Symbol table for everything it needs to work that isn't defined

Object files -> executable:
Executable can be either static or dynamic
- Static = every hole filled, can be run immediately run
- Dynamic = every hole filled except for ones pointing at shared libraries and the path of dynamic loader

Note that "static library" = just a bunch of object files and index to help linker then they are linked
- Self contained and reproducible
- More performant with link-time optimization and startup
- Better for latency-critical and self-contained programs

While "dynamic library" = already linked and information that helps with being dynamically linked
- Less memory and disk since reused across multiple processes
- More flexible at runtime, allows hookers to modify functions
- Con: ABI breakage, lost optimizations (no inline), costs a jump to the Global Offset Table and memory load per library function call
- Linux distros like Omarchy are dynamic to support frequent fixes without rebuilding
- Solarflare's Onload and glibc are only dynamic, since their main features is swapping impl at runtime




