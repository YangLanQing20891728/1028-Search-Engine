/*
 * rank.h - scoring, searching and sorting
 * Owner: D    Implementation: rank.c
 */

#ifndef RANK_H
#define RANK_H

#include "common.h"

/*
 * Score every document for the query: sum of tf * qtf over matched words.
 * Results are written to out, at most max entries.
 * Returns the number of entries actually written (what the caller should print).
 */
int do_search(Engine *e, const Query *q, Result *out, int max);

/*
 * Selection sort, highest score first; equal scores by smaller doc id,
 * so the output is reproducible.
 * Compare scores with if, never with subtraction.
 */
void sort_desc(Result *r, int n);

#endif /* RANK_H */
