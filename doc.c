/*
 * doc.c - Document loading and word counting
 */

#include "doc.h"
#include "tokenize.h"
#include "util.h"

#include <stdio.h>
#include <string.h>

#define LINE_LEN        8192    /* keep in sync with LINE_BUF in index.c */
#define WORDS_PER_LINE   256    /* max tokens per line */

static void copy_str(char *dst, int cap, const char *src)
{
    int i = 0;

    while (i < cap - 1 && src[i] != '\0') {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

/* Count tokens in a file using split_line; returns -1 on open failure. */
static int count_words(const char *path)
{
    char line[LINE_LEN];
    char words[WORDS_PER_LINE][WORD_LEN];
    FILE *fp;
    int   total = 0;

    fp = fopen(path, "r");
    if (fp == NULL) {
        return -1;
    }

    while (fgets(line, (int)sizeof line, fp) != NULL) {
        total += split_line(line, words, WORDS_PER_LINE);
    }

    fclose(fp);
    return total;
}

/* Join dir and filename with '/'; returns 0 if dst is too small. */
static int join_path(char *dst, int cap, const char *dir, const char *name)
{
    int i = 0;

    if (dir != NULL && dir[0] != '\0') {
        while (*dir != '\0') {
            if (i >= cap - 1) {
                return 0;
            }
            dst[i++] = *dir++;
        }
        if (i >= cap - 1) {
            return 0;
        }
        dst[i++] = '/';
    }

    while (*name != '\0') {
        if (i >= cap - 1) {
            return 0;
        }
        dst[i++] = *name++;
    }

    dst[i] = '\0';
    return 1;
}

int load_collection(Engine *e, const char *list_path, const char *dir)
{
    FILE *fp;
    char  line[LINE_LEN];
    char  path[256];
    int   loaded = 0;
    int   skipped = 0;

    if (e == NULL || list_path == NULL) {
        return -1;
    }

    fp = fopen(list_path, "r");
    if (fp == NULL) {
        printf("  cannot open list file: %s\n", list_path);
        return -1;
    }

    /* Reset document count on reload. */
    e->doc_count = 0;

    while (fgets(line, (int)sizeof line, fp) != NULL) {
        int n_words;

        trim_newline(line);

        /* Skip blank lines and comments. */
        if (line[0] == '\0' || line[0] == '#') {
            continue;
        }

        if (e->doc_count >= MAX_DOCS) {
            printf("  hit the limit of %d documents, rest ignored\n", MAX_DOCS);
            break;
        }

        if (!join_path(path, (int)sizeof path, dir, line)) {
            printf("  skip (path too long): %s\n", line);
            skipped++;
            continue;
        }

        /* Skip unreadable files without aborting. */
        n_words = count_words(path);
        if (n_words < 0) {
            printf("  skip (cannot open): %s\n", path);
            skipped++;
            continue;
        }

        e->docs[e->doc_count].id         = e->doc_count;
        e->docs[e->doc_count].word_count = n_words;
        copy_str(e->docs[e->doc_count].name, (int)sizeof e->docs[0].name, line);
        copy_str(e->docs[e->doc_count].path, (int)sizeof e->docs[0].path, path);
        e->doc_count++;
        loaded++;
    }

    fclose(fp);

    printf("  loaded %d document(s)", loaded);
    if (skipped > 0) {
        printf(", skipped %d", skipped);
    }
    printf("\n");

    return loaded;
}
