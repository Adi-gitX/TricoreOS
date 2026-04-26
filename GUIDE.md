# TriCoreOS — Guide

This document is a hands-on walkthrough of TriCoreOS. It covers what the
system does, every feature in plain English, and a set of test scenarios
you can run yourself to verify each subsystem works.

If you only want a one-page overview, read `README.md` first. If you want
the architectural deep-dive (Phase 1 internals), read `CODEBASE.md`.

---

## Where to start

Build and launch:

    make
    ./tricoreos

You will see:

    ╔══════════════════════════════════════════════╗
    ║        TriCoreOS  v2.0  |  Phase 2           ║
    ║   Shell · VFS · Scheduler · Memory · Math    ║
    ╚══════════════════════════════════════════════╝
    Type 'help' to list all commands.

    [memory] Pool initialised: 1016 bytes available.
    [fs] Virtual file system ready (16 slots, 31-char names).
    [sched] Scheduler ready. No tasks running. Type 'start' to launch the counter.

    TriCoreOS >

Three init lines confirm the three subsystems came up. The prompt waits
for you. Type `help` at any time to see the full command list. Type `exit`
to quit.

If you want to follow along below, run one command at a time so you can
read each output before moving on.

---

## What's inside

The OS is split into seven C modules, each behind its own `.h` file.

    main.c          Boots the four subsystems in dependency order, then
                    hands control to the shell. About ten useful lines.

    string.c        The hand-rolled string library. Every line of input
                    flows through this — no <string.h> is ever included.
                    Provides: my_strlen, my_strcmp, my_strcpy, my_strncpy,
                    my_strtok, split.

    math.c          Integer math and number parsing. Provides: my_atoi,
                    is_numeric, my_abs, my_min, my_max, my_pow, my_sqrt.

    memory.c        A 1 KB first-fit allocator. Each allocation is
                    prefixed by an 8-byte header (size + free flag).
                    Frees coalesce forward to fight fragmentation.

    fs.c            The virtual file system. Sixteen file slots, each
                    name up to 31 chars. Each file owns one allocator
                    block — `rm` actually calls `os_free`.

    scheduler.c     Cooperative task scheduler. No threads. The shell
                    calls `scheduler_tick()` while idle (every ~100 ms)
                    so registered tasks fire on their own intervals.

    shell.c         The REPL. Uses `select()` with a 100 ms timeout on
                    stdin so the scheduler can run while waiting for
                    user input. Reads a line, splits it via string.c,
                    looks up the first token in commands.c.

    commands.c      The dispatch table mapping typed strings to handler
                    functions. Adding a command is one new row plus one
                    handler — the shell never changes.

---

## Features, one at a time

Each section below shows the feature, the relevant commands, and a short
example you can paste at the prompt.

### 1. The shell

The shell prints a prompt, reads a line, splits it on whitespace using
`string.c::split`, and dispatches the first token. Unknown commands get a
clean error. Blank lines are skipped. Ctrl-D (EOF) shuts down cleanly.

    TriCoreOS > echo hello world
    hello world
    TriCoreOS > nope
    TriCoreOS: unknown command 'nope'. Type 'help' to see available commands.

### 2. Memory allocator

A 1 KB pool managed with first-fit + forward coalescing. Each allocation
is tracked in a slot-indexed registry so you can free blocks by their
human-friendly slot number.

    alloc <N>        Allocate N bytes. Prints the pool offset and slot id.
    free [slot]      Free a tracked block. Default: most-recent slot.
    memdump          Print the block-by-block map of the pool.

Example:

    TriCoreOS > alloc 32
    Allocated 32 bytes at pool offset +8  [slot 0]
    TriCoreOS > alloc 16
    Allocated 16 bytes at pool offset +48  [slot 1]
    TriCoreOS > memdump
    ...
    │     0  │  +       0  │      32  │  USED        │
    │     1  │  +      40  │      16  │  USED        │
    │     2  │  +      64  │     952  │  FREE        │
    ...
    TriCoreOS > free
    Freed 16 bytes at pool offset +48  (was slot 1).
    TriCoreOS > memdump
    ...
    │     0  │  +       0  │      32  │  USED        │
    │     1  │  +      40  │     976  │  FREE        │
    ...

