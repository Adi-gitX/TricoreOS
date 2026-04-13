#ifndef TRICOREOS_MEMORY_H
#define TRICOREOS_MEMORY_H

#define MEMORY_SIZE 1024

void init_memory(void);
void *os_alloc(int size);
void os_free(void *ptr);
void memory_dump(void);
const char *memory_base(void);

#endif
