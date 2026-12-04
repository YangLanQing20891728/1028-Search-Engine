/*
 * rank.c - scoring and sorting
 * Owner: D
 *
 * This file only reaches the inverted index through index.h.
 * It does no file I/O and prints nothing.
 *
 * Depends on (C): index_find
 */

#include "rank.h"
#include "index.h"

#include <stddef.h>    /* NULL */

/*
 * Score every document for the given query.
 * For each distinct query word: look it up once, walk its posting list,
 * add tf * qtf to the document score, and set the matched bit for word k.
 * Documents with a positive score are copied to out, in doc_id order.
 *
 * Returns the number of results actually written to out (0 means no hit).
 */
int do_search(Engine *e, const Query *q, Result *out, int max)
{
    Result tmp[MAX_DOCS];      /* 500 * 12 = 6000 bytes on the stack */
    int  i;
    int  k;
    int  n;
    unsigned bit;

    if (e == NULL || q == NULL || out == NULL || max <= 0) {
        return 0;
    }
    if (q->count <= 0) {
        return 0;
    }
    if (max > MAX_DOCS) {
        max = MAX_DOCS;
    }

    /* Clear the table; the doc id is the array index. */
    for (i = 0; i < e->doc_count; i++) {
        tmp[i].doc_id  = i;
        tmp[i].score   = 0;
        tmp[i].matched = 0;
    }

    /*
     * Bit for word k is 1, 2, 4, 8 ... built by repeated doubling, so no
     * shift operator is used. MAX_QUERY_WORDS is 16, well inside the 32
     * bits of an unsigned int.
     */
    bit = 1;
    for (k = 0; k < q->count; k++) {
        int idx = index_find(e, q->word[k]);

        if (idx >= 0) {
            Posting *p;

            for (p = e->terms[idx].head; p != NULL; p = p->next) {
                /* Guard: the id must be inside the loaded range. */
                if (p->doc_id >= 0 && p->doc_id < e->doc_count) {
                    tmp[p->doc_id].score += p->tf * q->qtf[k];
                    tmp[p->doc_id].matched = tmp[p->doc_id].matched + bit;
                }
            }
        }
        bit = bit * 2;
    }

    /* Collect results in doc_id order; stop at max. */
    n = 0;
    for (i = 0; i < e->doc_count && n < max; i++) {
        if (tmp[i].score > 0) {
            out[n] = tmp[i];
            n++;
        }
    }
    return n;
}

/*
 * Selection sort, highest score first.
 * Equal scores are ordered by the smaller doc id, so the same query always
 * produces the same output.
 * Scores are compared with if, never with subtraction: subtracting two ints
 * can overflow and can turn different scores into zero.
 */
void sort_desc(Result *r, int n)
{
    int    i;
    int    j;
    int    best;
    Result t;

    if (r == NULL || n <= 1) {
        return;
    }

    for (i = 0; i < n - 1; i++) {
        best = i;
        for (j = i + 1; j < n; j++) {
            if (r[j].score > r[best].score) {
                best = j;
            } else if (r[j].score == r[best].score && r[j].doc_id < r[best].doc_id) {
                best = j;
            }
        }
        if (best != i) {
            t = r[i];
            r[i] = r[best];
            r[best] = t;
        }
    }
}
