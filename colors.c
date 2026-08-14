#include <stdio.h>
#include "colors.h"

// Colors
char *blue(const char *s) {
    static char buf[256];
    snprintf(buf, sizeof(buf), "\033[1;34m%s\033[0m", s);
    return buf;
}

char *red(const char *s) {
    static char buf[256];
    snprintf(buf, sizeof(buf), "\033[1;32m%s\033[0m", s);
    return buf;
}

char *yellow(const char *s) {
    static char buf[256];
    snprintf(buf, sizeof(buf), "\033[1;33m%s\033[0m", s);
    return buf;
}
