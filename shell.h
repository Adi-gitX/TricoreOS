#ifndef TRICOREOS_SHELL_H
#define TRICOREOS_SHELL_H

#define MAX_INPUT_LEN  256
#define MAX_TOKENS      64

void shell_run(void);
void shell_execute_line(char *line);

#endif
