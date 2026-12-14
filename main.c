/*
 * main.c - Console menu and command dispatch
 *
 * Build: gcc -std=c11 -Wall -Wextra -Wpedantic -Iinclude src\*.c -o search.exe
 */

#include "common.h"

#include "bench.h"
#include "doc.h"
#include "index.h"
#include "query.h"
#include "rank.h"
#include "report.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

#define DEFAULT_K 10

/* Allocated statically (~1.8 MB) to avoid overflowing the call stack. */
static Engine g_engine;

static int g_topk = DEFAULT_K;

static void print_menu(void)
{
    printf("\n");
    printf("==========================================\n");
    printf("   COMP1028 Document Search System\n");
    printf("==========================================\n");
    printf("   1) Load collection     read the file list\n");
    printf("   2) Build index         build the inverted index\n");
    printf("   3) Show statistics     documents and terms\n");
    printf("   4) Search              query and rank\n");
    printf("   5) View document       print one document\n");
    printf("   6) Save report         write report.txt\n");
    printf("   7) Benchmark           index vs linear scan\n");
    printf("   8) Settings            set top K (%d)\n", g_topk);
    printf("   9) Save index          write index.dat\n");
    printf("  10) Load index          reload index.dat\n");
    printf("   0) Exit\n");
    printf("------------------------------------------\n");
}

/* 1. Load document collection */
static void do_load(void)
{
    char  list[256];
    char  dir[256];
    char *slash;
    char *backslash;

    printf("  list file, or press Enter for data/collection.txt: ");
    if (read_line(list, (int)sizeof list) == 0) {
        return;
    }
    if (list[0] == '\0') {
        strcpy(list, "data/collection.txt");
    }

    /* Extract directory prefix from list path, or default to "." */
    strcpy(dir, list);
    slash = strrchr(dir, '/');
    backslash = strrchr(dir, '\\');
    if (backslash != NULL && (slash == NULL || backslash > slash)) {
        slash = backslash;
    }
    if (slash != NULL) {
        *slash = '\0';
    } else {
        strcpy(dir, ".");
    }

    if (load_collection(&g_engine, list, dir) < 0) {
        printf("  load failed. Choose 1 again and press Enter to use the default path.\n");
        return;
    }

    /* Clear stale index because document IDs have changed. */
    index_free(&g_engine);
    printf("  index cleared, build it again before searching\n");
}

/* 2. Build inverted index */
static void do_build(void)
{
    int term_n = 0;
    int post_n = 0;

    if (g_engine.doc_count <= 0) {
        printf("  load the collection first\n");
        return;
    }

    build_index(&g_engine);
    index_stats(&g_engine, &term_n, &post_n);
    printf("  index built: %d distinct term(s), %d posting node(s)\n",
           term_n, post_n);
}

/* 3. Show statistics */
static void do_stats(void)
{
    if (g_engine.doc_count <= 0) {
        printf("  load the collection first\n");
        return;
    }
    show_stats(&g_engine);
}

/* 4. Search */
static void do_query(void)
{
    char   line[256];
    Query  q;
    Result out[MAX_RESULTS];
    int    n;

    if (g_engine.term_count <= 0) {
        printf("  build the index first\n");
        return;
    }

    printf("  query: ");
    if (read_line(line, (int)sizeof line) == 0) {
        return;
    }

    if (parse_query(line, &q) <= 0) {
        printf("  no searchable word in the query\n");
        return;
    }

    n = do_search(&g_engine, &q, out, MAX_RESULTS);
    sort_desc(out, n);

    /* Truncate after sorting to keep the top K results. */
    if (n > g_topk) {
        n = g_topk;
    }

    show_results(&g_engine, &q, out, n);
}

/* 5. View document */
static void do_view(void)
{
    char  line[512];
    FILE *fp;
    int   id;

    if (g_engine.doc_count <= 0) {
        printf("  load the collection first\n");
        return;
    }

    printf("  document id (0-%d): ", g_engine.doc_count - 1);
    if (read_int("", 0, g_engine.doc_count - 1, &id) == 0) {
        return;
    }

    fp = fopen(g_engine.docs[id].path, "r");
    if (fp == NULL) {
        printf("  cannot open %s\n", g_engine.docs[id].path);
        return;
    }

    printf("\n  ----- %s (%d words) -----\n",
           g_engine.docs[id].name, g_engine.docs[id].word_count);
    while (fgets(line, (int)sizeof line, fp) != NULL) {
        printf("  %s", line);
    }
    printf("\n  -----------------------------\n");
    fclose(fp);
}

/* 6. Save report */
static void do_report(void)
{
    char path[256];

    if (g_engine.doc_count <= 0) {
        printf("  load the collection first\n");
        return;
    }

    printf("  report file [report.txt]: ");
    if (read_line(path, (int)sizeof path) == 0) {
        return;
    }
    if (path[0] == '\0') {
        strcpy(path, "report.txt");
    }

    save_report(&g_engine, path);
}

/* 7. Benchmark */
static void do_bench(void)
{
    bench_compare(&g_engine);
}

/* 8. Settings */
static void do_settings(void)
{
    printf("  current K = %d\n", g_topk);
    printf("  new K (1-100): ");
    if (read_int("", 1, 100, &g_topk) == 0) {
        return;
    }
    printf("  K is now %d\n", g_topk);
}

/* 9. Save index */
static void do_save_index(void)
{
    char path[256];

    if (g_engine.term_count <= 0) {
        printf("  build the index first\n");
        return;
    }

    printf("  index file [index.dat]: ");
    if (read_line(path, (int)sizeof path) == 0) {
        return;
    }
    if (path[0] == '\0') {
        strcpy(path, "index.dat");
    }

    if (index_save(&g_engine, path) < 0) {
        printf("  failed to save index to \"%s\"\n", path);
        return;
    }
    printf("  index saved to \"%s\" (%d term(s), %d posting(s))\n",
           path, g_engine.term_count, g_engine.post_total);
}

/* 10. Load index */
static void do_load_index(void)
{
    char path[256];

    printf("  index file [index.dat]: ");
    if (read_line(path, (int)sizeof path) == 0) {
        return;
    }
    if (path[0] == '\0') {
        strcpy(path, "index.dat");
    }

    if (index_load(&g_engine, path) < 0) {
        printf("  failed to load index from \"%s\"\n", path);
        return;
    }
    printf("  index loaded from \"%s\" (%d doc(s), %d term(s), %d posting(s))\n",
           path, g_engine.doc_count, g_engine.term_count, g_engine.post_total);
}

int main(void)
{
    Engine *e = &g_engine;
    int choice;

    e->doc_count  = 0;
    e->term_count = 0;
    e->post_total = 0;

    for (;;) {
        print_menu();

        if (read_int("  choice: ", 0, 10, &choice) == 0) {
            index_free(&g_engine);
            printf("\n  bye\n");
            return 0;
        }

        switch (choice) {
        case 1:
            do_load();
            break;
        case 2:
            do_build();
            break;
        case 3:
            do_stats();
            break;
        case 4:
            do_query();
            break;
        case 5:
            do_view();
            break;
        case 6:
            do_report();
            break;
        case 7:
            do_bench();
            break;
        case 8:
            do_settings();
            break;
        case 9:
            do_save_index();
            break;
        case 10:
            do_load_index();
            break;
        case 0:
            index_free(&g_engine);
            printf("\n  bye\n");
            return 0;
        default:
            break;
        }
    }
}
