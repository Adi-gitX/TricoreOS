#include <stdio.h>
#include <errno.h>
#include <unistd.h>
#include <sys/select.h>
#include <sys/time.h>
#include "shell.h"
#include "commands.h"
#include "string.h"
#include "scheduler.h"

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

void shell_execute_line(char *line) {
    if (line == NULL) return;

    int len = my_strlen(line);
    if (len > 0 && line[len - 1] == '\n') {
        line[len - 1] = '\0';
        len--;
    }
    if (len == 0) return;

    char *tokens[MAX_TOKENS + 1];
    int   count = split(line, tokens, MAX_TOKENS);
    if (count > 0) shell_execute(tokens, count);
}

static int wait_for_input(void) {
    while (1) {
        fd_set         rfds;
        struct timeval tv;

        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        tv.tv_sec  = 0;
        tv.tv_usec = 100 * 1000;

        int r = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);

        if (r > 0 && FD_ISSET(STDIN_FILENO, &rfds)) {
            return 1;
        }
        if (r < 0) {
            if (errno == EINTR) continue;
            return 0;
        }
        if (scheduler_tick()) {
            printf("TriCoreOS > ");
            fflush(stdout);
        }
    }
}

void shell_run(void) {
    char  input[MAX_INPUT_LEN];
    char *tokens[MAX_TOKENS + 1];

    while (1) {
        printf("TriCoreOS > ");
        fflush(stdout);

        if (!wait_for_input()) {
            printf("\nShutting down...\n");
            break;
        }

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
