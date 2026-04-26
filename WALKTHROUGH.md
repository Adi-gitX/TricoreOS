# TriCoreOS — Phase 2 Walkthrough

A complete, step-by-step demo of the full TriCoreOS simulation. This document
walks through every module — both the ones built in Phase 1 (shell, commands,
string, memory) and the ones added in Phase 2 (file system, scheduler, math) —
and shows live commands you can type at the prompt.

If you only want a one-page overview, read `README.md`. For a feature tour
with test scenarios, read `GUIDE.md`.

---

## Table of Contents

1. [Prerequisites](#1-prerequisites)
2. [Build the Project](#2-build-the-project)
3. [Launch TriCoreOS](#3-launch-tricoreos)
4. [Module Map](#4-module-map)

### Phase 1 Modules (carried into Phase 2)
5. [The Shell Prompt](#5-the-shell-prompt)
6. [`help` command](#6-help-command)
7. [`echo` command](#7-echo-command)
8. [`clear` command](#8-clear-command)
9. [`alloc` command](#9-alloc-command)
10. [`memdump` command](#10-memdump-command)
11. [`free` command](#11-free-command)
12. [Memory Coalescing Demo](#12-memory-coalescing-demo)

### Phase 2 Modules (new)
13. [Virtual File System — `touch`](#13-virtual-file-system--touch)
14. [Virtual File System — `write`](#14-virtual-file-system--write)
15. [Virtual File System — `read`](#15-virtual-file-system--read)
16. [Virtual File System — `ls` and `stat`](#16-virtual-file-system--ls-and-stat)
17. [Virtual File System — `rm`](#17-virtual-file-system--rm)
18. [Script Execution — `run`](#18-script-execution--run)
19. [Cooperative Scheduler — `start` the counter](#19-cooperative-scheduler--start-the-counter)
20. [Scheduler — `ps` and `kill`](#20-scheduler--ps-and-kill)
21. [Calculator — `calc`](#21-calculator--calc)

### Wrap-up
22. [Cross-subsystem Demo (alloc + fs + scheduler)](#22-cross-subsystem-demo-alloc--fs--scheduler)
23. [Error Handling](#23-error-handling)
24. [EOF / Ctrl-D Shutdown](#24-eof--ctrl-d-shutdown)
25. [`exit` command](#25-exit-command)
26. [Full Script Demo (non-interactive)](#26-full-script-demo-non-interactive)
27. [Cheat Sheet](#27-cheat-sheet)

---

## 1. Prerequisites

- **OS:** macOS, Linux, or any POSIX system (the scheduler uses `<sys/select.h>` and `<sys/time.h>`; on Windows use WSL or MSYS2)
- **Compiler:** GCC or Clang (`cc --version` to verify)
- **Make:** GNU Make (`make --version` to verify)
- **Terminal:** any terminal emulator that supports UTF-8 (for the box-drawing characters in the banner, `memdump`, `ls`, and `ps`)

---

## 2. Build the Project

Open a terminal and navigate to the project folder:

```bash
cd ~/Desktop/phases/TriCoreOS_second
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
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c fs.c -o fs.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c scheduler.c -o scheduler.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -c math.c -o math.o
gcc -Wall -Wextra -Wpedantic -std=c99 -g -o tricoreos main.o shell.o string.o memory.o commands.o fs.o scheduler.o math.o
Build complete → ./tricoreos
```

Zero warnings — the project is clean under `-Wall -Wextra -Wpedantic`.

To do a clean rebuild at any time:

```bash
make rebuild
```

---

## 3. Launch TriCoreOS

```bash
./tricoreos
```

You will see the boot banner and three subsystem init lines:

```
╔══════════════════════════════════════════════╗
║        TriCoreOS  v2.0  |  Phase 2           ║
║   Shell · VFS · Scheduler · Memory · Math    ║
╚══════════════════════════════════════════════╝
Type 'help' to list all commands.

[memory] Pool initialised: 1016 bytes available.
[fs] Virtual file system ready (16 slots, 31-char names).
[sched] Scheduler ready. No tasks running. Type 'start' to launch the counter.

TriCoreOS >
```

**What just happened (boot order in `main.c`):**
1. Banner printed.
2. `init_memory()` zeroed the 1024-byte pool and stamped a single free block of 1016 usable bytes (1024 minus the 8-byte `BlockHeader`).
3. `fs_init()` cleared all 16 file slots in the virtual file system table.
4. `scheduler_init()` cleared the task table — **no task is auto-registered**. The user opts in by running `start`.
5. `shell_run()` entered its REPL — printing the first prompt and starting the `select()`-driven idle loop.

Boot order matters: **memory → fs → scheduler → shell**, because `fs` allocates from `memory`, and `shell` calls `scheduler_tick` while idle.

---

## 4. Module Map

| Module | Phase | Role |
|---|---|---|
| `main.c` | 1 | Boot stub — initialises subsystems then enters the REPL |
| `string.c` / `string.h` | 1 (extended in 2) | Hand-rolled string library — no `<string.h>` ever included |
| `memory.c` / `memory.h` | 1 | 1 KB first-fit allocator with splitting + forward coalescing |
| `shell.c` / `shell.h` | 1 (rewritten in 2) | The REPL — now `select()`-driven so the scheduler ticks while idle |
| `commands.c` / `commands.h` | 1 (extended in 2) | Dispatch table mapping command name → handler function |
| `fs.c` / `fs.h` | **2** | 16-slot virtual file system; each file owns one allocator block |
| `scheduler.c` / `scheduler.h` | **2** | Cooperative task scheduler — no threads, ticks from the shell |
| `math.c` / `math.h` | **2** | `my_atoi`, `is_numeric`, `my_pow`, `my_sqrt`, `my_abs`, `my_min`, `my_max` |

Phase 1 modules are still load-bearing in Phase 2 — the file system uses
`os_alloc` / `os_free`, the calculator uses `math.c`, and every command line
still goes through `string.c::split` for tokenisation.

---

## Phase 1 Modules (carried into Phase 2)

## 5. The Shell Prompt

**What to show:** the prompt appears after every command, and blank lines are silently ignored.

Type nothing and press Enter several times:

```
TriCoreOS >
TriCoreOS >
TriCoreOS >
```

**What is happening internally:**
`fgets` reads a newline-only string (`"\n"`). After stripping the newline, `input[0] == '\0'`, so the shell hits the `if (len == 0) continue;` guard and re-prints the prompt without dispatching anything.

In Phase 2 there is one extra wrinkle: between each prompt, the shell calls `select()` with a 100 ms timeout. Each timeout, `scheduler_tick()` runs — so even an "idle" prompt is doing useful work in the background.

---

## 6. `help` command

```
TriCoreOS > help
```

Expected output:

```
Available commands:
  echo        Print arguments to standard output
  help        List all available commands
  clear       Clear the terminal screen
  exit        Shut down TriCoreOS
  alloc       Allocate N bytes        (alloc <N>)
  free        Free a block            (free [slot])
  memdump     Print the memory pool diagnostic map
  ls          List virtual files
  touch       Create an empty file    (touch <file>)
  write       Write text to a file    (write <file> <text...>)
  read        Print a file's contents (read <file>)
  rm          Delete a file           (rm <file>)
  stat        Show file metadata      (stat <file>)
  run         Run a script file       (run <file>)
  start       Start counter task      (start [interval_ms])
  ps          List running scheduler tasks
  kill        Kill a task             (kill <id>)
  calc        Calculator              (calc 2 + 3 | calc sqrt 9)
```

**What is happening internally:**
`cmd_help` iterates `command_table[]` (defined in `commands.c`) using the `command_count` variable. The list is generated dynamically — adding a new command to the table automatically makes it appear here.

---

## 7. `echo` command

### Basic echo

```
TriCoreOS > echo Hello World
Hello World
```

### Multiple words

```
TriCoreOS > echo TriCoreOS is running in Phase 2
TriCoreOS is running in Phase 2
```

### Echo with no arguments

```
TriCoreOS > echo

```

(Prints a blank line.)

**What is happening internally:**
`split()` tokenised `"echo Hello World"` into `["echo", "Hello", "World", NULL]`. The shell called `cmd_echo(["Hello", "World", NULL])` — the command name itself is stripped before the handler sees the args. `cmd_echo` iterates the args, printing each one separated by a space, then prints `\n`.

---

## 8. `clear` command

New in Phase 2.

```
TriCoreOS > clear
```

The terminal screen clears and the cursor returns to the top-left corner. The next prompt appears at the top.

**What is happening internally:**
`cmd_clear` prints two ANSI escape sequences: `\033[2J` (clear screen) and `\033[H` (move cursor home). It then `fflush(stdout)` so the effect is immediate.

---

## 9. `alloc` command

The `alloc` command is the user-facing window into `memory.c`. It tracks each allocation in a slot-indexed registry (separate from the allocator's own block headers) so you can later free by slot number.

### Allocate a single block

```
TriCoreOS > alloc 64
Allocated 64 bytes at pool offset +8  [slot 0]
```

The offset `+8` means the usable data starts 8 bytes into the pool — right after the first `BlockHeader` (which is 8 bytes: two `int` fields).

### Allocate a second block

```
TriCoreOS > alloc 128
Allocated 128 bytes at pool offset +80  [slot 1]
```

Offset breakdown: `8 (first header) + 64 (first data) + 8 (second header) = 80`.

### Allocate a third block

```
TriCoreOS > alloc 32
Allocated 32 bytes at pool offset +216  [slot 2]
```

You now have three live allocations in slots 0, 1, and 2.

---

## 10. `memdump` command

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

The last block is always the remaining free space — the "wilderness" at the end of the pool.

---

## 11. `free` command

### Free the most-recent allocation (default, no argument)

```
TriCoreOS > free
Freed 32 bytes at pool offset +216  (was slot 2).
```

Now run `memdump`:

```
TriCoreOS > memdump
│     0  │  +       0  │      64  │  USED        │
│     1  │  +      72  │     128  │  USED        │
│     2  │  +     208  │     800  │  FREE        │
```

Block 2 and the old block 3 (the tail free block) merged into a single 800-byte FREE block. This is **forward coalescing** at work.

### Free a specific slot by index

```
TriCoreOS > free 0
Freed 64 bytes at pool offset +8  (was slot 0).
```

After freeing slot 0, what was slot 1 becomes slot 0 (the registry shifts down):

```
TriCoreOS > free 0
Freed 128 bytes at pool offset +80  (was slot 0).
```

### Verify the pool is fully returned to free

```
TriCoreOS > memdump
│     0  │  +       0  │    1016  │  FREE        │
│  Used: 0      bytes     Free: 1016    bytes        │
```

The pool is back to its initial state — one giant free block of 1016 bytes, exactly as after `init_memory()`.

---

## 12. Memory Coalescing Demo

This demo shows coalescing step-by-step with a fresh pool. Type `exit` and re-launch with `./tricoreos`, or just keep going if you've already returned the pool to `1016 FREE`.

**Step 1: Allocate four small blocks**

```
TriCoreOS > alloc 50
TriCoreOS > alloc 50
TriCoreOS > alloc 50
TriCoreOS > alloc 50
TriCoreOS > memdump
```

```
│     0  │  +       0  │      50  │  USED        │  ← slot 0
│     1  │  +      58  │      50  │  USED        │  ← slot 1
│     2  │  +     116  │      50  │  USED        │  ← slot 2
│     3  │  +     174  │      50  │  USED        │  ← slot 3
│     4  │  +     232  │     784  │  FREE        │  ← tail
```

**Step 2: Free blocks 1 and 2 (the middle two)**

```
TriCoreOS > free 1
TriCoreOS > free 1
TriCoreOS > memdump
```

```
│     0  │  +       0  │      50  │  USED        │  ← slot 0 (still live)
│     1  │  +      58  │     108  │  FREE        │  ← blocks 1+2 coalesced!
│     2  │  +     174  │      50  │  USED        │  ← former slot 3, now slot 1
│     3  │  +     232  │     784  │  FREE        │  ← tail
```

The two adjacent freed blocks merged into one larger free block. Without coalescing they would remain two separate 50-byte holes that could never satisfy a 100-byte request.

**Limitation:** the allocator coalesces *forward only* (it merges with the next neighbour, not the previous one). If you free in reverse-adjacency order you may still see small holes — documented in `README.md`.

---

## Phase 2 Modules (new)

## 13. Virtual File System — `touch`

The VFS is a flat 16-slot table; each file holds one block from `memory.c`.

```
TriCoreOS > touch hello.txt
Created 'hello.txt'.
```

A `touch` of an existing file is rejected:

```
TriCoreOS > touch hello.txt
fs: 'hello.txt' already exists.
```

**What is happening internally:**
`fs_create` validates the name (non-empty, ≤31 chars), checks for duplicates, finds an unused slot via `find_free_slot`, copies the name with `my_strncpy`, and marks the slot in-use. No allocator memory is consumed yet — `data` is `NULL` until you write something.

---

## 14. Virtual File System — `write`

```
TriCoreOS > write hello.txt the quick brown fox
Wrote 19 byte(s) to 'hello.txt'.
```

`write` auto-creates the file if it doesn't exist, so the prior `touch` is optional:

```
TriCoreOS > write notes.txt phase 2 is fun
Wrote 15 byte(s) to 'notes.txt'.
```

`write` replaces the contents (it does not append). The previous block is `os_free`'d before the new one is `os_alloc`'d, so the pool stays tight.

### Escape sequences

`write` understands three escapes inside the text:

| Escape | Becomes |
|---|---|
| `\n` | newline |
| `\t` | tab |
| `\\` | backslash |

This makes multi-line scripts possible:

```
TriCoreOS > write greet.sh echo line one\necho line two\necho line three
Wrote 41 byte(s) to 'greet.sh'.
```

**What is happening internally:**
`cmd_write` re-joins the args (which `split` chopped on whitespace) into a single buffer, translating escapes as it goes, then hands the buffer to `fs_write`. `fs_write` calls `os_alloc(len + 1)` for the file's data block (the +1 leaves room for a trailing `'\0'`) and copies the bytes in.

---

## 15. Virtual File System — `read`

```
TriCoreOS > read hello.txt
the quick brown fox
```

A non-existent file returns a clean error:

```
TriCoreOS > read nope.txt
read: 'nope.txt' not found.
```

An empty (touched but never written) file prints `(empty)`:

```
TriCoreOS > touch blank.txt
Created 'blank.txt'.
TriCoreOS > read blank.txt
(empty)
```

**What is happening internally:**
`fs_read` looks up the slot, returns the `data` pointer and `size` via out-params, and `cmd_read` writes the bytes to stdout one at a time. If the last byte is not a newline, `cmd_read` adds one so the next prompt sits on its own line.

---

## 16. Virtual File System — `ls` and `stat`

### `ls` — list every file with its size

```
TriCoreOS > ls
┌────────────────────────────────┬──────────┐
│ Name                           │   Size   │
├────────────────────────────────┼──────────┤
│ hello.txt                      │     19 B │
│ notes.txt                      │     15 B │
│ greet.sh                       │     41 B │
│ blank.txt                      │      0 B │
├────────────────────────────────┴──────────┤
│   4 file(s),    75 byte(s) total            │
└───────────────────────────────────────────┘
```

When the table is empty:

```
TriCoreOS > ls
│  (no files)                    │          │
│   0 file(s),     0 byte(s) total            │
```

### `stat` — show metadata for one file

```
TriCoreOS > stat hello.txt
Name : hello.txt
Slot : 0
Size : 19 byte(s)
Data : allocated in pool
```

For an empty file:

```
TriCoreOS > stat blank.txt
Name : blank.txt
Slot : 3
Size : 0 byte(s)
Data : (empty)
```

---

## 17. Virtual File System — `rm`

```
TriCoreOS > rm notes.txt
Removed 'notes.txt'.
```

Non-existent files return an error:

```
TriCoreOS > rm nope.txt
fs: 'nope.txt' not found.
```

**What this proves:**
`rm` calls `os_free` on the file's data pointer, returning those bytes to the 1 KB pool. Run `memdump` before and after — the pool genuinely reclaims the space.

```
TriCoreOS > memdump
... shows file's USED block ...
TriCoreOS > rm hello.txt
Removed 'hello.txt'.
TriCoreOS > memdump
... that block is now FREE (and possibly coalesced with neighbours) ...
```

This is the load-bearing connection between the file system and the Phase 1 allocator.

---

## 18. Script Execution — `run`

The `run` command reads a virtual file and executes each line as a shell command. This is the single feature that ties together shell + commands + VFS.

```
TriCoreOS > write demo.sh echo first line\necho second line\ncalc 5 + 7
Wrote 41 byte(s) to 'demo.sh'.
TriCoreOS > read demo.sh
echo first line
echo second line
calc 5 + 7
TriCoreOS > run demo.sh
first line
second line
12
```

**Recursion is depth-capped at 4.** A script that calls `run` on itself will halt cleanly:

```
TriCoreOS > write loop.sh run loop.sh
Wrote 12 byte(s) to 'loop.sh'.
TriCoreOS > run loop.sh
run: max recursion depth (4) reached.
```

**What is happening internally:**
`cmd_run` reads the file via `fs_read`, walks the buffer one character at a time, and on every `\n` or `\r` calls `shell_execute_line` (the public dispatcher exposed in `shell.h`). The same tokeniser, command table, and dispatch path used at the prompt is used for every script line.

---

## 19. Cooperative Scheduler — `start` the counter

The scheduler infrastructure is ready at boot, but **no task is auto-registered**. You opt in by running `start`. This is the demo that proves the OS is more than a glorified CLI: a background task runs on its own clock while the prompt stays usable.

### Default interval (5 seconds)

```
TriCoreOS > start
Started 'counter' as task #0 (every 5000 ms).
```

Now sit at an empty prompt for ~6 seconds without typing. You will see:

```
TriCoreOS >
[counter] tick #1
TriCoreOS >
```

Wait another 5 seconds:

```
[counter] tick #2
TriCoreOS >
```

Type a command immediately after a tick — it works normally. The prompt was never blocked.

### Custom interval

`start` accepts an optional millisecond argument so you can speed the demo up:

```
TriCoreOS > start 1000
Started 'counter' as task #1 (every 1000 ms).
```

Now ticks fire roughly once per second. The minimum allowed is 100 ms (the `select()` timeout granularity).

```
TriCoreOS > start 50
start: interval must be >= 100 ms.
TriCoreOS > start abc
Usage: start [interval_ms]   (default 5000)
```

### What is happening internally

- `cmd_start` calls `scheduler_start_counter(interval_ms)`, which is a thin wrapper over `scheduler_add` that pre-fills the task name and the built-in `counter_tick` callback.
- `shell_run` calls `wait_for_input()` instead of plain `fgets`.
- `wait_for_input` calls `select()` with `STDIN_FILENO` and a 100 ms timeout.
- Every timeout, `scheduler_tick()` runs. It checks each task: `if (now_ms() - last_run_ms >= interval_ms) fire()`.
- After firing, `wait_for_input()` redraws `TriCoreOS > ` so the cursor lands on a fresh line.
- When stdin actually has data (you typed something), `select()` returns >0, `wait_for_input` returns, and `fgets` reads your line.

There are **no threads**. The shell hands off CPU 100 ms at a time to the scheduler, and the scheduler hands it right back.

---

## 20. Scheduler — `ps` and `kill`

### `ps` — list running tasks

Before you run `start`, the table is empty:

```
TriCoreOS > ps
┌─────┬──────────────────┬───────────┬──────────┐
│ ID  │ Name             │ Every(ms) │  Ticks   │
├─────┼──────────────────┼───────────┼──────────┤
│     │  (no tasks)      │           │          │
└─────┴──────────────────┴───────────┴──────────┘
  0 task(s) running.
```

After `start` (and a couple of ticks):

```
TriCoreOS > ps
┌─────┬──────────────────┬───────────┬──────────┐
│ ID  │ Name             │ Every(ms) │  Ticks   │
├─────┼──────────────────┼───────────┼──────────┤
│   0 │ counter          │      5000 │        2 │
└─────┴──────────────────┴───────────┴──────────┘
  1 task(s) running.
```

The `Ticks` column is the number of times the task has fired since `start`.

### `kill` — stop a task by id

```
TriCoreOS > kill 0
Killed task #0.
TriCoreOS > ps
│     │  (no tasks)      │           │          │
  0 task(s) running.
```

Wait 10+ seconds — no further `[counter] tick` lines appear. The task is genuinely gone.

Trying to kill a task that doesn't exist:

```
TriCoreOS > kill 99
kill: no task with id 99.
```

You can `start` again afterwards — it will be assigned a fresh task id.

---

## 21. Calculator — `calc`

A tiny integer calculator that drives `math.c`. Two forms:

```
calc <a> <op> <b>     ops: + - * / % ^
calc sqrt <n>
```

Operators must be standalone tokens (the shell splits on whitespace, so `2+3` is one token; `2 + 3` is three).

### Basic arithmetic

```
TriCoreOS > calc 12 + 8
20
TriCoreOS > calc 12 - 8
4
TriCoreOS > calc 12 * 7
84
TriCoreOS > calc 100 / 7
14
TriCoreOS > calc 17 % 5
2
```

### Exponentiation (uses `my_pow`)

```
TriCoreOS > calc 2 ^ 10
1024
TriCoreOS > calc 5 ^ 4
625
```

### Square root (uses `my_sqrt`)

```
TriCoreOS > calc sqrt 144
12
TriCoreOS > calc sqrt 200
14
TriCoreOS > calc sqrt 9
3
```

### Error handling

```
TriCoreOS > calc 5 / 0
calc: division by zero.
TriCoreOS > calc 10 % 0
calc: modulo by zero.
TriCoreOS > calc 2 ^ -3
calc: negative exponent.
TriCoreOS > calc abc + 5
calc: operands must be integers.
TriCoreOS > calc 5 ?? 3
calc: unknown operator '??'.
```

---

## 22. Cross-subsystem Demo (alloc + fs + scheduler)

This is the strongest test — it exercises every subsystem in one session.

```
TriCoreOS > alloc 200
Allocated 200 bytes at pool offset +8  [slot 0]

TriCoreOS > touch big.txt
Created 'big.txt'.

TriCoreOS > write big.txt one two three four five six seven
Wrote 33 byte(s) to 'big.txt'.

TriCoreOS > memdump
... two USED blocks: the explicit alloc (200 B) and the file (34 B) ...

TriCoreOS > start
Started 'counter' as task #0 (every 5000 ms).

TriCoreOS > ps
... the counter task is now running on its own clock ...

TriCoreOS > free
Freed 200 bytes at pool offset +8  (was slot 0).

TriCoreOS > rm big.txt
Removed 'big.txt'.

TriCoreOS > memdump
│     0  │  +       0  │    1016  │  FREE        │
```

Pool is back to one giant free block — the file system, the explicit allocator, and the scheduler all worked simultaneously, and nothing leaked.

---

## 23. Error Handling

Every command path returns a clean error; nothing crashes, nothing corrupts the pool.

| Input | Output |
|---|---|
| `foo` | `TriCoreOS: unknown command 'foo'. Type 'help' to see available commands.` |
| `alloc` | `Usage: alloc <size>` |
| `alloc hello` | `Error: 'hello' is not a valid integer.` |
| `alloc 0` | (silent — `os_alloc` returns NULL and `cmd_alloc` returns) |
| `alloc 9999` | `[memory] Error: out of memory (requested 9999 bytes).` |
| `free` *(nothing live)* | `free: no tracked allocations.` |
| `free 5` *(only slot 0)* | `free: slot 5 out of range (0..0).` |
| `touch` | `Usage: touch <file>` |
| `write onlyfilename` | `Usage: write <file> <text...>` |
| `read missing` | `read: 'missing' not found.` |
| `rm missing` | `fs: 'missing' not found.` |
| `stat missing` | `stat: 'missing' not found.` |
| `run missing` | `run: 'missing' not found.` |
| `start abc` | `Usage: start [interval_ms]   (default 5000)` |
| `start 50` | `start: interval must be >= 100 ms.` |
| `kill 99` | `kill: no task with id 99.` |
| `calc 5 / 0` | `calc: division by zero.` |
| `calc nope + nope` | `calc: operands must be integers.` |

Run any of these — the shell keeps prompting and the scheduler keeps ticking.

---

## 24. EOF / Ctrl-D Shutdown

At the `TriCoreOS >` prompt, press **Ctrl-D** (sends EOF):

```
TriCoreOS >
Shutting down...
```

This is the graceful shutdown path in `shell_run()` — `fgets` returns `NULL` and the loop exits cleanly. Useful when TriCoreOS is used in a pipeline or test script (the script's input closes and the OS shuts down automatically).

---

## 25. `exit` command

```
TriCoreOS > exit
Shutting down...
```

The process exits with status code 0. You can verify with:

```bash
echo $?   # prints 0
```

---

## 26. Full Script Demo (non-interactive)

You can feed an entire session via stdin to demonstrate most features at once. The scheduler tick won't fire (the input stream closes before 5 s elapses), so this script focuses on the deterministic parts.

```bash
printf '%s\n' \
  'help' \
  'echo Hello World' \
  'alloc 64' \
  'alloc 128' \
  'memdump' \
  'free' \
  'memdump' \
  'touch demo.sh' \
  'write demo.sh echo first line\necho second line\ncalc 5 + 7' \
  'read demo.sh' \
  'run demo.sh' \
  'ls' \
  'stat demo.sh' \
  'calc 2 ^ 10' \
  'calc sqrt 144' \
  'rm demo.sh' \
  'ls' \
  'memdump' \
  'ps' \
  'start' \
  'ps' \
  'kill 0' \
  'ps' \
  'exit' \
  | ./tricoreos
```

To watch the scheduler fire, run `./tricoreos` interactively, type `start`, then wait at the prompt — the counter ticks every 5 seconds. Or speed it up with `start 1000` for one tick per second.

---

## 27. Cheat Sheet

### Commands

| Command | Example | Effect |
|---|---|---|
| `help` | `help` | List all commands |
| `echo` | `echo Hi there` | Print arguments |
| `clear` | `clear` | Clear the terminal screen |
| `exit` | `exit` | Shut down (exit code 0) |
| `alloc` | `alloc 256` | Allocate 256 bytes → shows slot number |
| `free` | `free` / `free 0` | Free most-recent / specific slot |
| `memdump` | `memdump` | Print pool map |
| `ls` | `ls` | List virtual files |
| `touch` | `touch a.txt` | Create empty file |
| `write` | `write a.txt hi\nworld` | Write text (with `\n`/`\t`/`\\`) |
| `read` | `read a.txt` | Print file contents |
| `stat` | `stat a.txt` | Show file metadata |
| `rm` | `rm a.txt` | Delete file (frees its block) |
| `run` | `run a.sh` | Execute file as commands |
| `start` | `start` / `start 1000` | Launch counter task (default 5000 ms) |
| `ps` | `ps` | List scheduler tasks |
| `kill` | `kill 0` | Stop a task by id |
| `calc` | `calc 12 * 7` | Calculator (`+ - * / % ^`) |
| `calc sqrt` | `calc sqrt 144` | Integer square root |
| *(Ctrl-D)* |  | EOF shutdown (same as exit) |

### Memory pool quick facts

| Item | Value |
|---|---|
| Total pool size | 1024 bytes |
| Header overhead per block | 8 bytes |
| Usable bytes after init | 1016 bytes |
| Max tracked live allocations | 8 slots |
| Allocation strategy | First-fit with splitting |
| Free strategy | Mark free + forward coalescing |

### File system quick facts

| Item | Value |
|---|---|
| Max files | 16 |
| Max filename length | 31 chars |
| Storage backend | `os_alloc` from `memory.c` |
| Persistence | None — all files vanish on exit |
| Namespace | Flat (no directories) |

### Scheduler quick facts

| Item | Value |
|---|---|
| Max tasks | 8 |
| Built-in task | `counter` — registered on demand via `start` (default 5000 ms, min 100 ms) |
| Tick source | `select()` 100 ms timeout in `shell.c` |
| Threading | None — cooperative, single-threaded |
| Time base | `gettimeofday` (POSIX) |

### Boot order

```
init_memory      → 1016-byte free block at offset 0
fs_init          → 16 empty file slots
scheduler_init   → clears task table (no task running until 'start')
shell_run        → enters the REPL (select-driven idle loop)
```
