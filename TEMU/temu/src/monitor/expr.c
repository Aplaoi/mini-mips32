#include "cpu/reg.h"
#include "memory/memory.h"
#include "temu.h"

/* We use the POSIX regex functions to process regular expressions.
 * Type 'man regex' for more information about POSIX regex functions.
 */
#include <regex.h>
#include <stdint.h>
#include <stdio.h>
#include <sys/types.h>

#define RED "\033[31m"
#define RESET "\033[0m"

enum {
    NOTYPE = 0,
    EQ = 1,
    NUM = 2,
    LEFT_BRACKET = 3,
    RIGHT_BRACKET = 4,
    AND = 5,
    OR = 6,
    NEQ = 7,
    NEG = 8,
    NOT = 9,
    REG = 10, // 寄存器
    REF = 11  // 变量引用

    /* TODO: Add more token types */

};

static struct rule {
    char *regex;
    int token_type;
} rules[] = {

    /* TODO: Add more rules.
     * Pay attention to the precedence level of different rules.
     */

    {" +", NOTYPE}, // spaces
    {"\\+", '+'},   // plus

    {"\\-", '-'},            // minus
    {"\\*", '*'},            // multiply
    {"/", '/'},              // divide
    {"==", EQ},              // equal
    {"0x[0-9a-fA-F]+", NUM}, // 十六进制
    {"[0-9]+", NUM},         // 十进制
    {"\\(", LEFT_BRACKET},
    {"\\)", RIGHT_BRACKET},
    {"\\!=", NEQ},
    {"&&", AND},
    {"\\|\\|", OR},
    {"\\!", NOT},
    {"\\$a[t0123]", REG},
    {"\\$v[01]", REG},
    {"\\$t[0123456789]", REG},
    {"\\$s[01234567]", REG},
    {"\\$k[01]", REG},
    {"\\$gp", REG},
    {"\\$sp", REG},
    {"\\$fp", REG},
    {"\\$ra", REG},
    {"\\$pc", REG},
    {"\\$hi", REG},
    {"\\$lo", REG},
    {"\\$zero", REG},

};

#define NR_REGEX (sizeof(rules) / sizeof(rules[0]))

static regex_t re[NR_REGEX];

/* Rules are used for many times.
 * Therefore we compile them only once before any usage.
 */
void init_regex() {
    int i;
    char error_msg[128];
    int ret;

    for (i = 0; i < NR_REGEX; i++) {
        ret = regcomp(&re[i], rules[i].regex, REG_EXTENDED);
        if (ret != 0) {
            regerror(ret, &re[i], error_msg, 128);
            Assert(ret == 0, "regex compilation failed: %s\n%s", error_msg,
                   rules[i].regex);
        }
    }
}

typedef struct token {
    int type;
    char str[32];
} Token;

Token tokens[32];
int nr_token;

static bool make_token(char *e) {
    int position = 0;
    int i;
    regmatch_t pmatch;

    nr_token = 0;

    while (e[position] != '\0') {
        /* Try all rules one by one. */
        for (i = 0; i < NR_REGEX; i++) {
            if (regexec(&re[i], e + position, 1, &pmatch, 0) == 0 &&
                pmatch.rm_so == 0) {
                char *substr_start = e + position;
                int substr_len = pmatch.rm_eo;

                // Log("match rules[%d] = \"%s\" at position %d with len %d:
                // %.*s", i,
                //     rules[i].regex, position, substr_len, substr_len,
                //     substr_start);
                position += substr_len;

                /* TODO: Now a new token is recognized with rules[i]. Add codes
                 * to record the token in the array `tokens'. For certain types
                 * of tokens, some extra actions should be performed.
                 */
                Assert(nr_token < 32, "too many tokens");
                if (rules[i].token_type == NOTYPE) {
                    continue;
                }
                switch (rules[i].token_type) {
                case '-':
                    if (nr_token == 0 ||
                        (tokens[nr_token - 1].type != NUM &&
                         tokens[nr_token - 1].type != RIGHT_BRACKET &&
                         tokens[nr_token - 1].type != REG)) {
                        tokens[nr_token].type = NEG;
                    } else {
                        tokens[nr_token].type = '-';
                    }
                    break;
                case '*':
                    if (nr_token == 0 ||
                        (tokens[nr_token - 1].type != NUM &&
                         tokens[nr_token - 1].type != RIGHT_BRACKET &&
                         tokens[nr_token - 1].type != REG)) {
                        tokens[nr_token].type = REF;
                    } else {
                        tokens[nr_token].type = '*';
                    }
                    break;
                case NUM:
                    tokens[nr_token].type = NUM;
                    Assert(substr_len < 31, "number is too long");
                    if (tokens[nr_token - 1].type == NEG) {
                        tokens[nr_token].str[0] = '-';
                        strncpy(tokens[nr_token].str + 1, substr_start,
                                substr_len);
                        tokens[nr_token].str[substr_len + 1] = '\0';
                        tokens[nr_token - 1].type = NOTYPE;
                    } else {
                        strncpy(tokens[nr_token].str, substr_start, substr_len);
                        tokens[nr_token].str[substr_len] = '\0';
                    }
                    break;
                case REG:
                    tokens[nr_token].type = REG;
                    char *reg_name = substr_start + 1;
                    strncpy(tokens[nr_token].str, reg_name, substr_len - 1);
                    tokens[nr_token].str[substr_len - 1] = '\0';
                    break;
                default:
                    tokens[nr_token].type = rules[i].token_type;
                    break;
                }
                nr_token += 1;
                break;
            }
        }

        if (i == NR_REGEX) {
            printf("no match at position %d\n%s\n%*.s^\n", position, e,
                   position, "");
            return false;
        }
    }
    return true;
}

