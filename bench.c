/*
 * bench.c - linear scan vs. inverted index timing
 * Owner: D
 *
 * Depends on: Document.path filled by doc.c (A), index_find (C), and
 * do_search from this project (D).
 *
 * NOTE: README rule 4 says only main.c and report.c may printf. This module
 * must print the comparison result itself, and bench.h declares a void
 * return with no other output channel. That rule needs A to confirm, to
 * allow bench.c as an exception, or to change bench.h so main prints it.
 */

#include "bench.h"
#include "index.h"
#include "rank.h"

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

#define BENCH_QUERIES   20     /* how many query words to sample */
#define BENCH_LINE     512     /* line buffer for file reading */
#define BENCH_REPEAT    50     /* repeats for the indexed run, see below */

/*
 * Copy one line to lower case. The linear scan must compare with the same
 * case rule as the index, otherwise the comparison is not fair.
 */
static void copy_lower(const char *src, char *dst, int cap)
{
    int i = 0;

    while (src[i] != '\0' && i < cap - 1) {
        dst[i] = (char)tolower((unsigned char)src[i]);
        i++;
    }
    dst[i] = '\0';
}

/*
 * Copy one word with a size limit. Words in the term table are already
 * truncated; this is only a second guard.
 */
static void copy_word(char *dst, const char *src, int cap)
{
    int i = 0;

    while (src[i] != '\0' && i < cap - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/*
 * The naive way: for one word, reopen every document, read it line by line
 * and strstr each line. This is exactly the "rescan all documents on every
 * query" that the brief forbids; it is used here as the baseline.
 * Returns the number of matching lines.
 */
static int linear_scan(Engine *e, const char *word)
{
    char  line[BENCH_LINE];
    char  low[BENCH_LINE];
    int   i;
    int   hit = 0;
    FILE *fp;

    for (i = 0; i < e->doc_count; i++) {
        if (e->docs[i].path[0] == '\0') {
            continue;
        }
        fp = fopen(e->docs[i].path, "r");
        if (fp == NULL) {
            continue;
        }
        while (fgets(line, BENCH_LINE, fp) != NULL) {
            copy_lower(line, low, BENCH_LINE);
            if (strstr(low, word) != NULL) {
                hit++;
            }
        }
        fclose(fp);
    }
    return hit;
}

/*
 * Run the same query set twice: once with linear scanning, once through the
 * inverted index, timed with clock(). Query words are sampled evenly from the
 * term table, so no word is hard coded.
 */
void bench_compare(Engine *e)
{
    char   *words[BENCH_QUERIES];
    Result  out[MAX_RESULTS];
    Query   q;
    int     i;
    int     rep;
    int     nq = 0;
    int     step;
    int     n = 0;
    int     hits = 0;
    clock_t t0;
    clock_t t1;
    double  linear_sec;
    double  index_sec;

    if (e == NULL) {
        return;
    }
    if (e->doc_count <= 0) {
        printf("\n  Load the documents first.\n");
        return;
    }
    if (e->term_count <= 0) {
        printf("\n  Build the index first.\n");
        return;
    }

    step = e->term_count / BENCH_QUERIES;
    if (step < 1) {
        step = 1;
    }
    for (i = 0; i < e->term_count && nq < BENCH_QUERIES; i += step) {
        words[nq] = e->terms[i].word;
        nq++;
    }
    if (nq <= 0) {
        printf("\n  The term table is empty.\n");
        return;
    }

    printf("\n  Benchmark\n");
    printf("  queries : %d  (evenly sampled from the term table)\n", nq);

    /* Group A: reopen all documents for every query. */
    t0 = clock();
    for (i = 0; i < nq; i++) {
        hits += linear_scan(e, words[i]);
    }
    t1 = clock();
    if (t0 == (clock_t)(-1) || t1 == (clock_t)(-1)) {
        printf("  clock() is not available on this platform.\n");
        return;
    }
    linear_sec = (double)(t1 - t0) / (double)CLOCKS_PER_SEC;

    /*
     * Group B: through the index. A single pass is often 0 at clock()
     * resolution, so repeat it BENCH_REPEAT times and take the average.
     */
    t0 = clock();
    for (rep = 0; rep < BENCH_REPEAT; rep++) {
        for (i = 0; i < nq; i++) {
            q.count  = 1;
            copy_word(q.word[0], words[i], WORD_LEN);
            q.qtf[0] = 1;
            n = do_search(e, &q, out, MAX_RESULTS);
            if (n < 0) {
                n = 0;
            }
        }
    }
    t1 = clock();
    if (t1 == (clock_t)(-1)) {
        printf("  clock() is not available on this platform.\n");
        return;
    }
    index_sec = (double)(t1 - t0) / (double)CLOCKS_PER_SEC / (double)BENCH_REPEAT;

    printf("  linear scan  : %10.4f s   %10.3f ms/query\n",
           linear_sec, linear_sec * 1000.0 / (double)nq);
    printf("  index lookup : %10.4f s   %10.3f ms/query\n",
           index_sec, index_sec * 1000.0 / (double)nq);

    if (linear_sec > 0.0 && index_sec > 0.0) {
        printf("  speed-up     : %10.1f x\n", linear_sec / index_sec);
    } else if (linear_sec > 0.0) {
        printf("  speed-up     : index is faster than the clock() resolution\n");
    } else {
        printf("  speed-up     : not measurable - the corpus is too small\n");
        printf("                 (both times are 0; rerun with the full collection)\n");
    }

    (void)hits;
    (void)n;
}
