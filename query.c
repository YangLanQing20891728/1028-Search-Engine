#include "common.h"
#include "query.h"
#include "tokenize.h"
#include <string.h>

int parse_query(const char *line, Query *q) {
    char tmp[MAX_QUERY_WORDS * 16][WORD_LEN];
    int n = split_line(line, tmp, MAX_QUERY_WORDS * 16);
    int i, j;

    q->count = 0;

    for (i = 0; i < n; i++) {
        int found = 0;

        for (j = 0; j < q->count; j++) {
            if (strcmp(q->word[j], tmp[i]) == 0) {
                q->qtf[j]++;
                found = 1;
                break;
            }
        }

        if (!found && q->count < MAX_QUERY_WORDS) {
            strcpy(q->word[q->count], tmp[i]);
            q->qtf[q->count] = 1;
            q->count++;
        }
    }

    return q->count;
}