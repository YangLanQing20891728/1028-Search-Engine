/*
 * report.c - results and statistics output
 * Owner: D
 *
 * README rule 4 allows printf in this file only (plus main.c), so the
 * ranking table, the statistics and the report file are all written here.
 *
 * Depends on (C): index_stats
 */

#include "report.h"
#include "index.h"

#include <stdio.h>

/*
 * Print the ranking table: rank, file name, score, matched query words.
 * When n is 0 (or r is NULL) print an explicit "no match" message instead
 * of an empty table.
 */
void show_results(const Engine *e, const Query *q, const Result *r, int n)
{
    int i;
    int j;

    if (e == NULL || q == NULL) {
        return;
    }
    if (r == NULL || n <= 0) {
        printf("\n  No document contains all of these words.\n");
        return;
    }

    printf("\n  %-4s %-24s %6s  %s\n", "No.", "Document", "Score", "Matched words");
    printf("  ---- ------------------------ ------  -------------------\n");

    for (i = 0; i < n; i++) {
        unsigned m;

        if (r[i].doc_id < 0 || r[i].doc_id >= e->doc_count) {
            continue;
        }

        printf("  %-4d %-24s %6d  ", i + 1, e->docs[r[i].doc_id].name, r[i].score);

        /*
         * Matched words: divide the bit map down bit by bit, remainder 1
         * means the word matched. The bit order is the same as Query.word
         * order (do_search sets them in that order).
         */
        m = r[i].matched;
        for (j = 0; j < q->count; j++) {
            if (m % 2 == 1) {
                printf("%s ", q->word[j]);
            }
            m = m / 2;
        }
        printf("\n");
    }
    printf("\n  %d document(s) shown.\n", n);
}

/*
 * Print three levels of statistics: documents, term table, posting lists.
 * The term and posting numbers come from index_stats, so they are the same
 * values C computed; total words is summed here from word_count.
 */
void show_stats(const Engine *e)
{
    int i;
    int total_words = 0;
    int term_n = 0;
    int post_n = 0;

    if (e == NULL) {
        return;
    }

    for (i = 0; i < e->doc_count; i++) {
        total_words += e->docs[i].word_count;
    }
    index_stats(e, &term_n, &post_n);

    printf("\n  ----------------------------------------------\n");
    printf("  Documents      : %d\n", e->doc_count);
    printf("  Total words    : %d\n", total_words);
    printf("  Distinct terms : %d\n", term_n);
    printf("  Posting nodes  : %d\n", post_n);
    printf("  ----------------------------------------------\n");
}

/*
 * Write the same three levels of numbers to a text file, plus per-document
 * detail. If the file cannot be opened, print a message and return without
 * interrupting the program.
 */
void save_report(const Engine *e, const char *path)
{
    FILE *fp;
    int   i;
    int   total_words = 0;
    int   term_n = 0;
    int   post_n = 0;

    if (e == NULL || path == NULL) {
        return;
    }

    for (i = 0; i < e->doc_count; i++) {
        total_words += e->docs[i].word_count;
    }
    index_stats(e, &term_n, &post_n);

    fp = fopen(path, "w");
    if (fp == NULL) {
        printf("  Cannot open \"%s\" for writing.\n", path);
        return;
    }

    fprintf(fp, "COMP1028 Document Search - index report\n");
    fprintf(fp, "=======================================\n");
    fprintf(fp, "documents      : %d\n", e->doc_count);
    fprintf(fp, "total words    : %d\n", total_words);
    fprintf(fp, "distinct terms : %d\n", term_n);
    fprintf(fp, "posting nodes  : %d\n", post_n);
    fprintf(fp, "=======================================\n");
    fprintf(fp, "id    file                       words\n");
    fprintf(fp, "----  ---------------------------  -----\n");

    for (i = 0; i < e->doc_count; i++) {
        fprintf(fp, "%03d   %-26s  %5d\n", e->docs[i].id, e->docs[i].name,
                e->docs[i].word_count);
    }

    fclose(fp);
    printf("  Report written to \"%s\".\n", path);
}
