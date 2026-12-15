#ifndef TEMU_COMPAT_STRING_STREAM_H
#define TEMU_COMPAT_STRING_STREAM_H

/* 字符串流：仅供 format_an_inst 组帧使用 */

#include "spim.h"

typedef struct str_stream {
    char *str;
    int index;
    int size;
} str_stream;

void ss_init(str_stream *ss);
void ss_clear(str_stream *ss);
void ss_erase(str_stream *ss, int n);
int ss_length(str_stream *ss);
char *ss_to_string(str_stream *ss);
void ss_printf(str_stream *ss, char *fmt, ...);

#endif
