/*
 * util.c - 输入与字符串小工具
 * 负责：A
 */

#include "util.h"

#include <stdio.h>
#include <string.h>

/*
 * 从后往前把 \n 和 \r 改成结束符。
 */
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
            /* 丢弃多余的字符 */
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
            fflush(stdout);              /* 提示后面没有换行，先刷出去 */
        }

        if (read_line(buf, (int)sizeof buf) == 0) {
            return 0;                    /* Ctrl+Z */
        }

        v = 0;
        ok = 1;

        for (i = 0; buf[i] != '\0'; i++) {
            if (buf[i] < '0' || buf[i] > '9') {
                ok = 0;                  /* 出现非数字字符 */
                break;
            }
            v = v * 10 + (buf[i] - '0');
            if (v > hi) {
                ok = 0;                  /* 已经超出上限，顺便防溢出 */
                break;
            }
        }

        if (i == 0) {
            ok = 0;                      /* 空行 */
        }

        if (ok && v >= lo) {
            *out = v;
            return 1;
        }

        printf("  Input integer between %d to %d .\n", lo, hi);
    }
}
