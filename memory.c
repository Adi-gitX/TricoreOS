#include <stdio.h>
#include "memory.h"

typedef struct {
    int size;
    int is_free;
} BlockHeader;

#define HEADER_SIZE   ((int)sizeof(BlockHeader))
#define MIN_SPLIT     (HEADER_SIZE + 1)

static char MEMORY[MEMORY_SIZE];
static int  mem_initialized = 0;

static BlockHeader *next_block(const BlockHeader *hdr) {
    return (BlockHeader *)((const char *)hdr + HEADER_SIZE + hdr->size);
}

static int in_pool(const BlockHeader *hdr) {
    const char *p = (const char *)hdr;
    return (p >= MEMORY && p + HEADER_SIZE <= MEMORY + MEMORY_SIZE);
}

void init_memory(void) {
    for (int i = 0; i < MEMORY_SIZE; i++) {
        MEMORY[i] = 0;
    }

    BlockHeader *initial = (BlockHeader *)MEMORY;
    initial->size    = MEMORY_SIZE - HEADER_SIZE;
    initial->is_free = 1;

    mem_initialized = 1;
    printf("[memory] Pool initialised: %d bytes available.\n",
           MEMORY_SIZE - HEADER_SIZE);
}

void *os_alloc(int size) {
    if (!mem_initialized) {
        printf("[memory] Error: pool not initialised — call init_memory() first.\n");
        return NULL;
    }
    if (size <= 0) {
        printf("[memory] Error: requested size must be a positive integer.\n");
        return NULL;
    }

    BlockHeader *cur = (BlockHeader *)MEMORY;

    while (in_pool(cur)) {
        if (cur->is_free && cur->size >= size) {
            int leftover = cur->size - size;

            if (leftover >= MIN_SPLIT) {
                BlockHeader *split_hdr =
                    (BlockHeader *)((char *)cur + HEADER_SIZE + size);
                split_hdr->size    = leftover - HEADER_SIZE;
                split_hdr->is_free = 1;
                cur->size          = size;
            }

            cur->is_free = 0;
            return (char *)cur + HEADER_SIZE;
        }

        cur = next_block(cur);
    }

    printf("[memory] Error: out of memory (requested %d bytes).\n", size);
    return NULL;
}

void os_free(void *ptr) {
    if (ptr == NULL) {
        printf("[memory] Warning: attempt to free a NULL pointer — ignored.\n");
        return;
    }

    char *raw = (char *)ptr - HEADER_SIZE;

    if (raw < MEMORY || raw + HEADER_SIZE > MEMORY + MEMORY_SIZE) {
        printf("[memory] Error: pointer %p is outside the memory pool.\n", ptr);
        return;
    }

    BlockHeader *hdr = (BlockHeader *)raw;

    if (hdr->is_free) {
        printf("[memory] Warning: double-free detected — block at %p is already free.\n",
               ptr);
        return;
    }

    hdr->is_free = 1;

    BlockHeader *nxt = next_block(hdr);
    if (in_pool(nxt) && nxt->is_free) {
        hdr->size += HEADER_SIZE + nxt->size;
    }
}

void memory_dump(void) {
    if (!mem_initialized) {
        printf("[memory] Pool not initialised.\n");
        return;
    }

    printf("┌─────────────────────────────────────────────────┐\n");
    printf("│          Memory Dump  (%d bytes total)         │\n", MEMORY_SIZE);
    printf("├────────┬──────────────┬──────────┬──────────────┤\n");
    printf("│ Block  │   Offset     │   Size   │   Status     │\n");
    printf("├────────┼──────────────┼──────────┼──────────────┤\n");

    BlockHeader *cur       = (BlockHeader *)MEMORY;
    int          idx       = 0;
    int          used_bytes = 0;
    int          free_bytes = 0;

    while (in_pool(cur)) {
        int offset = (int)((char *)cur - MEMORY);
        printf("│  %4d  │  +%8d  │  %6d  │  %-10s  │\n",
               idx,
               offset,
               cur->size,
               cur->is_free ? "FREE" : "USED");

        if (cur->is_free) free_bytes += cur->size;
        else              used_bytes += cur->size;

        idx++;
        cur = next_block(cur);
    }

    printf("├────────┴──────────────┴──────────┴──────────────┤\n");
    printf("│  Used: %-6d bytes     Free: %-6d bytes        │\n",
           used_bytes, free_bytes);
    printf("└─────────────────────────────────────────────────┘\n");
}

const char *memory_base(void) {
    return MEMORY;
}
