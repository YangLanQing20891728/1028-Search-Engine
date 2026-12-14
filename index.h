#ifndef INDEX_H
#define INDEX_H

#include "common.h"

int index_find(const Engine *e, const char *word);

int index_add(Engine *e, const char *word, int doc_id);

void build_index(Engine *e);

void index_free(Engine *e);

void index_stats(const Engine *e, int *term_n, int *post_n);

int index_save(const Engine *e, const char *path);

int index_load(Engine *e, const char *path);

#endif
