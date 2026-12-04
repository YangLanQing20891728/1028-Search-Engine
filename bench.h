/*
 * bench.h - linear scan vs. indexed lookup
 * Owner: D    Implementation: bench.c
 */

#ifndef BENCH_H
#define BENCH_H

#include "common.h"

/*
 * Run the same query set with both methods and print total time, average
 * time per query and the speed-up.
 * The linear scan rereads the documents every time; the indexed run only
 * walks the posting lists.
 */
void bench_compare(Engine *e);

#endif /* BENCH_H */
