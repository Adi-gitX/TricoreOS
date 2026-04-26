#include <stdio.h>
#include <stdlib.h>
#include "commands.h"
#include "shell.h"
#include "string.h"
#include "memory.h"
#include "fs.h"
#include "scheduler.h"
#include "math.h"

#define MAX_TRACKED 8
static void *alloc_registry[MAX_TRACKED];
static int   alloc_sizes[MAX_TRACKED];
static int   registry_count = 0;

static void registry_add(void *ptr, int size) {
    alloc_registry[registry_count] = ptr;
    alloc_sizes[registry_count]    = size;
    registry_count++;
}

static int registry_remove_slot(int slot) {
    if (slot < 0 || slot >= registry_count) return 0;
    for (int i = slot; i < registry_count - 1; i++) {
        alloc_registry[i] = alloc_registry[i + 1];
        alloc_sizes[i]    = alloc_sizes[i + 1];
    }
    alloc_registry[--registry_count] = NULL;
    alloc_sizes[registry_count]      = 0;
    return 1;
}

void cmd_echo(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("\n");
        return;
    }
    for (int i = 0; args[i] != NULL; i++) {
        if (i > 0) printf(" ");
        printf("%s", args[i]);
    }
    printf("\n");
}

void cmd_help(char **args) {
    (void)args;
    printf("Available commands:\n");
    for (int i = 0; i < command_count; i++) {
        printf("  %-10s  %s\n", command_table[i].name, command_table[i].description);
    }
}

void cmd_clear(char **args) {
    (void)args;
    printf("\033[2J\033[H");
    fflush(stdout);
}

void cmd_exit(char **args) {
    (void)args;
    printf("Shutting down...\n");
    exit(0);
}

void cmd_alloc(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: alloc <size>\n  Example: alloc 64\n");
        return;
    }
    if (!is_numeric(args[0])) {
        printf("Error: '%s' is not a valid integer.\n", args[0]);
        return;
    }
    int size = my_atoi(args[0]);
    if (size <= 0) return;

    if (registry_count >= MAX_TRACKED) {
        printf("Error: allocation limit (%d live blocks) reached. Free some blocks first.\n", MAX_TRACKED);
        return;
    }

    void *ptr = os_alloc(size);
    if (ptr == NULL) return;

    int pool_offset = (int)((char *)ptr - memory_base());
    registry_add(ptr, size);

    printf("Allocated %d bytes at pool offset +%d  [slot %d]\n", size, pool_offset, registry_count - 1);
}

void cmd_free(char **args) {
    if (registry_count == 0) {
        printf("free: no tracked allocations.\n");
        return;
    }

    int slot = registry_count - 1;

    if (args != NULL && args[0] != NULL) {
        if (!is_numeric(args[0])) return;
        slot = my_atoi(args[0]);
        if (slot < 0 || slot >= registry_count) {
            printf("free: slot %d out of range (0..%d).\n", slot, registry_count - 1);
            return;
        }
    }

    void *ptr        = alloc_registry[slot];
    int   freed_size = alloc_sizes[slot];
    int   offset     = (int)((char *)ptr - memory_base());

    os_free(ptr);
    registry_remove_slot(slot);

    printf("Freed %d bytes at pool offset +%d  (was slot %d).\n", freed_size, offset, slot);
}

void cmd_memdump(char **args) {
    (void)args;
    memory_dump();
}

void cmd_ls(char **args) {
    (void)args;
    fs_list();
}

void cmd_touch(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: touch <file>\n");
        return;
    }
    if (fs_create(args[0])) {
        printf("Created '%s'.\n", args[0]);
    }
}

void cmd_write(char **args) {
    if (args == NULL || args[0] == NULL || args[1] == NULL) {
        printf("Usage: write <file> <text...>\n");
        printf("       \\n becomes a newline (handy for multi-line scripts)\n");
        return;
    }

    char buf[MAX_INPUT_LEN];
    int  pos = 0;
    for (int i = 1; args[i] != NULL && pos < MAX_INPUT_LEN - 1; i++) {
        if (i > 1 && pos < MAX_INPUT_LEN - 1) buf[pos++] = ' ';
        for (int j = 0; args[i][j] != '\0' && pos < MAX_INPUT_LEN - 1; j++) {
            char c = args[i][j];
            if (c == '\\' && args[i][j + 1] != '\0') {
                char n = args[i][j + 1];
                char out;
                switch (n) {
                    case 'n':  out = '\n'; break;
                    case 't':  out = '\t'; break;
                    case '\\': out = '\\'; break;
                    default:
                        buf[pos++] = c;
                        continue;
                }
                buf[pos++] = out;
                j++;
            } else {
                buf[pos++] = c;
            }
        }
    }
    buf[pos] = '\0';

    if (fs_write(args[0], buf)) {
        printf("Wrote %d byte(s) to '%s'.\n", pos, args[0]);
    }
}

void cmd_read(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: read <file>\n");
        return;
    }
    const char *data = NULL;
    int         size = 0;
    if (!fs_read(args[0], &data, &size)) {
        printf("read: '%s' not found.\n", args[0]);
        return;
    }
    if (size == 0 || data == NULL) {
        printf("(empty)\n");
        return;
    }
    for (int i = 0; i < size; i++) putchar(data[i]);
    if (data[size - 1] != '\n') putchar('\n');
}

