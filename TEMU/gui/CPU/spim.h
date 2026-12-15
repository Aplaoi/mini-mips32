#ifndef TEMU_COMPAT_SPIM_H
#define TEMU_COMPAT_SPIM_H

// QtSpim 界面用到的 spim 内核接口，实现在 gui/bridge/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int int32;
typedef unsigned int uint32;
typedef union { int i; void *p; } intptr_union;

#ifndef NULL
#define NULL 0
#endif

#define streq(s1, s2) (!strcmp(s1, s2))
#define ROUND_UP(V, B) (((int) V + (B-1)) & ~(B-1))
#define ROUND_DOWN(V, B) (((int) V) & ~(B-1))

#ifdef MIN
#undef MIN
#endif
#ifdef MAX
#undef MAX
#endif
#define MIN(A, B) ((A) < (B) ? (A) : (B))
#define MAX(A, B) ((A) > (B) ? (A) : (B))

typedef uint32 mem_addr;

#define BYTES_PER_WORD 4
#define K 1024

typedef union { int i; FILE *f; } port;

int console_input_available(void);
void error(char *fmt, ...);
void fatal_error(char *fmt, ...);
char get_console_char(void);
void put_console_char(char c);
void read_input(char *str, int n);
void run_error(char *fmt, ...);
void write_output(port, const char *fmt, ...);

extern bool bare_machine;
extern bool accept_pseudo_insts;
extern bool delayed_branches;
extern bool delayed_loads;
extern bool quiet;
extern char *exception_file_name;
extern bool force_break;
extern bool parser_error_occurred;
extern int spim_return_value;
extern port message_out, console_out, console_in;
extern bool mapped_io;

extern int initial_text_size;
extern int initial_data_size;
extern mem_addr initial_data_limit;
extern int initial_stack_size;
extern mem_addr initial_stack_limit;
extern int initial_k_text_size;
extern int initial_k_data_size;
extern mem_addr initial_k_data_limit;

#endif
