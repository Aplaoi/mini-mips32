#ifndef __WATCHPOINT_H__
#define __WATCHPOINT_H__

#include "common.h"

typedef struct watchpoint {
    int NO;
    struct watchpoint *next;
    char *expr;
    uint32_t value;

} WP;

WP *new_wp();
void free_wp(WP *wp);
bool check_wp();
WP *get_wp(int no);
void display_wp();

#endif
