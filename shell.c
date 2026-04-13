#include <stdio.h>
#include "shell.h"
#include "commands.h"
#include "string.h"

static void shell_execute(char **tokens, int count) {
    if (count == 0 || tokens[0] == NULL) {
        return;
    }

    const char *name = tokens[0];

    for (int i = 0; i < command_count; i++) {
        if (my_strcmp(name, command_table[i].name) == 0) {
            command_table[i].function(tokens + 1);
            return;
        }
    }

    printf("TriCoreOS: unknown command '%s'. "
           "Type 'help' to see available commands.\n", name);
}

void shell_run(void) {
    char  input[MAX_INPUT_LEN];
    char *tokens[MAX_TOKENS + 1];

    while (1) {
        printf("TriCoreOS > ");
        fflush(stdout);

        if (fgets(input, MAX_INPUT_LEN, stdin) == NULL) {
            printf("\nShutting down...\n");
            break;
        }

        int len = my_strlen(input);
        if (len > 0 && input[len - 1] == '\n') {
            input[len - 1] = '\0';
            len--;
        }

        if (len == 0) {
            continue;
        }

        int count = split(input, tokens, MAX_TOKENS);

        if (count > 0) {
            shell_execute(tokens, count);
        }
    }
}
