#include "index.h"
#include "tokenize.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LINE_BUF        8192    /* keep in sync with LINE_LEN in doc.c */
#define MAX_WORDS_LINE   256
static int lower_bound(const Engine *e, const char *word)
{
    int lo = 0;
    int hi = e->term_count;

    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        int cmp = strcmp(e->terms[mid].word, word);

        if (cmp < 0)
            lo = mid + 1; 
        else
            hi = mid;
    }
    return lo;
}

int index_find(const Engine *e, const char *word)
{
    int pos = lower_bound(e, word);

    if (pos < e->term_count && strcmp(e->terms[pos].word, word) == 0)
        return pos;
    return -1;
}

int index_add(Engine *e, const char *word, int doc_id)
{
    size_t len;
    int pos;

    if (word == NULL || word[0] == '\0')
        return -1;

    len = strlen(word);
    if (len >= WORD_LEN)
        return -1;

    pos = lower_bound(e, word);

    if (pos < e->term_count && strcmp(e->terms[pos].word, word) == 0) {
        Term *t = &e->terms[pos];

        if (t->tail != NULL && t->tail->doc_id == doc_id) {
            t->tail->tf++;
            return pos;
        }

        {
            Posting *p = (Posting *)malloc(sizeof *p);
            if (p == NULL)
                return -1;
            p->doc_id = doc_id;
            p->tf     = 1;
            p->next   = NULL;

            if (t->tail != NULL)
                t->tail->next = p;
            else
                t->head = p;
            t->tail = p;
            t->df++;
            e->post_total++;
        }
        return pos;
    }

    if (e->term_count >= MAX_TERMS)
        return -1;

    {
        char    *copy;
        Posting *p;
        Term    *t;

        copy = (char *)malloc(len + 1);
        if (copy == NULL)
            return -1;
        memcpy(copy, word, len + 1);

        p = (Posting *)malloc(sizeof *p);
        if (p == NULL) {
            free(copy);
            return -1;
        }
        p->doc_id = doc_id;
        p->tf     = 1;
        p->next   = NULL;

        memmove(&e->terms[pos + 1], &e->terms[pos],
                (size_t)(e->term_count - pos) * sizeof(Term));

        t = &e->terms[pos];
        t->word = copy;
        t->df   = 1;
        t->head = p;
        t->tail = p;
        e->term_count++;
        e->post_total++;
    }
    return pos;
}

void build_index(Engine *e)
{
    char line[LINE_BUF];
    char words[MAX_WORDS_LINE][WORD_LEN];
    int i;

    index_free(e);

    for (i = 0; i < e->doc_count; i++) {
        FILE *fp = fopen(e->docs[i].path, "r");
        int n, j;

        if (fp == NULL)
            continue;

        while (fgets(line, sizeof line, fp) != NULL) {
            n = split_line(line, words, MAX_WORDS_LINE);
            for (j = 0; j < n; j++) {
                if (index_add(e, words[j], i) < 0) {
                    printf("  warning: cannot add term (table full or out of memory)\n");
                    printf("  index is incomplete\n");
                    fclose(fp);
                    return;
                }
            }
        }
        fclose(fp);
    }
}

void index_free(Engine *e)
{
    int i;

    for (i = 0; i < e->term_count; i++) {
        Posting *p = e->terms[i].head;

        while (p != NULL) {
            Posting *next = p->next;
            free(p);
            p = next;
        }

        free(e->terms[i].word); 
        e->terms[i].word = NULL;
        e->terms[i].head = NULL;
        e->terms[i].tail = NULL;
        e->terms[i].df   = 0;
    }

    e->term_count = 0;
    e->post_total = 0;
}

void index_stats(const Engine *e, int *term_n, int *post_n)
{
    int i;
    int total = 0;

    for (i = 0; i < e->term_count; i++) {
        const Posting *p = e->terms[i].head;
        while (p != NULL) {
            total++;
            p = p->next;
        }
    }

    if (term_n != NULL) *term_n = e->term_count;
    if (post_n != NULL) *post_n = total;
}

#define INDEX_MAGIC   "CIDX"
#define INDEX_VERSION 1

