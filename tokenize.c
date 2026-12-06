#include "common.h"
#include "tokenize.h"
#include <ctype.h>
#include <string.h>

int split_line(const char *line, char words[][WORD_LEN], int max) {
    int n = 0;
    int len = 0;
    char buf[WORD_LEN];
    const unsigned char *p = (const unsigned char *)line;

    for (;;) {
        unsigned char c = *p;

        if (c != '\0' && isalnum(c)) {
            if (len < WORD_LEN - 1) {
                buf[len] = (char)tolower(c);
                len++;
            }
        } else {
            if (len >= 2 && n < max) {
                buf[len] = '\0';
                strcpy(words[n], buf);
                n++;
            }
            len = 0;
            if (c == '\0') break;
        }
        p++;
    }
    return n;
}

int is_stopword(const char *w) {
    static const char *STOP[] = {
        "the", "a", "an", "of", "to", "and", "in", "is", "are", "for",
        "on", "at", "by", "with", "from", "as", "it", "be", "or", "not"
    };
    int i;
    int n = (int)(sizeof(STOP) / sizeof(STOP[0]));
    for (i = 0; i < n; i++) {
        if (strcmp(w, STOP[i]) == 0) {
            return 1;
        }
    }
    return 0;
}