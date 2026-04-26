#ifndef TRICOREOS_COMMANDS_H
#define TRICOREOS_COMMANDS_H

typedef struct {
    const char *name;
    void      (*function)(char **args);
    const char *description;
} Command;

extern Command command_table[];
extern int     command_count;

void cmd_echo   (char **args);
void cmd_help   (char **args);
void cmd_clear  (char **args);
void cmd_exit   (char **args);
void cmd_alloc  (char **args);
void cmd_free   (char **args);
void cmd_memdump(char **args);

void cmd_calc   (char **args);

void cmd_start  (char **args);
void cmd_ps     (char **args);
void cmd_kill   (char **args);

#endif
