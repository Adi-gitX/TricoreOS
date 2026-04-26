#include <stdio.h>
#include "memory.h"
#include "shell.h"

int main(void) {
    printf("╔══════════════════════════════════════════════╗\n");
    printf("║        TriCoreOS  v2.0  |  Phase 2           ║\n");
    printf("║   Shell · VFS · Scheduler · Memory · Math    ║\n");
    printf("╚══════════════════════════════════════════════╝\n");
    printf("Type 'help' to list all commands.\n\n");

    init_memory();
    printf("\n");

    shell_run();

    return 0;
}
