#ifndef COMMON_H
#define COMMON_H

#define MAX_DOCS        1000
#define MAX_TERMS       50000
#define WORD_LEN        32
#define MAX_QUERY_WORDS 16
#define MAX_RESULTS     200

typedef struct {
    int id;
    char name[128];
    char path[256];
    int word_count;
} Document;

struct Posting {
    int doc_id;
    int tf;
    struct Posting *next;
};
typedef struct Posting Posting;

typedef struct {
    char *word;
    int df;
    Posting *head;
    Posting *tail;
} Term;

typedef struct {
    char word[MAX_QUERY_WORDS][WORD_LEN];
    int qtf[MAX_QUERY_WORDS];
    int count;
} Query;

typedef struct {
    int      doc_id;
    int      score;
    unsigned matched;   /* bitmask of matched query terms */
} Result;

typedef struct {
    Document docs[MAX_DOCS];
    int doc_count;
    Term terms[MAX_TERMS];
    int term_count;
    int post_total;
} Engine;

#endif