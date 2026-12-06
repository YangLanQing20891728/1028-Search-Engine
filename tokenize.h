#ifndef TOKENIZE_H
#define TOKENIZE_H

#include "common.h"

int split_line(const char *line, char words[][WORD_LEN], int max);
int is_stopword(const char *w);

#endif