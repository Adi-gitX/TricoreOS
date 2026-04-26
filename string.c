#include <stddef.h>
#include "string.h"

int my_strlen(const char *s) {
    int len = 0;
    while (s[len] != '\0') {
        len++;
    }
    return len;
}

int my_strcmp(const char *a, const char *b) {
    while (*a != '\0' && *b != '\0' && *a == *b) {
        a++;
        b++;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

char *my_strcpy(char *dst, const char *src) {
    char *origin = dst;
    while ((*dst++ = *src++) != '\0')
        ;
    return origin;
}

char *my_strncpy(char *dst, const char *src, int max) {
    int i = 0;
    while (i < max && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    while (i < max) {
        dst[i++] = '\0';
    }
    return dst;
}

static int is_delim(char c, const char *delim) {
    for (; *delim != '\0'; delim++) {
        if (c == *delim) return 1;
    }
    return 0;
}

static char *strtok_cursor = NULL;

char *my_strtok(char *str, const char *delim) {
    if (str != NULL) {
        strtok_cursor = str;
    }

    if (strtok_cursor == NULL) return NULL;

    while (*strtok_cursor != '\0' && is_delim(*strtok_cursor, delim)) {
        strtok_cursor++;
    }

    if (*strtok_cursor == '\0') {
        strtok_cursor = NULL;
        return NULL;
    }

    char *token_start = strtok_cursor;

    while (*strtok_cursor != '\0' && !is_delim(*strtok_cursor, delim)) {
        strtok_cursor++;
    }

    if (*strtok_cursor != '\0') {
        *strtok_cursor = '\0';
        strtok_cursor++;
    } else {
        strtok_cursor = NULL;
    }

    return token_start;
}

int split(char *input, char **tokens, int max_tokens) {
    int   count = 0;
    char *tok   = my_strtok(input, " \t");

    while (tok != NULL && count < max_tokens) {
        tokens[count++] = tok;
        tok = my_strtok(NULL, " \t");
    }

    tokens[count] = NULL;
    return count;
}
