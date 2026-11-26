Know basics:
Piping |
File / Command transfer < >
First word always command

# Level 0
bandit0
Ssh config, created bandit default info. Do ssh username@address -p port

# Level 1
6y2kwnwK6grgvwvpvLaa2T1cpFEKOhNR
Linux file extensions are just a naming convention.
file -> Get actual file type by identifying magic number signature, or fall back to heuristics

du (disk usage) vs df (disk free) - can disagree when deleted file held open by running process. Generally trust df in the case of conflict

find . (-type f/d) -name "name"
iname -> case insensitive
l -> symlink type

-mindepth, -maxdepth
-mtime -> modified time
-size +100M -> megabytes
Use .

# Level 2
PK8fYLZg2hnHSz83plBL1iEPKdD3QToB

# Level 3
7ZZ2LFrykP2zEyvBl4m3clcL7tGYJPME
Hidden files start with .
Globals and tab completion don't match hidden files, while find does

# Level 4
xzTXq1rDJQVVAzdv5cHq1TQytTWufAMq
Use command file

# Level 5
6C7h9GD8M6ai5nr7wo1RonrzFjj9yIrG
File isn't recursive, so we need to wrap with find:
find -type f -exec file {} +        // -exec to execute command: "file {item}" in bulk (+)
find -type f -size 1033c ! -executable
Normally, size refers to how many blocks (typically each 512 bytes). For exact byte count, use c (for character)

# Level 6
pXa26xhMWaC2SvDotA4r9EgZkulOeSBW
Use -user <> -group <>
Do 2>/dev/null at the end so permission denied errors hidden

# Level 7
Bmnnvf82KzQlfxgAI2d1zYbr1u9pr3E3
Grep matches prefixes by default, use -w for exact word
Do -A, -B, -C with number of lines for above, below, context

# Level 8
VR1ljMayciFxbnUokuQmJFw6QC9VKtub
uniq removes duplicate adjacent values, and prints everything that remains
Use sort <> | uniq -u (-u keeps only items with count 1: -d for dup is complement, and -c prints count alongside)

# Level 9
EjmOSvuAu7sGAHqHVcBDPirRe9T03kxl
For binary files, use strings instead of grep for readable text
strings -n 8 data.txt     // Only runs of 8+ characters

# Level 10
B0s2khmbT9u0geKuOoVGW3JZKhndE3BG
To transform, something like: base64 -d data.txt
Also -p = plain hex dump, -r = revert back to binary

# Level 11
pYfOY6HwUsDj5rL9UvyhU7MCmv8vN5Ro
Transform commands is: tr 'a-z' 'A-Z', will map each character independently via the ranges

# Level 12
GROozWPO8QyN0mGrjUkID0WCYkZiQxrN
xxd: binary <-> hex (sort of stands for: hex dump)
Repeatedly call file to know what type it is to uncompress it
gzip -d <>.gz (-d means dezip, or you can use gunzip alias)
tar bundles many files, others like gzip / bzip2 compress. While tar.gz is both.
Tar command different: use -xf instead of -d

# Level 13
qQYQiHOBPR8zR61qxYqX45quvihF2uzk
Some weird error where the canonical solution of:
ssh -i sshkey.private bandit14@localhost -p 2220
Didn't work for me

# Level 14
sshkey.private (in bandit13's home) - key, not a password
nc 30000 = netcat, which basically syncs stdin/stdout over port 30000
So echo X | nc 30000 -> send X over the socket, nc 30000 > out.txt -> transcribe output of X while running
openssl s_client -> nc with TLS
nmap -p 30000-31000 localhost -> network mapper, list what ports up. Note that localhost is the address, so alternatives could be like 127.0.0.1

# Level 15
pbLYuZtTg4MgaqfJx8jbA9gKKGqM68A7
netcat --ssl localhost 30001

# Level 16
kS0Hf0u5HiXFwKMKFqXvPdOTNGGa0X8V
Probing ports without knowing about them:

ss: reads the socket statistics, but may be limited in scope
ss -tlnp = default for listening tcp sockets (-t/-u/-x for tcp, udp, unix sockets. -l/-a for listening / all)

Note that simplest way, if lots of potential matching ports, is to just loop through all of them
for p in 31046 31518 31691 31790 31960; do
  echo "=== $p ==="
  cat /etc/bandit_pass/bandit16 | ncat --ssl -w 3 localhost $p 2>&1
done

# Level 17
RSA private key returned by the port scan - key, not a password
Note that connecting via -i with SSH key seems require connecting from my home machine instead of laterally in the ssh session
diff a b -> gives output from a, then b, after diff
Use -u for unified format (same as git), -r, -q quick, -i

# Level 18
OQxXZjELndr90zuhOTDYBEomI0SZITXI
~/.profile gets set once per session, while ~/.bashrc gets set every shell
Plain ssh command -> human wants a session, so do full startup including ssh run.
Ssh command with additional steps -> scripted session, don't run startup

# Level 19
KpsOfPkcP7i1FlIExk2QEjyt6dw8dxZI
execve = execute vector environment, is the one place we can switch our effective uid to execute things as other people (such as a script that does so)

# Level 20
4pIjcunZ0fK2vmp3IwfG8Vf7VhxD6pOA
Servers are passive, give address, while clients are active, connect to an address
Use: nc -l -p 30000 (netcat listen) to spin up

# Level 21
bW9kBv5WC3P4yoDyf12LSdGuNz5ka6hY
cron.d = cron directory

# Level 22
RYVux2rHEm9tiXHmLFzuR7Vhx6AZQMEz

# Level 23
gKXDTAXnIz3OBxiPjRZ2uqutUlPZrBsw
The shebang (#!) tells kernel which interpreter should run the file
Note you need to add execute permissions to the script

# Level 24
hVQMk3lJNsmQ7VF3ubyrNNBom7BOgVXv
Know script syntax - basics are:
for i in {0..n}; do
...
done | destination

Note bash also treats | as implicit continuation (otherwise need \)

# Level 25
SoHfqMOEqIX2IYKVciZxvgpR9a2Djx4P

Shell is just a program to run. When sshing, normally it runs bash, but can run arbitrary programs as well.

# Level 26
Copy sshkey from 25
Clever solution: make the text size very large so that more can't show all input at once, then you can use vi -> set shell to bash

# Level 27
STJLJBRRphMxKB392CT4iOr5CbzPU9ER
You can clone with SSH - note that it is just using SSH as a pipe between two processes

# Level 28
y8Yd2ssKcpHpud7UvOSOxwamRMzIGIeQ
Not sure how this was different

# Level 29
git log / git show <commit>
Em7eGtqaMySwNFjCpwzzHhLhospOcdt0

# Level 30
jq9Dfg2rXsfYsWMgFuKlXhphjdH7USgX
Remember git tags?

# Level 31






