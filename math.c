#include <stddef.h>
#include "math.h"

int my_abs(int x) {
    return (x < 0) ? -x : x;
}

int my_min(int a, int b) { return (a < b) ? a : b; }
int my_max(int a, int b) { return (a > b) ? a : b; }

int my_pow(int base, int exp) {
    if (exp < 0) return 0;
    int result = 1;
    while (exp > 0) {
        if (exp & 1) result *= base;
        base *= base;
        exp  >>= 1;
    }
    return result;
}

int my_sqrt(int n) {
    if (n < 0)  return 0;
    if (n < 2)  return n;
    int x = n;
    int y = (x + 1) / 2;
    while (y < x) {
        x = y;
        y = (x + n / x) / 2;
    }
    return x;
}

int my_atoi(const char *s) {
    int result = 0;
    int sign   = 1;

    while (*s == ' ' || *s == '\t') s++;
    if      (*s == '-') { sign = -1; s++; }
    else if (*s == '+') {             s++; }

    while (*s >= '0' && *s <= '9') {
        result = result * 10 + (*s - '0');
        s++;
    }
    return sign * result;
}

int is_numeric(const char *s) {
    if (s == NULL || *s == '\0') return 0;
    if (*s == '+' || *s == '-')  s++;
    if (*s == '\0') return 0;
    while (*s != '\0') {
        if (*s < '0' || *s > '9') return 0;
        s++;
    }
    return 1;
}