int index_save(const Engine *e, const char *path)
{
    FILE *fp;
    int   i;
    int   version = INDEX_VERSION;

    if (e == NULL || path == NULL || path[0] == '\0')
        return -1;
    if (e->term_count <= 0)
        return -1;

    fp = fopen(path, "wb");
    if (fp == NULL)
        return -1;

    if (fwrite(INDEX_MAGIC, 1, 4, fp) != 4 ||
        fwrite(&version, sizeof(int), 1, fp) != 1 ||
        fwrite(&e->doc_count, sizeof(int), 1, fp) != 1 ||
        fwrite(&e->term_count, sizeof(int), 1, fp) != 1 ||
        fwrite(&e->post_total, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    for (i = 0; i < e->doc_count; i++) {
        const Document *d = &e->docs[i];
        if (fwrite(&d->id, sizeof(int), 1, fp) != 1 ||
            fwrite(&d->word_count, sizeof(int), 1, fp) != 1 ||
            fwrite(d->name, 1, sizeof d->name, fp) != sizeof d->name ||
            fwrite(d->path, 1, sizeof d->path, fp) != sizeof d->path) {
            fclose(fp);
            return -1;
        }
    }

    for (i = 0; i < e->term_count; i++) {
        const Term    *t = &e->terms[i];
        int            wlen = (int)strlen(t->word);
        const Posting *p;

        if (fwrite(&wlen, sizeof(int), 1, fp) != 1 ||
            fwrite(t->word, 1, (size_t)wlen, fp) != (size_t)wlen ||
            fwrite(&t->df, sizeof(int), 1, fp) != 1) {
            fclose(fp);
            return -1;
        }

        for (p = t->head; p != NULL; p = p->next) {
            if (fwrite(&p->doc_id, sizeof(int), 1, fp) != 1 ||
                fwrite(&p->tf, sizeof(int), 1, fp) != 1) {
                fclose(fp);
                return -1;
            }
        }
    }

    if (fclose(fp) != 0)
        return -1;
    return 0;
}

int index_load(Engine *e, const char *path)
{
    FILE *fp;
    char  magic[4];
    int   version = 0;
    int   doc_count = 0;
    int   term_count = 0;
    int   post_total = 0;
    int   i;

    if (e == NULL || path == NULL || path[0] == '\0')
        return -1;

    fp = fopen(path, "rb");
    if (fp == NULL)
        return -1;

    if (fread(magic, 1, 4, fp) != 4 ||
        memcmp(magic, INDEX_MAGIC, 4) != 0 ||
        fread(&version, sizeof(int), 1, fp) != 1 ||
        version != INDEX_VERSION ||
        fread(&doc_count, sizeof(int), 1, fp) != 1 ||
        fread(&term_count, sizeof(int), 1, fp) != 1 ||
        fread(&post_total, sizeof(int), 1, fp) != 1) {
        fclose(fp);
        return -1;
    }

    if (doc_count < 0 || doc_count > MAX_DOCS ||
        term_count < 0 || term_count > MAX_TERMS ||
        post_total < 0) {
        fclose(fp);
        return -1;
    }

    index_free(e);
    e->doc_count = 0;

    for (i = 0; i < doc_count; i++) {
        Document *d = &e->docs[i];
        if (fread(&d->id, sizeof(int), 1, fp) != 1 ||
            fread(&d->word_count, sizeof(int), 1, fp) != 1 ||
            fread(d->name, 1, sizeof d->name, fp) != sizeof d->name ||
            fread(d->path, 1, sizeof d->path, fp) != sizeof d->path) {
            fclose(fp);
            index_free(e);
            e->doc_count = 0;
            return -1;
        }
        d->name[sizeof d->name - 1] = '\0';
        d->path[sizeof d->path - 1] = '\0';
    }
    e->doc_count = doc_count;

    for (i = 0; i < term_count; i++) {
        int   wlen = 0;
        int   df = 0;
        int   j;
        char *word;
        Term *t = &e->terms[i];

        if (fread(&wlen, sizeof(int), 1, fp) != 1 ||
            wlen <= 0 || wlen >= WORD_LEN) {
            fclose(fp);
            index_free(e);
            e->doc_count = 0;
            return -1;
        }

        word = (char *)malloc((size_t)wlen + 1);
        if (word == NULL) {
            fclose(fp);
            index_free(e);
            e->doc_count = 0;
            return -1;
        }

        if (fread(word, 1, (size_t)wlen, fp) != (size_t)wlen ||
            fread(&df, sizeof(int), 1, fp) != 1 ||
            df < 0) {
            free(word);
            fclose(fp);
            index_free(e);
            e->doc_count = 0;
            return -1;
        }
        word[wlen] = '\0';

        t->word = word;
        t->df   = df;
        t->head = NULL;
        t->tail = NULL;
        e->term_count++;

        for (j = 0; j < df; j++) {
            Posting *p = (Posting *)malloc(sizeof *p);
            if (p == NULL ||
                fread(&p->doc_id, sizeof(int), 1, fp) != 1 ||
                fread(&p->tf, sizeof(int), 1, fp) != 1) {
                free(p);
                fclose(fp);
                index_free(e);
                e->doc_count = 0;
                return -1;
            }
            p->next = NULL;
            if (t->tail != NULL)
                t->tail->next = p;
            else
                t->head = p;
            t->tail = p;
            e->post_total++;
        }
    }

    fclose(fp);
    return 0;
}
