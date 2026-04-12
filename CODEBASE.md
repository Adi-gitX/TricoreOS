# TriCoreOS — Phase 1 Codebase Explained

A complete, file-by-file breakdown of every design decision, data structure,
algorithm, and architectural choice made in Phase 1.

---

## Table of Contents

1. [Project Overview](#1-project-overview)
2. [Architecture Diagram](#2-architecture-diagram)
3. [Dependency Graph](#3-dependency-graph)
4. [main.c — Boot Sequence](#4-mainc--boot-sequence)
5. [string.h / string.c — Custom String Library](#5-stringh--stringc--custom-string-library)
6. [memory.h / memory.c — Memory Subsystem](#6-memoryh--memoryc--memory-subsystem)
7. [commands.h / commands.c — Command Subsystem](#7-commandsh--commandsc--command-subsystem)
8. [shell.h / shell.c — The Interactive Shell](#8-shellh--shellc--the-interactive-shell)
9. [Makefile — Build System](#9-makefile--build-system)
10. [End-to-End Data Flow](#10-end-to-end-data-flow)
11. [Key Design Decisions](#11-key-design-decisions)
12. [What Phase 2 Can Build On](#12-what-phase-2-can-build-on)

---

## 1. Project Overview

TriCoreOS is a **simulated command-line operating system** that runs entirely
in user space. It mimics three core OS responsibilities:

| Responsibility | Module | Simulates |
|---|---|---|
| User interaction | `shell.c` | Terminal / TTY driver |
| Process requests | `commands.c` | System-call dispatch table |
| Resource management | `memory.c` | Physical RAM + allocator |

The constraint that makes this educational: **no `<string.h>`**. Every string
utility is hand-rolled, which forces you to understand exactly what those
functions do under the hood.

---

## 2. Architecture Diagram

```
┌─────────────────────────────────────────────────────┐
│                     main.c                          │
│   (boot banner → init_memory() → shell_run())       │
└───────────────────────┬─────────────────────────────┘
                        │ calls
                        ▼
┌─────────────────────────────────────────────────────┐
│                    shell.c                          │
│                                                     │
│  while(1):                                          │
│    fgets(input)          ← reads from stdin         │
│    strip newline         ← my_strlen()              │
│    split(input, tokens)  ← my_strtok() internally  │
│    shell_execute(tokens) ─────────────────────────┐ │
└───────────────────────────────────────────────────┼─┘
                                                    │ linear scan
                                                    ▼
┌─────────────────────────────────────────────────────┐
│                  commands.c                         │
│                                                     │
│  command_table[] ──► cmd_echo()                     │
│                  ──► cmd_help()                     │
│                  ──► cmd_exit()      → exit(0)      │
│                  ──► cmd_alloc() ────────────────┐  │
│                  ──► cmd_free()  ────────────────┤  │
│                  ──► cmd_memdump()───────────────┤  │
└─────────────────────────────────────────────────┼──┘
                                                  │ calls
                                                  ▼
┌─────────────────────────────────────────────────────┐
│                   memory.c                          │
│                                                     │
│  static char MEMORY[1024]                           │
│  ┌──────┬────────┬──────┬────────┬──────┬────── ─ ─┐│
│  │ Hdr  │ data   │ Hdr  │ data   │ Hdr  │ data     ││
│  └──────┴────────┴──────┴────────┴──────┴────── ─ ─┘│
│                                                     │
│  os_alloc()  — first-fit + split                    │
│  os_free()   — mark free + coalesce                 │
└─────────────────────────────────────────────────────┘
```

---

## 3. Dependency Graph

```
main.c
 ├── memory.h   (init_memory)
 └── shell.h    (shell_run)

shell.c
 ├── shell.h
 ├── commands.h (command_table, command_count)
 └── string.h   (my_strcmp, my_strlen, split)

commands.c
 ├── commands.h
 ├── string.h   (my_strcmp, is_numeric via simple_atoi)
 └── memory.h   (os_alloc, os_free, memory_base, memory_dump)

memory.c
 └── memory.h

string.c
 ├── stddef.h   (NULL only — no string functions)
 └── string.h
```

`string.c` sits at the bottom of the dependency tree — it has **no
project-level dependencies**, making it the safest module to unit-test in
isolation.

---

## 4. `main.c` — Boot Sequence

```c
int main(void) {
    // 1. Print banner
    printf("╔══════════════════════════════════════╗\n");
    ...

    // 2. Initialise simulated RAM
    init_memory();

    // 3. Enter interactive shell (never returns unless exit/EOF)
    shell_run();

    return 0;
}
```

**Why this order matters:**
`init_memory()` must run before `shell_run()` because the very first command
a user might type is `alloc`. If the pool were uninitialised, `os_alloc` would
detect `mem_initialized == 0` and print an error — but it's cleaner to
guarantee the pool is ready before the prompt ever appears.

`main.c` deliberately contains **zero logic** beyond sequencing. Its only job
is to wire the subsystems together in the right order — a pattern that makes
future phases easy: Phase 2 adds `init_filesystem()` here, Phase 3 adds
`init_scheduler()`, and `main.c` stays a three-line boot stub.

---

## 5. `string.h` / `string.c` — Custom String Library

### Why a custom library?

The constraint "no `<string.h>`" is not arbitrary. An OS kernel cannot rely on
libc; it must implement or carry its own string primitives. This module is
the proof-of-concept for that independence.

### Functions

#### `my_strlen`

```c
int my_strlen(const char *s) {
    int len = 0;
    while (s[len] != '\0') len++;
    return len;
}
```

Walks the string one byte at a time until the null terminator. Returns `int`
(not `size_t`) because the rest of the project uses `int` for sizes — this
avoids signed/unsigned comparison warnings everywhere.

Used in `shell.c` to find and strip the `\n` that `fgets` appends.

---

#### `my_strcmp`

```c
int my_strcmp(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0' && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}
```

Returns `0` when strings are identical, negative when `a < b`, positive when
`a > b`. The `(unsigned char)` cast is critical: without it, characters above
127 would compare as negative numbers, giving wrong ordering for non-ASCII
input.

Used in `shell.c`'s `shell_execute()` to match the typed command name against
every entry in `command_table[]`.

---

#### `my_strcpy`

```c
char *my_strcpy(char *dst, const char *src) {
    char *origin = dst;
    while ((*dst++ = *src++) != '\0') ;
    return origin;
}
```

The classic idiom: assign-and-test in one expression. Copies `src` into `dst`
including the null terminator, then returns `dst`'s original address so the
function can be used in expressions. Currently used as a utility; will be
needed in Phase 2 for copying file names.

---

#### `my_strtok`

This is the most complex function in the library.

```
State machine:
  ┌─────────────────────────────────────────────────────┐
  │  strtok_cursor  (static — persists between calls)   │
  └─────────────────────────────────────────────────────┘
         │
  First call (str != NULL):   cursor = str
  Later calls (str == NULL):  cursor continues from where it left off
         │
         ▼
  [skip leading delimiters]
         │
         ├── cursor == '\0'  →  cursor = NULL, return NULL
         │
         ▼
  token_start = cursor
         │
  [advance until delimiter or '\0']
         │
         ├── delimiter found →  *cursor = '\0', cursor++, return token_start
         │
         └── end-of-string  →  cursor = NULL, return token_start
```

**Key behaviours:**
- Modifies the input string in-place (replaces delimiters with `\0`). The
  caller must pass a mutable buffer.
- Static state means only **one tokenization can be in progress at a time**.
  This is the same limitation as POSIX `strtok` and is acceptable for our
  single-threaded Phase 1 shell. Phase 2 can replace it with a re-entrant
  version that takes an explicit save-pointer.

---

#### `split`

```c
int split(char *input, char **tokens, int max_tokens) {
    int count = 0;
    char *tok = my_strtok(input, " \t");
    while (tok != NULL && count < max_tokens) {
        tokens[count++] = tok;
        tok = my_strtok(NULL, " \t");
    }
    tokens[count] = NULL;
    return count;
}
```

Wraps `my_strtok` to produce a `char**` array — the universal command-line
argument format (`argv`-style). The `NULL` sentinel at `tokens[count]` lets
any handler iterate with `for (int i = 0; args[i] != NULL; i++)` without
needing to pass the count separately.

`split` resets tokenization on every call (because it always passes the
real `input` pointer as the first argument to `my_strtok`), so each shell
iteration starts fresh.

---

## 6. `memory.h` / `memory.c` — Memory Subsystem

### The pool

```c
static char MEMORY[1024];
```

A `static` array lives in the BSS/data segment — it is **not** on the stack
and **not** heap-allocated. This mirrors a real OS's view of physical RAM: a
fixed-address, fixed-size region that the kernel owns and manages.

### `BlockHeader`

```c
typedef struct {
    int size;     // usable bytes after this header
    int is_free;  // 1 = free, 0 = allocated
} BlockHeader;   // 8 bytes on any platform where int = 4 bytes
```

Every allocation — including the initial free block — is prefixed by this
8-byte header. The pool therefore looks like:

```
Offset 0         8         28        36       86       1024
       │         │         │         │        │        │
       ▼         ▼         ▼         ▼        ▼        ▼
       ┌─────────┬─────────┬─────────┬────────┬────────┐
       │ Hdr(8B) │data(20B)│ Hdr(8B) │data(50B│ Hdr+.. │
       │ size=20 │         │ size=50 │        │ FREE   │
       │ free=0  │         │ free=0  │        │        │
       └─────────┴─────────┴─────────┴────────┴────────┘
       ▲ (after alloc 20, alloc 50)
```

### `init_memory`

```c
void init_memory(void) {
    for (int i = 0; i < MEMORY_SIZE; i++) MEMORY[i] = 0;  // no memset
    BlockHeader *initial = (BlockHeader *)MEMORY;
    initial->size    = MEMORY_SIZE - HEADER_SIZE;          // 1016
    initial->is_free = 1;
    mem_initialized  = 1;
}
```

Zeroes the pool without `memset` (no `<string.h>`), then stamps a single
free block covering all 1016 usable bytes. Every subsequent operation walks
a linked chain starting from offset 0.

### `os_alloc` — First-Fit with Splitting

```
Walk blocks from MEMORY[0]:
  ┌──────────────────────────────────────────────────┐
  │  for each block:                                 │
  │    if is_free AND size >= requested_size:        │
  │      leftover = block.size - requested_size      │
  │      if leftover >= HEADER_SIZE + 1:             │
  │        create new FREE block in leftover space   │
  │        shrink current block to requested_size    │
  │      mark current block USED                     │
  │      return pointer to byte after header         │
  └──────────────────────────────────────────────────┘
  if no block found → print error, return NULL
```

**Splitting example** — `alloc 20` on a fresh 1016-byte pool:

```
Before:
  [Hdr: size=1016, free=1][...1016 bytes...]

After:
  [Hdr: size=20, free=0][20 bytes][Hdr: size=988, free=1][...988 bytes...]
  ▲ returned pointer here
```

The `MIN_SPLIT = HEADER_SIZE + 1` threshold prevents creating a new block
with zero usable bytes (which would waste a header for nothing).

### `os_free` — Mark + Coalesce

```
1. Derive header: ptr - HEADER_SIZE
2. Bounds-check: header must lie inside MEMORY[]
3. Check double-free: if already free → warn, return
4. Mark is_free = 1
5. Look at next block (header + header.size bytes forward):
     if it exists AND is_free → merge the two blocks
```

**Coalescing example** — freeing the 50-byte block when a 988-byte free
block follows it:

```
Before free:
  [Hdr:20,USED][data][Hdr:50,USED][data][Hdr:988,FREE][...]

After free:
  [Hdr:20,USED][data][Hdr:1046,FREE][.............................]
                      ▲ 50 + 8 (header) + 988 = 1046
```

Without coalescing, repeated alloc/free cycles would fragment the pool into
many tiny unusable free blocks — the classic "memory fragmentation" problem.

### `memory_dump`

Walks the block chain from offset 0, printing a table row per block. Used
directly by the `memdump` command for real-time pool introspection.

### `memory_base`

```c
const char *memory_base(void) { return MEMORY; }
```

Exposes the pool's base address to `commands.c` without exposing the `MEMORY`
array itself (which is `static` — intentionally private). This lets the
command layer print **pool-relative offsets** (`+8`, `+36`) instead of
virtual addresses, which is more meaningful in an OS context.

---

## 7. `commands.h` / `commands.c` — Command Subsystem

### The `Command` struct

```c
typedef struct {
    const char *name;                    // "echo", "alloc", ...
    void      (*function)(char **args);  // function pointer to handler
    const char *description;             // shown by help
} Command;
```

This is a **dispatch table** — the same pattern used in real OS kernels for
system-call tables. Every command is just an entry; adding a new command
requires no changes to the shell layer at all.

### The command table

```c
Command command_table[] = {
    { "echo",    cmd_echo,    "..." },
    { "help",    cmd_help,    "..." },
    { "exit",    cmd_exit,    "..." },
    { "alloc",   cmd_alloc,   "..." },
    { "free",    cmd_free,    "..." },
    { "memdump", cmd_memdump, "..." },
};
int command_count = sizeof(command_table) / sizeof(Command);
```

`command_count` is computed at compile time from the array size — no magic
number to keep in sync. Both the array and the count are `extern` in
`commands.h` so `shell.c` can iterate the table for dispatch, and `cmd_help`
can iterate it to print descriptions.

### `simple_atoi` and `is_numeric`

Rather than using `<stdlib.h>`'s `atoi`, a minimal parser is hand-implemented:

```c
static int simple_atoi(const char *s) {
    // handles leading whitespace, optional +/- sign, digit loop
}
static int is_numeric(const char *s) {
    // returns 1 iff string is a valid integer representation
}
```

`is_numeric` is called **before** `simple_atoi` so we can give the user a
clear "not a valid integer" error rather than silently returning 0 (which
would look like a successful parse of the string "0").

### Allocation registry

```c
static void *alloc_registry[MAX_TRACKED];  // pointers returned by os_alloc
static int   alloc_sizes[MAX_TRACKED];     // matching sizes (for messages)
static int   registry_count = 0;
```

The shell works with strings; it cannot hand you a pointer. The registry
bridges that gap: `alloc` stores the returned pointer here by slot index,
and `free [slot]` retrieves it. The default (no slot argument) is always
the most-recently-allocated block — the most natural "last action" behaviour.

### Command handlers

| Handler | Behaviour |
|---|---|
| `cmd_echo` | Iterates `args[]`, prints each token separated by a space, ends with `\n`. No-arg case emits a blank line. |
| `cmd_help` | Iterates `command_table[]` and prints `name` + `description`. Automatically includes any newly-added command. |
| `cmd_exit` | Calls `exit(0)` — the only place in the project where `<stdlib.h>` is used. |
| `cmd_alloc` | Validates arg, calls `os_alloc`, prints pool-relative offset and slot number. |
| `cmd_free` | Resolves slot (default: last), calls `os_free`, removes from registry. |
| `cmd_memdump` | Delegates entirely to `memory_dump()`. |

---

## 8. `shell.h` / `shell.c` — The Interactive Shell

### Constants

```c
#define MAX_INPUT_LEN  256   // max bytes per input line (including \0)
#define MAX_TOKENS      64   // max tokens per command (command + 63 args)
```

These are sized generously for Phase 1. Phase 2 might need longer lines for
file paths; changing these constants is the only required change.

### The shell loop

```
shell_run():
  while(1):
    ① printf("TriCoreOS > ")   — prompt
    ② fflush(stdout)           — flush so prompt appears before blocking read
    ③ fgets(input, 256, stdin) — blocking read; returns NULL on EOF
    ④ strip trailing \n        — my_strlen + index write
    ⑤ if blank line → continue — skip empty input gracefully
    ⑥ split(input, tokens, 64) — tokenise in-place
    ⑦ shell_execute(tokens, n) — dispatch
```

`fflush(stdout)` at step ② is essential. Without it, the prompt may stay in
libc's output buffer until a newline arrives — meaning the prompt would appear
**after** the user has already started typing.

### `shell_execute` (static, private to shell.c)

```c
static void shell_execute(char **tokens, int count) {
    for (int i = 0; i < command_count; i++) {
        if (my_strcmp(tokens[0], command_table[i].name) == 0) {
            command_table[i].function(tokens + 1);   // args start at tokens[1]
            return;
        }
    }
    printf("TriCoreOS: unknown command '%s'...\n", tokens[0]);
}
```

The function is `static` — it is an internal implementation detail of the
shell. Nothing outside `shell.c` needs to call it directly.

`tokens + 1` passes a pointer to the second element of the array. From the
handler's perspective, `args[0]` is the first argument (not the command name),
exactly like `argv[1]` in a normal `main()`.

### EOF handling

```c
if (fgets(...) == NULL) {
    printf("\nShutting down...\n");
    break;
}
```

`fgets` returns `NULL` on both error and end-of-file (Ctrl-D in a terminal).
The shell treats both the same: print a goodbye and exit the loop cleanly.
This prevents a hung process when TriCoreOS is used in a pipeline or script.

---

## 9. `Makefile` — Build System

```makefile
CC      := gcc
CFLAGS  := -Wall -Wextra -Wpedantic -std=c99 -g
SRCS    := main.c shell.c string.c memory.c commands.c
```

### Flag rationale

| Flag | Purpose |
|---|---|
| `-Wall` | Enable the most common warnings |
| `-Wextra` | Enable additional useful warnings (unused params, etc.) |
| `-Wpedantic` | Strict ISO C99 conformance — no GNU extensions |
| `-std=c99` | Enables `//` comments, `for`-init declarations, `<stddef.h>` |
| `-g` | Include debug symbols for `gdb` / `lldb` |

The project compiles with **zero warnings** under all three flags.

### Targets

| Target | Action |
|---|---|
| `make` | Compile all `.c` → `.o`, link → `./tricoreos` |
| `make run` | Compile + immediately launch |
| `make clean` | Delete all `.o` files and the binary |
| `make rebuild` | `clean` + full recompile from scratch |

### Explicit dependency tracking

```makefile
main.o:     main.c     memory.h shell.h
shell.o:    shell.c    shell.h commands.h string.h
...
```

These lines tell `make` to recompile a `.o` whenever a header it depends on
changes — not just when the `.c` file changes. Without this, editing
`memory.h` would not trigger a recompile of `commands.o`, leading to stale
object files and subtle bugs.

---

## 10. End-to-End Data Flow

Tracing `alloc 64` from keystroke to pool update:

```
User types:  "alloc 64\n"
                │
                ▼
fgets(input, 256, stdin)
  input = "alloc 64\n"
                │
                ▼
strip newline → input = "alloc 64"
                │
                ▼
split("alloc 64", tokens, 64)
  → calls my_strtok("alloc 64", " \t")
      writes '\0' at offset 5: "alloc\064"
      returns pointer to "alloc"
  → calls my_strtok(NULL, " \t")
      returns pointer to "64"
  → calls my_strtok(NULL, " \t")
      returns NULL
  tokens = ["alloc", "64", NULL]
  count  = 2
                │
                ▼
shell_execute(tokens, 2)
  my_strcmp("alloc", "echo")  → nonzero, skip
  my_strcmp("alloc", "help")  → nonzero, skip
  my_strcmp("alloc", "exit")  → nonzero, skip
  my_strcmp("alloc", "alloc") → 0, match!
  call: cmd_alloc(["64", NULL])
                │
                ▼
cmd_alloc(["64", NULL])
  is_numeric("64")       → 1
  simple_atoi("64")      → 64
  os_alloc(64)
                │
                ▼
os_alloc(64)
  cur = MEMORY[0]  (BlockHeader: size=1016, is_free=1)
  1016 >= 64 and is_free → match
  leftover = 1016 - 64 = 952  ≥  MIN_SPLIT (9) → split
  new block at MEMORY[0 + 8 + 64 = 72]: size=944, is_free=1
  MEMORY[0].size    = 64
  MEMORY[0].is_free = 0
  return &MEMORY[8]         ← pointer to usable data
                │
                ▼
Back in cmd_alloc:
  pool_offset = &MEMORY[8] - &MEMORY[0] = 8
  registry_add(&MEMORY[8], 64)
  printf("Allocated 64 bytes at pool offset +8  [slot 0]\n")
```

---

## 11. Key Design Decisions

### 1. `my_` prefix for string functions
Naming the functions `my_strlen` etc. avoids collision with system
declarations that `<stdio.h>` may transitively pull in on some platforms.
It also signals clearly at every call site that the project's own
implementation is being used.

### 2. `split` modifies the input buffer in-place
This is intentional and identical to how `strtok` works. It avoids a
heap allocation for a copy, which is important in an OS context where
the heap allocator itself might not be ready. The tokens in `tokens[]`
are simply pointers into different offsets of the same `input[]` stack buffer.

### 3. `BlockHeader` uses `int` not `size_t`
`size_t` is correct for general-purpose allocators, but using `int`
throughout keeps the code uniform (no signed/unsigned comparison warnings)
and is entirely safe for a 1 KB pool.

### 4. Coalesce-forward only (not backward)
`os_free` coalesces with the **next** block but not the **previous** one.
Full bidirectional coalescing requires a doubly-linked block list (or a
boundary-tag system). For a 1 KB pool in Phase 1, forward-only coalescing
is sufficient and keeps the code simple.

### 5. Allocation registry lives in `commands.c`, not `memory.c`
`memory.c` is a pure allocator — it does not know or care what the
"user" does with pointers. The registry is a UI concern: it exists so
the shell user can refer to blocks by slot number. Keeping it in
`commands.c` preserves the separation between the allocator and the shell.

### 6. `shell_execute` is `static`
The function is an implementation detail of the shell loop. Making it
`static` prevents other translation units from calling it and accidentally
bypassing the prompt/parse pipeline.

---

## 12. What Phase 2 Can Build On

| Phase 2 feature | Existing hook |
|---|---|
| File system | `memory.c` allocator can back an in-memory inode table |
| Process scheduler | `command_table[]` pattern extends to a process-descriptor table |
| Re-entrant tokenizer | Replace `my_strtok`'s static cursor with a caller-supplied `char **saveptr` parameter |
| More commands | One new entry in `command_table[]` + one handler function |
| Pipes / redirection | `shell.c` can detect `|` or `>` tokens before dispatch |
| Larger pool | Change `#define MEMORY_SIZE` in `memory.h` — nothing else changes |
