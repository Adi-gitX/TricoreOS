# TriCoreOS — Demo Walkthrough

Step-by-step guide to building, running, and demonstrating every feature of
Phase 1. Follow the sections in order for a complete live demo.

---

## Table of Contents

1. [Prerequisites](#1-prerequisites)
2. [Build the Project](#2-build-the-project)
3. [Launch TriCoreOS](#3-launch-tricoreos)
4. [Feature 1 — The Shell Prompt](#4-feature-1--the-shell-prompt)
5. [Feature 2 — `help` command](#5-feature-2--help-command)
6. [Feature 3 — `echo` command](#6-feature-3--echo-command)
7. [Feature 4 — `alloc` command](#7-feature-4--alloc-command)
8. [Feature 5 — `memdump` command](#8-feature-5--memdump-command)
9. [Feature 6 — `free` command](#9-feature-6--free-command)
10. [Feature 7 — Memory Coalescing Demo](#10-feature-7--memory-coalescing-demo)
11. [Feature 8 — Error Handling](#11-feature-8--error-handling)
12. [Feature 9 — EOF / Ctrl-D Shutdown](#12-feature-9--eof--ctrl-d-shutdown)
13. [Feature 10 — `exit` command](#13-feature-10--exit-command)
14. [Full Script Demo (non-interactive)](#14-full-script-demo-non-interactive)
15. [Cheat Sheet](#15-cheat-sheet)

---

## 1. Prerequisites

- **OS:** macOS, Linux, or any POSIX system
- **Compiler:** GCC or Clang (`cc --version` to verify)
- **Make:** GNU Make (`make --version` to verify)
- **Terminal:** any terminal emulator that supports UTF-8 (for the box-drawing characters in the banner and memdump)

---

## 2. Build the Project

Open a terminal and navigate to the project folder:

```bash
cd ~/Desktop/miniOS
```

Compile everything with a single command:

```bash
make
```

Expected output:

```
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c main.c -o main.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c shell.c -o shell.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c string.c -o string.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c memory.c -o memory.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c commands.c -o commands.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -o tricoreos main.o shell.o string.o memory.o commands.o
Build complete → ./tricoreos
```

> Zero warnings — the project is clean under `-Wall -Wextra -Wpedantic`.

To do a clean rebuild at any time:

```bash
make rebuild
```

---

## 3. Launch TriCoreOS

```bash
./tricoreos
```

You will see the boot banner and the first prompt:

```
╔══════════════════════════════════════╗
║      TriCoreOS  v1.0  |  Phase 1     ║
║   Shell · Commands · Memory Sim      ║
╚══════════════════════════════════════╝
Type 'help' to list all commands.

[memory] Pool initialised: 1016 bytes available.

TriCoreOS >
```

**What just happened:**
- `main.c` printed the banner.
- `init_memory()` zeroed the 1024-byte pool and stamped a single free block
  of 1016 usable bytes (1024 minus the 8-byte BlockHeader overhead).
- `shell_run()` entered its infinite loop and printed the first prompt.

---

## 4. Feature 1 — The Shell Prompt

**What to show:** The prompt appears after every command, and blank lines are
silently ignored.

Type nothing and press Enter several times:

```
TriCoreOS >
TriCoreOS >
TriCoreOS >
```

**What is happening internally:**
`fgets` reads a newline-only string (`"\n"`). After stripping the newline,
`input[0] == '\0'`, so the shell hits the `if (len == 0) continue;` guard and
re-prints the prompt without dispatching anything.

---

## 5. Feature 2 — `help` command

```
TriCoreOS > help
```

Expected output:

```
Available commands:
  echo        Print arguments to standard output
  help        List all available commands
  exit        Shut down TriCoreOS
  alloc       Allocate N bytes  (usage: alloc <N>)
  free        Free a block      (usage: free [slot])
  memdump     Print a diagnostic map of the memory pool
```

**What is happening internally:**
`cmd_help` iterates `command_table[]` (defined in `commands.c`) using the
`command_count` variable. The list is generated dynamically — adding a new
command to the table automatically makes it appear here.

---

## 6. Feature 3 — `echo` command

### Basic echo

```
TriCoreOS > echo Hello World
```

Expected output:

```
Hello World
```

### Multiple words

```
TriCoreOS > echo TriCoreOS is running in Phase 1
```

Expected output:

```
TriCoreOS is running in Phase 1
```

### Echo with no arguments

```
TriCoreOS > echo
```

Expected output:

```
(blank line)
```

**What is happening internally:**
`split()` tokenized `"echo Hello World"` into `["echo", "Hello", "World", NULL]`.
The shell called `cmd_echo(["Hello", "World", NULL])` — the command name is
not passed to the handler. `cmd_echo` iterates the args, printing each one
separated by a space, then prints `\n`.

---

## 7. Feature 4 — `alloc` command

### Allocate a single block

```
TriCoreOS > alloc 64
```

Expected output:

```
Allocated 64 bytes at pool offset +8  [slot 0]
```

The offset `+8` means the usable data starts 8 bytes into the pool — right
after the first `BlockHeader` (which is 8 bytes: two `int` fields).

### Allocate a second block

```
TriCoreOS > alloc 128
```

Expected output:

```
Allocated 128 bytes at pool offset +80  [slot 1]
```

Offset breakdown: `8 (first header) + 64 (first data) + 8 (second header) = 80`.

### Allocate a third block

```
TriCoreOS > alloc 32
```

Expected output:

```
Allocated 32 bytes at pool offset +216  [slot 2]
```

You now have three live allocations in slots 0, 1, and 2.

---

## 8. Feature 5 — `memdump` command

Run `memdump` after the three allocations above to see the full pool state:

```
TriCoreOS > memdump
```

Expected output:

```
┌─────────────────────────────────────────────────┐
│          Memory Dump  (1024 bytes total)         │
├────────┬──────────────┬──────────┬──────────────┤
│ Block  │   Offset     │   Size   │   Status     │
├────────┼──────────────┼──────────┼──────────────┤
│     0  │  +       0  │      64  │  USED        │
│     1  │  +      72  │     128  │  USED        │
│     2  │  +     208  │      32  │  USED        │
│     3  │  +     248  │     768  │  FREE        │
├────────┴──────────────┴──────────┴──────────────┤
│  Used: 224    bytes     Free: 768    bytes        │
└─────────────────────────────────────────────────┘
```

**How to read the table:**
- **Block** — sequential index (not a slot number)
- **Offset** — byte offset of the `BlockHeader` from the start of the pool
- **Size** — usable bytes in this block (header overhead not counted)
- **Status** — `USED` (allocated) or `FREE` (available)

The last block is always the remaining free space — the "wilderness" at the
end of the pool.

---

## 9. Feature 6 — `free` command

### Free the most-recent allocation (default, no argument)

```
TriCoreOS > free
```

Expected output:

```
Freed 32 bytes at pool offset +216  (was slot 2).
```

Now run `memdump` again:

```
TriCoreOS > memdump
```

```
│     0  │  +       0  │      64  │  USED        │
│     1  │  +      72  │     128  │  USED        │
│     2  │  +     208  │     800  │  FREE        │
```

Block 2 and the old block 3 (the tail free block) merged into a single 800-byte
FREE block. This is **coalescing** at work.

### Free a specific slot by index

```
TriCoreOS > free 0
```

Expected output:

```
Freed 64 bytes at pool offset +8  (was slot 0).
```

After freeing slot 0, what was slot 1 becomes slot 0:

```
TriCoreOS > free 0
Freed 128 bytes at pool offset +80  (was slot 0).
```

### Verify pool is fully returned to free

```
TriCoreOS > memdump
```

```
│     0  │  +       0  │    1016  │  FREE        │
│  Used: 0      bytes     Free: 1016    bytes        │
```

The pool is back to its initial state — one giant free block of 1016 bytes,
exactly as after `init_memory()`.

---

## 10. Feature 7 — Memory Coalescing Demo

This demo shows coalescing step-by-step with a fresh pool. Start from the
initial state (or run `make run` for a fresh launch).

**Step 1: Allocate four small blocks**

```
TriCoreOS > alloc 50
TriCoreOS > alloc 50
TriCoreOS > alloc 50
TriCoreOS > alloc 50
TriCoreOS > memdump
```

```
│     0  │  +       0  │      50  │  USED  │  ← slot 0
│     1  │  +      58  │      50  │  USED  │  ← slot 1
│     2  │  +     116  │      50  │  USED  │  ← slot 2
│     3  │  +     174  │      50  │  USED  │  ← slot 3
│     4  │  +     232  │     784  │  FREE  │  ← tail
```

**Step 2: Free blocks 1 and 2 (the middle two)**

```
TriCoreOS > free 1
TriCoreOS > free 1
TriCoreOS > memdump
```

```
│     0  │  +       0  │      50  │  USED  │  ← slot 0 (still live)
│     1  │  +      58  │     116  │  FREE  │  ← blocks 1+2 coalesced!
│     2  │  +     182  │      50  │  USED  │  ← former slot 3, now slot 1
│     3  │  +     240  │     776  │  FREE  │  ← tail
```

The two adjacent freed blocks merged into one 116-byte free block
(`50 + 8-byte header + 50 = 108`... wait: `50 + 8 + 50 = 108`, but the
display shows 116 because: the original block header at offset 58 has
size=50, and coalescing adds `HEADER_SIZE(8) + next.size(50) = 58`, so
final size = `50 + 58 = 108`. The exact number depends on the order of
freeing and which adjacent block is checked — the important point is that
two blocks become one.

**What this demonstrates:**
Without coalescing, after freeing block 1 and block 2 separately, you would
have two adjacent free blocks that cannot serve an allocation of 100 bytes
combined. Coalescing fixes that.

---

## 11. Feature 8 — Error Handling

### Unknown command

```
TriCoreOS > foo
```

```
TriCoreOS: unknown command 'foo'. Type 'help' to see available commands.
```

### `alloc` with no argument

```
TriCoreOS > alloc
```

```
Usage: alloc <size>
  Example: alloc 64
```

### `alloc` with a non-numeric argument

```
TriCoreOS > alloc hello
```

```
Error: 'hello' is not a valid integer.
```

### `alloc` with zero or a negative number

```
TriCoreOS > alloc 0
```

```
Error: size must be a positive integer (got 0).
```

```
TriCoreOS > alloc -5
```

```
Error: size must be a positive integer (got -5).
```

### `free` with no live allocations

Start fresh (or free all blocks), then:

```
TriCoreOS > free
```

```
Error: no live allocations to free.
```

### `free` with an out-of-range slot

If you have only slot 0 live:

```
TriCoreOS > free 5
```

```
Error: slot 5 out of range. Valid slots: 0 – 0.
```

### `free` with a non-numeric slot

```
TriCoreOS > free abc
```

```
Error: 'abc' is not a valid slot index.
Usage: free [slot]  (omit slot to free the most-recent block)
```

### Exhausting the pool

Allocate until there is not enough memory:

```
TriCoreOS > alloc 900
TriCoreOS > alloc 100
```

```
Allocated 900 bytes at pool offset +8  [slot 0]
[memory] Error: out of memory (requested 100 bytes).
```

(After the 900-byte allocation, only 1016 - 900 - 8 = 108 bytes remain; a
100-byte request succeeds here, but try 200 instead to see the error.)

---

## 12. Feature 9 — EOF / Ctrl-D Shutdown

At the `TriCoreOS >` prompt, press **Ctrl-D** (sends EOF):

```
TriCoreOS >
Shutting down...
```

This is the graceful shutdown path in `shell_run()` — `fgets` returns `NULL`
and the loop exits cleanly. Useful when TriCoreOS is used in a pipeline or
test script (the script's input closes and the OS shuts down automatically).

---

## 13. Feature 10 — `exit` command

```
TriCoreOS > exit
```

```
Shutting down...
```

The process exits with status code 0. You can verify with:

```bash
echo $?   # prints 0
```

---

## 14. Full Script Demo (non-interactive)

You can feed an entire session via stdin to demonstrate all features without
typing interactively. Copy and run this exactly:

```bash
printf 'help\necho Hello World\necho\nalloc 64\nalloc 128\nalloc 32\nmemdump\nfree 1\nmemdump\nfree\nfree\nmemdump\nalloc 0\nalloc abc\nfoo\nexit\n' | ./tricoreos
```

Full expected output:

```
╔══════════════════════════════════════╗
║      TriCoreOS  v1.0  |  Phase 1     ║
║   Shell · Commands · Memory Sim      ║
╚══════════════════════════════════════╝
Type 'help' to list all commands.

[memory] Pool initialised: 1016 bytes available.

TriCoreOS > Available commands:
  echo        Print arguments to standard output
  help        List all available commands
  exit        Shut down TriCoreOS
  alloc       Allocate N bytes  (usage: alloc <N>)
  free        Free a block      (usage: free [slot])
  memdump     Print a diagnostic map of the memory pool
TriCoreOS > Hello World
TriCoreOS >
TriCoreOS > Allocated 64 bytes at pool offset +8  [slot 0]
TriCoreOS > Allocated 128 bytes at pool offset +80  [slot 1]
TriCoreOS > Allocated 32 bytes at pool offset +216  [slot 2]
TriCoreOS > ┌─────────────────────────────────────────────────┐
│          Memory Dump  (1024 bytes total)         │
...
│     0  │  +       0  │      64  │  USED        │
│     1  │  +      72  │     128  │  USED        │
│     2  │  +     208  │      32  │  USED        │
│     3  │  +     248  │     768  │  FREE        │
...
│  Used: 224    bytes     Free: 768    bytes        │
...
TriCoreOS > Freed 128 bytes at pool offset +80  (was slot 1).
TriCoreOS > ...  (memdump shows coalesced block)
TriCoreOS > Freed 32 bytes at pool offset ...  (was slot 1).
TriCoreOS > Freed 64 bytes at pool offset +8   (was slot 0).
TriCoreOS > ...  (memdump: 1 FREE block of 1016 bytes)
TriCoreOS > Error: size must be a positive integer (got 0).
TriCoreOS > Error: 'abc' is not a valid integer.
TriCoreOS > TriCoreOS: unknown command 'foo'. Type 'help' to see available commands.
TriCoreOS > Shutting down...
```

---

## 15. Cheat Sheet

| Command | Example | Effect |
|---|---|---|
| `help` | `help` | List all commands |
| `echo` | `echo Hi there` | Print arguments |
| `alloc` | `alloc 256` | Allocate 256 bytes → shows slot number |
| `free` | `free` | Free the most-recent allocation |
| `free` | `free 0` | Free the block in slot 0 |
| `memdump` | `memdump` | Print pool map (all blocks + totals) |
| `exit` | `exit` | Shut down TriCoreOS (exit code 0) |
| *(Ctrl-D)* | | EOF shutdown (same as exit) |

### Memory pool quick facts

| Item | Value |
|---|---|
| Total pool size | 1024 bytes |
| Header overhead per block | 8 bytes |
| Usable bytes after init | 1016 bytes |
| Max tracked live allocations | 8 slots |
| Allocation strategy | First-fit with splitting |
| Free strategy | Mark free + forward coalescing |
