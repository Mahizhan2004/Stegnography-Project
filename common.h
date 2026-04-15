#ifndef COMMON_H
#define COMMON_H

/* Magic string to identify whether stegged or not */
#define MAGIC_STRING "#*"

#endif
#ifndef COLORS_H
#define COLORS_H

#include <stdio.h>

/* Color codes */
#define COLOR_RED     "\033[31m"
#define YELLOW_COLOR "\033[33m"
#define RESET_COLOR  "\033[0m"

#define RED(fmt, ...) \
    printf(COLOR_RED fmt COLOR_RESET, ##__VA_ARGS__)
/* Macro function */
#define YELLOW(fmt, ...) \
    printf(YELLOW_COLOR fmt RESET_COLOR, ##__VA_ARGS__)

#endif
