#include <stdio.h>
#include <stdlib.h>
#include "commands.h"
#include "string.h"
#include "memory.h"

static int simple_atoi(const char *s) {
    int result = 0;
    int sign   = 1;

    while (*s == ' ' || *s == '\t') s++;

    if      (*s == '-') { sign = -1; s++; }
    else if (*s == '+') {             s++; }

    while (*s >= '0' && *s <= '9') {
        result = result * 10 + (*s - '0');
        s++;
    }
    return sign * result;
}

static int is_numeric(const char *s) {
    if (*s == '+' || *s == '-') s++;
    if (*s == '\0') return 0;
    while (*s != '\0') {
        if (*s < '0' || *s > '9') return 0;
        s++;
    }
    return 1;
}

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
        printf("  %-10s  %s\n",
               command_table[i].name,
               command_table[i].description);
    }
}

void cmd_exit(char **args) {
    (void)args;
    printf("Shutting down...\n");
    exit(0);
}

void cmd_alloc(char **args) {
    if (args == NULL || args[0] == NULL) {
        printf("Usage: alloc <size>\n");
        printf("  Example: alloc 64\n");
        return;
    }
    if (!is_numeric(args[0])) {
        printf("Error: '%s' is not a valid integer.\n", args[0]);
        return;
    }

    int size = simple_atoi(args[0]);
    if (size <= 0) {
        printf("Error: size must be a positive integer (got %d).\n", size);
        return;
    }

    if (registry_count >= MAX_TRACKED) {
        printf("Error: allocation limit (%d live blocks) reached. "
               "Free some blocks first.\n", MAX_TRACKED);
        return;
    }

    void *ptr = os_alloc(size);
    if (ptr == NULL) {
        return;
    }

    int pool_offset = (int)((char *)ptr - memory_base());
    registry_add(ptr, size);

    printf("Allocated %d bytes at pool offset +%d  [slot %d]\n",
           size, pool_offset, registry_count - 1);
}

void cmd_free(char **args) {
    if (registry_count == 0) {
        printf("Error: no live allocations to free.\n");
        return;
    }

    int slot = registry_count - 1;

    if (args != NULL && args[0] != NULL) {
        if (!is_numeric(args[0])) {
            printf("Error: '%s' is not a valid slot index.\n", args[0]);
            printf("Usage: free [slot]  (omit slot to free the most-recent block)\n");
            return;
        }
        slot = simple_atoi(args[0]);
        if (slot < 0 || slot >= registry_count) {
            printf("Error: slot %d out of range. "
                   "Valid slots: 0 – %d.\n", slot, registry_count - 1);
            return;
        }
    }

    void *ptr        = alloc_registry[slot];
    int   freed_size = alloc_sizes[slot];
    int   offset     = (int)((char *)ptr - memory_base());

    os_free(ptr);
    registry_remove_slot(slot);

    printf("Freed %d bytes at pool offset +%d  (was slot %d).\n",
           freed_size, offset, slot);
}

void cmd_memdump(char **args) {
    (void)args;
    memory_dump();
}

Command command_table[] = {
    { "echo",    cmd_echo,    "Print arguments to standard output"           },
    { "help",    cmd_help,    "List all available commands"                   },
    { "exit",    cmd_exit,    "Shut down TriCoreOS"                           },
    { "alloc",   cmd_alloc,   "Allocate N bytes  (usage: alloc <N>)"          },
    { "free",    cmd_free,    "Free a block      (usage: free [slot])"        },
    { "memdump", cmd_memdump, "Print a diagnostic map of the memory pool"     },
};

int command_count = (int)(sizeof(command_table) / sizeof(Command));