The two free regions coalesced into one large free block.

### 3. Virtual file system

Sixteen file slots in a flat namespace. Each file's content lives in one
allocator block. `rm` returns those bytes to the pool.

    touch <name>             Create empty file.
    write <name> <text...>   Write text. Use \n for a newline, \t for tab.
    read <name>              Print the contents.
    ls                       Show all files with their sizes.
    stat <name>              Show metadata for a single file.
    rm <name>                Delete and free the file's block.

Example:

    TriCoreOS > touch notes.txt
    Created 'notes.txt'.
    TriCoreOS > write notes.txt the quick brown fox
    Wrote 19 byte(s) to 'notes.txt'.
    TriCoreOS > read notes.txt
    the quick brown fox
    TriCoreOS > stat notes.txt
    Name : notes.txt
    Slot : 0
    Size : 19 byte(s)
    Data : allocated in pool
    TriCoreOS > rm notes.txt
    Removed 'notes.txt'.

### 4. Script execution

Files in the VFS can be run as shell scripts. `run <file>` reads the file,
splits on newlines, and dispatches each line as a shell command. Recursion
is capped at depth 4.

    TriCoreOS > write hi.sh echo first line\necho second line\ncalc 5 + 7
    Wrote 41 byte(s) to 'hi.sh'.
    TriCoreOS > run hi.sh
    first line
    second line
    12

The `\n` inside `write` becomes a real newline in the file, which is what
makes multi-line scripts possible.

### 5. Cooperative scheduler

The scheduler is initialised at boot but **no task auto-runs** — you opt
in by typing `start`. While the shell waits for you to type, it calls
`select()` with a 100 ms timeout. On each timeout the scheduler checks
every registered task — if its interval has elapsed, the task's callback
runs.

    start [ms]     Launch the built-in counter task (default 5000 ms).
    ps             List running tasks (id, name, interval, tick count).
    kill <id>      Stop a task.

Example: type `start`, then sit at the prompt for ~6 seconds. You will see:

    TriCoreOS > start
    Started 'counter' as task #0 (every 5000 ms).
    TriCoreOS >
    [counter] tick #1
    TriCoreOS >

The prompt redraws on a fresh line. You can type any command immediately
afterwards — the scheduler never blocks the shell. Use `start 1000` if
you want ticks every second instead.

    TriCoreOS > ps
    ┌─────┬──────────────────┬───────────┬──────────┐
    │ ID  │ Name             │ Every(ms) │  Ticks   │
    ├─────┼──────────────────┼───────────┼──────────┤
    │   0 │ counter          │      5000 │        1 │
    └─────┴──────────────────┴───────────┴──────────┘
      1 task(s) running.
    TriCoreOS > kill 0
    Killed task #0.

### 6. Calculator

A small integer calculator that exercises `math.c`.

    calc <a> <op> <b>     Operators: + - * / % ^
    calc sqrt <n>         Integer square root (floor).

Examples:

    TriCoreOS > calc 12 * 7
    84
    TriCoreOS > calc 2 ^ 10
    1024
    TriCoreOS > calc 17 % 5
    2
    TriCoreOS > calc sqrt 144
    12
    TriCoreOS > calc sqrt 200
    14

---

## Test scenarios

Each scenario verifies one subsystem. They build on each other, so you
can run them in order from a single shell session.

### A — shell + commands

    help
    echo hello
    echo
    something_weird

Expected: command list, then `hello`, then a blank line, then an unknown-
command error. The OS does not crash.

### B — allocator splitting and coalescing

    memdump
    alloc 100
    memdump
    alloc 50
    memdump
    free 0
    memdump
    free 0
    memdump

Expected: pool starts as one ~1016-byte free block. Each `alloc` adds a
new USED block. The first `free` flips one block to FREE. The second
`free` coalesces with the trailing free space, returning the pool to one
large free block.

### C — full file lifecycle

    touch a.txt
    write a.txt apple
    write a.txt banana cherry
    read a.txt
    stat a.txt
    ls
    memdump
    rm a.txt
    ls
    memdump

