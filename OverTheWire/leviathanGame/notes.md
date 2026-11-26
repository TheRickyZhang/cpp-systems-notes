vim - will run vim with contents from stdin. So doing command | vim - gives vim navigation over temporary data view.

# Level 1
PiXaSWQqHq
Use ltrace to determine system calls

# Level 2
ERJ9jTYWXE
strace to trace stack
Use single quotes to escape everything - all literal characters

# Level 3
PiEpxxknZH

Kernel does NOT adhere to suid when running under tracing (ptrace)
Alternatives are to object dump

# Level 4
XIyBbRwAPt

When using file: setuid = runs as owner, not stripped = names available during debugging,
Normally x86-64 is 64 bit and passes first few arguments in registers.
i386 (32 bit) instead passes arguments on stack, making exploits much easier

objdump -d = disassemble

# Level 5
Bub9gZ3BGU

Well-known bug where you must read a file with ints instead of char for -1 EOF case, but that is actually a distraction
Note we can get around hard-coded paths with a symlink.

Hard-link (same inode, default in ln) vs soft-link (point to inode)
Hard link must abide by same permissions
Real programs use O_NOFOLLOW to refuse to follow symlinks
ln -s new old (link soft new old) : verify with ls -l old, expect -> new

# Level 6
JRGj9iWNOb

# Level 7
3zrlkaPTfH