uint32_t get_reg_val(char *reg_name, bool *success) {
    if (strcmp(reg_name, "at") == 0) {
        return cpu.at;
    } else if (strcmp(reg_name, "v0") == 0) {
        return cpu.v0;
    } else if (strcmp(reg_name, "v1") == 0) {
        return cpu.v1;
    } else if (strcmp(reg_name, "a0") == 0) {
        return cpu.a0;
    } else if (strcmp(reg_name, "a1") == 0) {
        return cpu.a1;
    } else if (strcmp(reg_name, "a2") == 0) {
        return cpu.a2;
    } else if (strcmp(reg_name, "a3") == 0) {
        return cpu.a3;
    } else if (strcmp(reg_name, "t0") == 0) {
        return cpu.t0;
    } else if (strcmp(reg_name, "t1") == 0) {
        return cpu.t1;
    } else if (strcmp(reg_name, "t2") == 0) {
        return cpu.t2;
    } else if (strcmp(reg_name, "t3") == 0) {
        return cpu.t3;
    } else if (strcmp(reg_name, "t4") == 0) {
        return cpu.t4;
    } else if (strcmp(reg_name, "t5") == 0) {
        return cpu.t5;
    } else if (strcmp(reg_name, "t6") == 0) {
        return cpu.t6;
    } else if (strcmp(reg_name, "t7") == 0) {
        return cpu.t7;
    } else if (strcmp(reg_name, "s0") == 0) {
        return cpu.s0;
    } else if (strcmp(reg_name, "s1") == 0) {
        return cpu.s1;
    } else if (strcmp(reg_name, "s2") == 0) {
        return cpu.s2;
    } else if (strcmp(reg_name, "s3") == 0) {
        return cpu.s3;
    } else if (strcmp(reg_name, "s4") == 0) {
        return cpu.s4;
    } else if (strcmp(reg_name, "s5") == 0) {
        return cpu.s5;
    } else if (strcmp(reg_name, "s6") == 0) {
        return cpu.s6;
    } else if (strcmp(reg_name, "s7") == 0) {
        return cpu.s7;
    } else if (strcmp(reg_name, "t8") == 0) {
        return cpu.t8;
    } else if (strcmp(reg_name, "t9") == 0) {
        return cpu.t9;
    } else if (strcmp(reg_name, "k0") == 0) {
        return cpu.k1;
    } else if (strcmp(reg_name, "k1") == 0) {
        return cpu.k2;
    } else if (strcmp(reg_name, "gp") == 0) {
        return cpu.gp;
    } else if (strcmp(reg_name, "sp") == 0) {
        return cpu.sp;
    } else if (strcmp(reg_name, "fp") == 0) {
        return cpu.fp;
    } else if (strcmp(reg_name, "ra") == 0) {
        return cpu.ra;
    } else if (strcmp(reg_name, "pc") == 0) {
        return cpu.pc;
    } else if (strcmp(reg_name, "hi") == 0) {
        return cpu.hi;
    } else if (strcmp(reg_name, "lo") == 0) {
        return cpu.lo;
    } else if (strcmp(reg_name, "zero") == 0) {
        return cpu.zero;
    } else {
        *success = false;
        printf(RED "Wrong register name: [%s]" RESET "\n", reg_name);
        return 0;
    }
}

