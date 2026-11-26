/*
 * main.c - 菜单与调度
 * 维护：A
 */

#include "common.h"

#include <stdio.h>


static Engine g_engine;/*只能这里调用*/

static void print_menu(void)
{
    printf("\n");
    printf("==========================================\n");
    printf("   COMP1028 Document Search System\n");
    printf("==========================================\n");
    printf("   1) Load collection    \n");//载入文档清单
    printf("   2) Build index        \n");//建立倒排索引
    printf("   3) Show statistics    \n");//统计信息
    printf("   4) Search             \n");//搜索
    printf("   5) View document      \n");//查看文档
    printf("   6) Save report        \n");//导出报告
    printf("   7) Benchmark          \n");//性能对比
    printf("   8) Settings           \n");//显示条数
    printf("   0) Exit               \n");//退出
    printf("------------------------------------------\n");
}

int main(void)//初始化结构体变量
{
    Engine *e = &g_engine;

    e->doc_count  = 0;
    e->term_count = 0;
    e->post_total = 0;

    print_menu();
    printf("\n  Already upload %d data,word list %d words.\n", e->doc_count, e->term_count);

    return 0;
}
