/*
 * util.h - Input and string helper functions
 */

#ifndef UTIL_H
#define UTIL_H


int read_line(char *buf, int cap);


int read_int(const char *prompt, int lo, int hi, int *out);


void trim_newline(char *s);

#endif 