static bool check_bracket(int p, int q) {
    if (tokens[p].type != LEFT_BRACKET || tokens[q].type != RIGHT_BRACKET) {
        return false;
    }
    int count = 0;
    int i;
    for (i = p + 1; i < q; i++) {
        if (tokens[i].type == LEFT_BRACKET) {
            count++;
        } else if (tokens[i].type == RIGHT_BRACKET) {
            count--;
            if (count < 0) {
                return false;
            }
        }
    }
    return count == 0;
}

uint32_t eval(int p, int q, bool *success) {
    if (p > q) {
        *success = false;
        printf(RED "Bad expression" RESET "\n");
        return 0;
    } else if (p == q) {
        if (tokens[p].type == NUM) {
            uint32_t num;
            sscanf(tokens[p].str, "%i", &num);
            return num;
        } else if (tokens[p].type == REG) {
            return get_reg_val(tokens[p].str, success);
        } else {
            *success = false;
            printf(RED "lack number" RESET "\n");
            return 0;
        }
    } else if (check_bracket(p, q) == true) {
        return eval(p + 1, q - 1, success);
    } else {
        if (tokens[p].type == NOTYPE) {
            return eval(p + 1, q, success);
        }
        if (tokens[q].type == NOTYPE) {
            return eval(p, q - 1, success);
        }
        if (tokens[p].type == NOT) {
            return !eval(p + 1, q, success);
        }
        if (tokens[p].type == REF) {
            return mem_read(eval(p + 1, q, success), 4);
        }
        int pos = -1;
        int type = -1;
        int bracket_count = 0;
        int i;
        int level = 999;
        for (i = p; i <= q; i++) {
            if (tokens[i].type == LEFT_BRACKET) {
                bracket_count++;
            } else if (tokens[i].type == RIGHT_BRACKET) {
                bracket_count--;
            }
            if (bracket_count == 0) {
                // priority：||(0) < &&(1) < == !=(2) < + -(3) < * /(4) < !(5)
                if (tokens[i].type == OR) {
                    pos = i;
                    level = 0;
                    type = tokens[i].type;
                } else if (tokens[i].type == AND) {
                    if (level >= 1) {
                        pos = i;
                        level = 1;
                        type = tokens[i].type;
                    }
                } else if (tokens[i].type == EQ || tokens[i].type == NEQ) {
                    if (level >= 2) {
                        pos = i;
                        level = 2;
                        type = tokens[i].type;
                    }
                } else if (tokens[i].type == '+' || tokens[i].type == '-') {
                    if (level >= 3) {
                        pos = i;
                        level = 3;
                        type = tokens[i].type;
                    }
                } else if (tokens[i].type == '*' || tokens[i].type == '/') {
                    if (level >= 4) {
                        pos = i;
                        level = 4;
                        type = tokens[i].type;
                    }
                }
            }
        }
        if (pos == -1) {
            *success = false;
            Log("Lack operator at p=%d, q=%d\n", p, q);
            return 0;
        }
        uint32_t val1 = eval(p, pos - 1, success);
        uint32_t val2 = eval(pos + 1, q, success);

        switch (type) {
        case '+':
            return val1 + val2;
        case '-':
            return val1 - val2;
        case '*':
            return val1 * val2;
        case '/':
            if (val2 == 0) {
                *success = false;
                printf("division by zero\n");
                return 0;
            }
            return val1 / val2;
        case EQ:
            return val1 == val2;
        case NEQ:
            return val1 != val2;
        case AND:
            return val1 && val2;
        case OR:
            return val1 || val2;
        default:
            *success = false;
            printf("Unknown type %d\n", type);
            return 0;
        }
    }
}

uint32_t expr(char *e, bool *success) {
    if (!make_token(e)) {
        *success = false;
        return 0;
    }

    int p = 0, q = nr_token - 1;
    // int i = 0;
    // printf("\n");
    // for (; i <= q; i++) {
    //   Log("tokens[%d]: type=%d, str=%s", i, tokens[i].type, tokens[i].str);
    // }
    // printf("\n");
    return eval(p, q, success);
}
