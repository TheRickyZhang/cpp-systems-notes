Remember execve: execute vector with environment
Basically loads an entirely new program to the same process ID.

# Level 0
Get familiar with basic memory structure and approximately understanding assembly code (stack grows down, stack pointer below, base pointer above)
We use little endian because object addresses are the lower address, so expanding into higher memory addresses (rightwards) makes more sense. But programs will display them as big-endian (normal human order).

# Level 1
O8dJypubLr

getenv() will return char* to the environment variable. NOTE that environment variables are actually copied to the same address space as the program by the kernel on start!
Need to run export for programs to implicitly take in shell variables.

Use wc for word count
Use xxd for binary <-> hexadecimal

# Level 2
0h8Tj5fxbv

Doing python3 -c -> will act as command, ie immediately return with output (like printf)
Note you NEED to wrap the source code with ''

# Level 2
# Level 2
# Level 2
# Level 2
# Level 2