Expected: `read` prints `banana cherry` (the second `write` replaces the
first, it does not append). `stat` reports size 13. `ls` shows one file.
The first `memdump` shows a USED block of 14 bytes (13 chars plus the
trailing null). After `rm`, `ls` is empty and `memdump` shows one large
FREE block again.

### D — multi-line scripts

    write count.sh echo one\necho two\necho three
    read count.sh
    run count.sh

Expected: `read` prints three lines separated by newlines. `run` dispatches
each line and prints `one`, `two`, `three`.

### E — concurrent scheduler

This is the only scenario that requires waiting in real time.

1. Start a fresh `./tricoreos`.
2. Type `ps` — the task table is empty (nothing auto-starts).
3. Type `start` to register the built-in counter at 5000 ms.
4. Sit at the empty prompt for ~6 seconds. You should see one
   `[counter] tick #1` line and a redrawn prompt.
5. Wait another ~5 seconds. You should see `tick #2`.
6. Type `ps`. The counter's tick count should match what you saw.
7. Type `kill 0`, then `ps`. The task list should be empty.
8. Wait another 10 seconds — no further ticks should appear.

Optional: try `start 1000` for one tick per second to make the demo
faster. Try `start 50` to confirm the 100 ms minimum is enforced.

This proves the scheduler runs concurrently with shell input, that
`start` registers tasks on demand, and that `kill` actually stops them.

### F — out-of-memory recovery

    alloc 900
    alloc 900

Expected: the first allocation succeeds; the second fails with an
out-of-memory message because only ~108 bytes remain. The OS keeps
running — try `memdump` afterwards to confirm.

### G — error handling

    free 99
    rm imaginary
    read imaginary
    calc 5 / 0
    calc nope + nope
    touch
    write onlyfilename
    run nofile
    kill 99

Expected: every one of these returns a clean error message and the shell
keeps running. None of them crash, and none of them corrupt the pool.

### H — alloc / fs interaction

    alloc 200
    touch big.txt
    write big.txt one two three four five six seven
    memdump
    free
    memdump
    rm big.txt
    memdump

Expected: `memdump` after the `write` shows two USED blocks (the explicit
allocation and the file's allocation). After `free`, only the file
remains. After `rm`, the pool returns to one large free block.

---

## How everything fits together

Boot order (`main.c`):

    init_memory      one 1016-byte free block at offset 0
    fs_init          16 empty file slots
    scheduler_init   clears the task table (no auto-registered task)
    shell_run        enters the REPL

The REPL loop, simplified:

    while running:
        print "TriCoreOS > "
        wait for input or 100 ms timeout
            on timeout: scheduler_tick (fires due tasks, redraws prompt)
        fgets a line
        strip trailing newline, skip blank lines
        split into tokens via string.c
        look up tokens[0] in commands.c::command_table
        call the handler with the rest of the tokens

Adding a new command — say, `whoami` — takes three changes:

1. Write a handler in `commands.c`:

       void cmd_whoami(char **args) {
           (void)args;
           printf("you are the operator\n");
       }

2. Add a row to `command_table[]`:

       { "whoami", cmd_whoami, "Print the current user" },

3. Forward-declare in `commands.h`:

       void cmd_whoami(char **args);

`shell.c` does not change. The dispatch table is the entire extension
point.

---

## Troubleshooting

The build fails with `'sys/select.h': No such file or directory`.
This header is POSIX. Linux and macOS have it by default. On Windows, use
WSL or MSYS2.

The counter never prints.
First make sure you ran `start` — the counter is no longer auto-registered
at boot. After that, make sure you're running `./tricoreos` interactively.
If you pipe input in (`echo cmd | ./tricoreos`), the shell consumes that
input and exits before the 5-second interval elapses.

`alloc` fails sooner than I expected.
Each allocation costs an 8-byte header on top of the bytes you asked for.
Several small allocations eat headers fast. `memdump` shows where every
byte went.

The counter tick mangles my prompt while I'm typing.
Known limitation. The kernel still has your typed bytes in its line
buffer; press ENTER and they will be received correctly. The fix would
require putting the terminal into raw mode via `termios`, which is out
of scope.

A script run by `run` calls `run` again and stops working.
That is intentional. `MAX_RUN_DEPTH` is set to 4 to prevent a script
from looping by sourcing itself.
