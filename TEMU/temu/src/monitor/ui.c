#include <readline/history.h>
#include <readline/readline.h>
#include <stdlib.h>

#include "expr.h"
#include "monitor.h"
#include "temu.h"
#include "watchpoint.h"

void cpu_exec(uint32_t);

void display_reg();

/* We use the `readline' library to provide more flexibility to read from stdin.
 */
char *rl_gets() {
    static char *line_read = NULL;

    if (line_read) {
        free(line_read);
        line_read = NULL;
    }

    line_read = readline("(temu) ");

    if (line_read && *line_read) {
        add_history(line_read);
    }

    return line_read;
}

static int cmd_c(char *args) {
    cpu_exec(-1);
    return 0;
}

static int cmd_q(char *args) { return -1; }

static int cmd_help(char *args);

static int cmd_p(char *args);

static int cmd_si(char *args);

static int cmd_x(char *args);

static int cmd_w(char *args);

static int cmd_d(char *args);

static int cmd_info(char *args);

static struct {
    char *name;
    char *description;
    int (*handler)(char *);
} cmd_table[] = {
    {"help", "Display informations about all supported commands", cmd_help},
    {"c", "Continue the execution of the program", cmd_c},
    {"q", "Exit TEMU", cmd_q},

    /* TODO: Add more commands */
    {"p", "Print the value of a register or memory location", cmd_p},
    {
        "si",
        "Single step execution of the program for n instructions",
        cmd_si,
    },
    {"x", "Examine memory", cmd_x},
    {"w", "Set a watchpoint", cmd_w},
    {"d", "Delete a watchpoint", cmd_d},
    {"info", "Display information about registers or watchpoints", cmd_info},

};

#define NR_CMD (sizeof(cmd_table) / sizeof(cmd_table[0]))

static int cmd_help(char *args) {
    /* extract the first argument */
    char *arg = strtok(NULL, " ");
    int i;

    if (arg == NULL) {
        /* no argument given */
        for (i = 0; i < NR_CMD; i++) {
            printf("%s - %s\n", cmd_table[i].name, cmd_table[i].description);
        }
    } else {
        for (i = 0; i < NR_CMD; i++) {
            if (strcmp(arg, cmd_table[i].name) == 0) {
                printf("%s - %s\n", cmd_table[i].name,
                       cmd_table[i].description);
                return 0;
            }
        }
        printf("Unknown command '%s'\n", arg);
    }
    return 0;
}

static int cmd_p(char *args) {
    if (args == NULL) {
        printf("Usage: p <expression>\n");
        return 0;
    }

    bool success = true;
    uint32_t result = expr(args, &success);
    if (success) {
        printf("%u (0x%x)\n", result, result);
    } else {
        printf("Failed to evaluate expression: %s\n", args);
    }
    return 0;
}

static int cmd_si(char *args) {
    uint32_t n;
    if (args != NULL) {
        if (args <= 0)
            return -1;
        sscanf(args, "%u", &n);
        cpu_exec(n);
        return 0;
    } else {
        cpu_exec(1);
        return 0;
    }
}

static int cmd_x(char *args) {
    if (args == NULL) {
        printf("Usage: x <n> <expression>\n");
        return 0;
    }
    int n;
    char *arg1 = strtok(args, " ");
    if (arg1 == NULL) {
        printf("Usage: x <n> <expression>\n");
        return 0;
    }
    sscanf(arg1, "%d", &n);
    char *arg2 = strtok(NULL, "");
    if (arg2 == NULL) {
        printf("Usage: x <n> <expression>\n");
        return 0;
    }
    uint32_t addr;
    bool success = true;
    addr = expr(arg2, &success);
    if (!success) {
        printf("Failed to evaluate expression: %s\n", arg2);
        return 0;
    }
    int i = 0;
    while (i < n) {
        if (i % 4 == 0) {
            printf("0x%08x: ", addr + i * 4);
        }
        uint32_t data = mem_read(addr + i * 4, 4);
        printf("0x%08x ", data);
        if (i % 4 == 3 || i == n - 1) {
            printf("\n");
        }
        ++i;
    }
    return 0;
}

static int cmd_w(char *args) {
    if (args == NULL) {
        printf("Usage: w <expression>\n");
        return 0;
    }
    bool success = true;
    uint32_t result = expr(args, &success);
    if (!success) {
        printf("Failed to evaluate expression: %s\n", args);
        return 0;
    }
    WP *wp = new_wp();
    if (wp == NULL) {
        printf("No free watchpoint available\n");
        return 0;
    }
    wp->expr = strdup(args);
    wp->value = result;
    printf("Watchpoint %d: %s = %u\n", wp->NO, wp->expr, wp->value);
    return 0;
}

static int cmd_d(char *args) {
    if (args == NULL) {
        printf("Usage: d <watchpoint number>\n");
        return 0;
    }
    int no;
    sscanf(args, "%d", &no);

    WP *wp = get_wp(no);
    if (wp == NULL) {
        printf("No watchpoint with number %d\n", no);
        return 0;
    }
    free_wp(wp);
    return 0;
}

static int cmd_info(char *args) {
    if (args == NULL) {
        printf("Usage: info <r|w>\n");
        return 0;
    }
    if (strcmp(args, "r") == 0) {
        display_reg();
    } else if (strcmp(args, "w") == 0) {
        display_wp();
    } else {
        printf("Unknown argument '%s'. Use 'r' for registers or 'w' for "
               "watchpoints.\n",
               args);
    }
    return 0;
}

void ui_mainloop() {
    while (1) {
        char *str = rl_gets();
        char *str_end = str + strlen(str);

        /* extract the first token as the command */
        char *cmd = strtok(str, " ");
        if (cmd == NULL) {
            continue;
        }

        /* treat the remaining string as the arguments,
         * which may need further parsing
         */
        char *args = cmd + strlen(cmd) + 1;
        if (args >= str_end) {
            args = NULL;
        }

        int i;
        for (i = 0; i < NR_CMD; i++) {
            if (strcmp(cmd, cmd_table[i].name) == 0) {
                if (cmd_table[i].handler(args) < 0) {
                    return;
                }
                break;
            }
        }

        if (i == NR_CMD) {
            printf("Unknown command '%s'\n", cmd);
        }
    }
}
