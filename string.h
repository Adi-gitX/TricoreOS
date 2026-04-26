#ifndef TRICOREOS_STRING_H
#define TRICOREOS_STRING_H

int my_strlen(const char *s);
int my_strcmp(const char *a, const char *b);
char *my_strcpy(char *dst, const char *src);
char *my_strncpy(char *dst, const char *src, int max);
char *my_strtok(char *str, const char *delim);
int split(char *input, char **tokens, int max_tokens);

#endif
