/*
 * util.c - Console input and string helpers
 */

#include "util.h"

#include <stdio.h>
#include <string.h>

/* Strip trailing '\n' and '\r' characters. */
void trim_newline(char *s)
{
    int i;

    if (s == NULL) {
        return;
    }

    i = (int)strlen(s) - 1;

    while (i >= 0 && (s[i] == '\n' || s[i] == '\r')) {
        s[i] = '\0';
        i--;
    }
}


int read_line(char *buf, int cap)
{
    int ch;

    if (fgets(buf, cap, stdin) == NULL) {
        buf[0] = '\0';
        return 0;
    }

    if (strchr(buf, '\n') == NULL) {
        while ((ch = getchar()) != '\n' && ch != EOF) {
            /* Discard remaining characters on long lines. */
        }
    }

    trim_newline(buf);
    return 1;
}


int read_int(const char *prompt, int lo, int hi, int *out)
{
    char buf[32];
    int  i, v, ok;

    while(1) {
        if (prompt != NULL) {
            printf("%s", prompt);
            fflush(stdout);
        }

        if (read_line(buf, (int)sizeof buf) == 0) {
            return 0;                    /* EOF */
        }

        v = 0;
        ok = 1;

        for (i = 0; buf[i] != '\0'; i++) {
            if (buf[i] < '0' || buf[i] > '9') {
                ok = 0;
                break;
            }
            v = v * 10 + (buf[i] - '0');
            if (v > hi) {
                ok = 0;
                break;
            }
        }

        if (i == 0) {
            ok = 0;
        }

        if (ok && v >= lo) {
            *out = v;
            return 1;
        }

        printf("  Input integer between %d to %d .\n", lo, hi);
    }
}
