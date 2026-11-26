/*
 * common.h - 全组共用的常量与类型
 *
 * 只放类型和常量，不放变量定义（变量在 main.c 中定义一次）。
 * 维护：A
 */

#ifndef COMMON_H
#define COMMON_H

/* 规模上限 */
#define MAX_DOCS         500    /* 最多文档数 */
#define MAX_TERMS      30000    /* 最多不同词数 */
#define WORD_LEN          32    /* 单词最大长度，含结尾 '\0' */
#define MAX_QUERY_WORDS   16
#define MAX_RESULTS      200
#define TOP_K             10

/* 文档 */
typedef struct {
    int  id;            /* 编号，按清单顺序分配，运行期不变 */
    char name[128];     /* 文件名 */
    char path[256];     /* 完整路径，建索引时重新打开用 */
    int  word_count;    /* 词数 */
} Document;

/* 倒排链节点：某词在某篇中出现 tf 次 */
typedef struct Posting {
    int  doc_id;
    int  tf;
    struct Posting *next;
} Posting;

/* 词条。词表按 strcmp 升序排列，供二分查找 */
typedef struct {
    char    *word;      /* 堆上的副本，由 index_free 释放 */
    int      df;        /* 含该词的文档数 */
    Posting *head;
    Posting *tail;      /* 尾指针，用于尾插 */
} Term;

/* 查询。重复词合并，次数记入 qtf */
typedef struct {
    char word[MAX_QUERY_WORDS][WORD_LEN];
    int  qtf[MAX_QUERY_WORDS];
    int  count;         /* 0 表示空查询 */
} Query;

typedef struct {
    int      doc_id;
    int      score;
    unsigned matched;   /* 位图：第 i 位为 1 表示第 i 个查询词命中 */
} Result;


typedef struct {
    Document docs[MAX_DOCS];
    int      doc_count;
    Term     terms[MAX_TERMS];
    int      term_count;
    int      post_total;    /* 倒排链节点总数 */
} Engine;

#endif 
