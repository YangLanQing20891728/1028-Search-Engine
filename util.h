/*
 * util.h - 输入与字符串小工具
 * 维护：A    实现：util.c
 */

#ifndef UTIL_H
#define UTIL_H

/* 读一整行（最多 cap-1 个字符）。成功 1，Ctrl+Z 0 */
int read_line(char *buf, int cap);

/* 读 [lo, hi] 的整数，输入非法就重问。成功 1，Ctrl+Z 0 */
int read_int(const char *prompt, int lo, int hi, int *out);

/* 去掉字符串末尾的 \r 和 \n */
void trim_newline(char *s);

#endif 
