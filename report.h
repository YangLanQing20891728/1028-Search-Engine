/*
 * report.h - result and statistics output
 * Owner: D    Implementation: report.c
 */

#ifndef REPORT_H
#define REPORT_H

#include "common.h"

/*
 * Print the ranking table: rank, file name, score, matched words.
 * When n is 0, print an explicit "no match" message.
 */
void show_results(const Engine *e, const Query *q, const Result *r, int n);

/* Print document count, total words, term table size, posting node count. */
void show_stats(const Engine *e);

/* Write the statistics to a text file; on failure print a message, do not abort. */
void save_report(const Engine *e, const char *path);

#endif /* REPORT_H */