void cmd_rm(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: rm <file>\n");
        return;
    }
    if (fs_delete(args[0])) {
        printf("Removed '%s'.\n", args[0]);
    }
}

void cmd_stat(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: stat <file>\n");
        return;
    }
    fs_stat(args[0]);
}

#define MAX_RUN_DEPTH 4
static int run_depth = 0;

void cmd_run(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: run <file>\n");
        return;
    }
    if (run_depth >= MAX_RUN_DEPTH) {
        printf("run: max recursion depth (%d) reached.\n", MAX_RUN_DEPTH);
        return;
    }

    const char *data = NULL;
    int         size = 0;
    if (!fs_read(args[0], &data, &size)) {
        printf("run: '%s' not found.\n", args[0]);
        return;
    }
    if (data == NULL || size == 0) return;

    run_depth++;

    char line[MAX_INPUT_LEN];
    int  bi = 0;
    for (int i = 0; i < size; i++) {
        char c = data[i];
        if (c == '\n' || c == '\r') {
            line[bi] = '\0';
            if (bi > 0) shell_execute_line(line);
            bi = 0;
        } else if (bi < MAX_INPUT_LEN - 1) {
            line[bi++] = c;
        }
    }
    if (bi > 0) {
        line[bi] = '\0';
        shell_execute_line(line);
    }

    run_depth--;
}

void cmd_start(char **args) {
    int interval_ms = 5000;

    if (args != NULL && args[0] != NULL) {
        if (!is_numeric(args[0])) {
            printf("Usage: start [interval_ms]   (default 5000)\n");
            return;
        }
        interval_ms = my_atoi(args[0]);
        if (interval_ms < 100) {
            printf("start: interval must be >= 100 ms.\n");
            return;
        }
    }

    int id = scheduler_start_counter(interval_ms);
    if (id < 0) {
        printf("start: scheduler is full, cannot register more tasks.\n");
        return;
    }
    printf("Started 'counter' as task #%d (every %d ms).\n", id, interval_ms);
}

void cmd_ps(char **args) {
    (void)args;
    scheduler_list();
}

void cmd_kill(char **args) {
    if (args == NULL || args[0] == NULL || !is_numeric(args[0])) {
        printf("Usage: kill <task-id>\n");
        return;
    }
    int id = my_atoi(args[0]);
    if (scheduler_kill(id)) {
        printf("Killed task #%d.\n", id);
    } else {
        printf("kill: no task with id %d.\n", id);
    }
}

void cmd_calc(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: calc <a> <op> <b>     ops: + - * / %% ^\n");
        printf("       calc sqrt <n>\n");
        return;
    }

    if (my_strcmp(args[0], "sqrt") == 0) {
        if (args[1] == NULL || !is_numeric(args[1])) {
            printf("calc: sqrt needs a non-negative integer.\n");
            return;
        }
        printf("%d\n", my_sqrt(my_atoi(args[1])));
        return;
    }

    if (args[1] == NULL || args[2] == NULL) {
        printf("calc: need <a> <op> <b>.\n");
        return;
    }
    if (!is_numeric(args[0]) || !is_numeric(args[2])) {
        printf("calc: operands must be integers.\n");
        return;
    }

    int  a  = my_atoi(args[0]);
    int  b  = my_atoi(args[2]);
    char op = args[1][0];
    int  result = 0;

    switch (op) {
        case '+': result = a + b; break;
        case '-': result = a - b; break;
        case '*': result = a * b; break;
        case '/':
            if (b == 0) { printf("calc: division by zero.\n"); return; }
            result = a / b; break;
        case '%':
            if (b == 0) { printf("calc: modulo by zero.\n"); return; }
            result = a % b; break;
        case '^':
            if (b < 0) { printf("calc: negative exponent.\n"); return; }
            result = my_pow(a, b); break;
        default:
            printf("calc: unknown operator '%s'.\n", args[1]);
            return;
    }
    printf("%d\n", result);
}

Command command_table[] = {
    { "echo",    cmd_echo,    "Print arguments to standard output"               },
    { "help",    cmd_help,    "List all available commands"                      },
    { "clear",   cmd_clear,   "Clear the terminal screen"                        },
    { "exit",    cmd_exit,    "Shut down TriCoreOS"                              },

    { "alloc",   cmd_alloc,   "Allocate N bytes        (alloc <N>)"              },
    { "free",    cmd_free,    "Free a block            (free [slot])"            },
    { "memdump", cmd_memdump, "Print the memory pool diagnostic map"             },

    { "ls",      cmd_ls,      "List virtual files"                               },
    { "touch",   cmd_touch,   "Create an empty file    (touch <file>)"           },
    { "write",   cmd_write,   "Write text to a file    (write <file> <text...>)" },
    { "read",    cmd_read,    "Print a file's contents (read <file>)"            },
    { "rm",      cmd_rm,      "Delete a file           (rm <file>)"              },
    { "stat",    cmd_stat,    "Show file metadata      (stat <file>)"            },
    { "run",     cmd_run,     "Run a script file       (run <file>)"             },

    { "start",   cmd_start,   "Start counter task      (start [interval_ms])"    },
    { "ps",      cmd_ps,      "List running scheduler tasks"                     },
    { "kill",    cmd_kill,    "Kill a task             (kill <id>)"              },

    { "calc",    cmd_calc,    "Calculator              (calc 2 + 3 | calc sqrt 9)" },
};

int command_count = (int)(sizeof(command_table) / sizeof(Command));
