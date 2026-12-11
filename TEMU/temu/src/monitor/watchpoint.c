#include "watchpoint.h"
#include "expr.h"
#include "reg.h"

#define NR_WP 32

static WP wp_pool[NR_WP];
static WP *head, *free_;

void init_wp_pool() {
    int i;
    for (i = 0; i < NR_WP; i++) {
        wp_pool[i].NO = i;
        wp_pool[i].next = &wp_pool[i + 1];
    }
    wp_pool[NR_WP - 1].next = NULL;

    head = NULL;
    free_ = wp_pool;
}

/* TODO: Implement the functionality of watchpoint */

WP *new_wp() {
    if (free_ == NULL) {
        assert(0);
        return NULL;
    }
    WP *temp = free_;
    free_ = free_->next;
    temp->next = head;
    head = temp;
    return temp;
}

void free_wp(WP *wp) {
    Assert(wp, "wp is NULL");
    WP *temp = head;
    if (head == wp) {
        head = head->next;
    } else {
        while (temp != NULL && temp->next != wp) {
            temp = temp->next;
        }
        if (temp != NULL) {
            temp->next = wp->next;
        }
    }
    wp->next = free_;
    free_ = wp;
}

bool check_wp() {
    WP *temp = head;
    bool success = true;
    while (temp != NULL) {
        uint32_t new_result = expr(temp->expr, &success);
        Assert(success, "Wrong expression");
        if (new_result != temp->value) {
            printf("Hint watchpoint %d at address 0x%08x\n", temp->NO, cpu.pc);
            temp->value = new_result;
            return true;
        }
        temp = temp->next;
    }
    return false;
}

WP *get_wp(int no) {
    WP *temp = head;
    while (temp != NULL) {
        if (temp->NO == no) {
            return temp;
        }
        temp = temp->next;
    }
    return NULL;
}

void display_wp() {
    WP *temp = head;
    if (temp == NULL) {
        printf("No watchpoints set.\n");
        return;
    }
    printf("Watchpoints:\n");
    printf("NO\tExpression\tValue\n");
    while (temp != NULL) {
        printf("%d\t%s\t%u\n", temp->NO, temp->expr, temp->value);
        temp = temp->next;
    }
}