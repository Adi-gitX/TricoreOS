# TriCoreOS

A small simulated operating system written in C. It boots a custom shell,
keeps a virtual file system inside a 1 KB allocator, and runs background
tasks via a cooperative scheduler. Everything lives in one binary, and it
does not link against `<string.h>` — every string operation goes through
the project's own `string.c`.

The project is built in two phases:

- Phase 1 set up the shell, the parser, the allocator, and the dispatch
  table. See `CODEBASE.md` for the full module-by-module write-up.
- Phase 2 added the file system, the cooperative scheduler, and a handful
  of new commands. See `GUIDE.md` for a feature tour and test scenarios.

## Build

You need `gcc` (or `clang`) and `make`. POSIX-only — the scheduler relies
on `<sys/select.h>` and `<sys/time.h>`.

    make            # compile -> ./tricoreos
    make run        # compile + launch
    make clean      # remove .o files and the binary
    make rebuild    # clean + full recompile

Compiles with `-Wall -Wextra -Wpedantic -std=c99 -g`. Zero warnings.

## Run

    ./tricoreos
    TriCoreOS > help

`help` prints every available command. For step-by-step usage and full
test scenarios, read `GUIDE.md`.

## Commands

    Core shell    echo  help  clear  exit
    Memory        alloc  free  memdump
    File system   ls  touch  write  read  rm  stat  run
    Scheduler     start  ps  kill
    Math          calc

Each command's syntax is in the output of `help`. `GUIDE.md` walks through
each one with examples.

## Known limitations

- Total file storage is around 1 KB. The simulated RAM is 1024 bytes minus
  per-block headers, so all file contents plus their headers must fit.
  Large writes return a clean out-of-memory error rather than corrupting
  state.
- A scheduler tick that fires while you're mid-typing prints on the line
  below your cursor, and the prompt is redrawn. The characters you typed
  are still in the kernel's line buffer and appear on the next ENTER —
  functionally correct, visually rough. Fixing it would mean putting the
  terminal into raw mode via `termios`.
- `my_strtok` keeps a static cursor, so only one tokenization can be in
  progress at any time. POSIX `strtok` has the same restriction.
- `run` is recursion-capped at depth 4 to prevent a script from sourcing
  itself in a loop.
- All files vanish on exit. There is no on-disk persistence by design.
- The allocator only coalesces forward, not backward. Repeated patterns
  of alloc/alloc/free-the-first can leave a small free hole. Phase 1
  design choice; documented in `CODEBASE.md`.

## Files

    main.c          boot stub (memory -> fs -> scheduler -> shell)
    shell.c/.h      REPL with select(2)-driven idle ticking
    commands.c/.h   command dispatch table + handlers
    string.c/.h     custom string library (no <string.h>)
    math.c/.h       integer math + atoi
    memory.c/.h     1 KB first-fit allocator
    fs.c/.h         virtual file system (16 slots)
    scheduler.c/.h  cooperative task scheduler
    Makefile

    README.md             this file
    GUIDE.md              feature tour + test scenarios
    CODEBASE.md           Phase 1 deep-dive
    DEMO_WALKTHROUGH.md   Phase 1 walkthrough
