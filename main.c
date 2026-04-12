#include <stdio.h>
#include "memory.h"
#include "shell.h"

int main(void) {
    printf("╔══════════════════════════════════════╗\n");
    printf("║      TriCoreOS  v1.0  |  Phase 1     ║\n");
    printf("║   Shell · Commands · Memory Sim      ║\n");
    printf("╚══════════════════════════════════════╝\n");
    printf("Type 'help' to list all commands.\n\n");

    init_memory();
    printf("\n");

    shell_run();

    return 0;
}
