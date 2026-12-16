#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#include "../CPU/spim.h"
#include "../CPU/reg.h"
#include "../CPU/mem.h"
#include "../CPU/inst.h"
#include "../CPU/string-stream.h"
#include "../CPU/spim-utils.h"
#include "../CPU/sym-tbl.h"
#include "../CPU/version.h"

#include "temu_adapter.h"
#include "temu_gui.h"

// 界面直接读取的全局状态

reg_word R[R_LENGTH];
reg_word HI, LO;
mem_addr PC, nPC;
reg_word CCR[4][32], CPR[4][32];

char *int_reg_names[] = {
    "zero", "at", "v0", "v1", "a0", "a1", "a2", "a3",
    "t0", "t1", "t2", "t3", "t4", "t5", "t6", "t7",
    "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7",
    "t8", "t9", "k0", "k1", "gp", "sp", "fp", "ra"
};

static double fpr_storage[FPR_LENGTH];
double *FPR = fpr_storage;
float *FGR = (float *) fpr_storage;
int *FWR = (int *) fpr_storage;

instruction **text_seg = NULL;
bool text_modified = false;
mem_addr text_top = TEXT_BOT;

mem_word *data_seg = NULL;
short *data_seg_h = NULL;
BYTE_TYPE *data_seg_b = NULL;
bool data_modified = false;
mem_addr data_top = DATA_BOT;
mem_addr gp_midpoint = DATA_BOT;

mem_word *stack_seg = NULL;
short *stack_seg_h = NULL;
BYTE_TYPE *stack_seg_b = NULL;
mem_addr stack_bot = STACK_TOP;

instruction **k_text_seg = NULL;
mem_addr k_text_top = 0;

mem_word *k_data_seg = NULL;
short *k_data_seg_h = NULL;
BYTE_TYPE *k_data_seg_b = NULL;
mem_addr k_data_top = 0;

bool force_break = false;
bool parser_error_occurred = false;
int exception_occurred = 0;

int initial_text_size = 256 * K;
int initial_data_size = 256 * K;
mem_addr initial_data_limit = 1024 * K;
int initial_stack_size = 64 * K;
mem_addr initial_stack_limit = 256 * K;
int initial_k_text_size = 64 * K;
int initial_k_data_size = 64 * K;
mem_addr initial_k_data_limit = 1024 * K;

// 字符串流

void ss_init(str_stream *ss)
{
    ss->str = NULL;
    ss->index = 0;
    ss->size = 0;
}

void ss_clear(str_stream *ss)
{
    if (ss->str != NULL) {
        free(ss->str);
    }
    ss->str = NULL;
    ss->index = 0;
    ss->size = 0;
}

void ss_erase(str_stream *ss, int n)
{
    if (n > ss->index) {
        n = ss->index;
    }
    ss->index -= n;
    if (ss->str != NULL) {
        ss->str[ss->index] = '\0';
    }
}

int ss_length(str_stream *ss)
{
    return ss->index;
}

char *ss_to_string(str_stream *ss)
{
    if (ss->str == NULL) {
        ss->str = (char *) malloc(1);
        if (ss->str == NULL) {
            return (char *) "";
        }
        ss->str[0] = '\0';
        ss->size = 1;
    }
    return ss->str;
}

static void ss_reserve(str_stream *ss, int need)
{
    if (ss->index + need + 1 <= ss->size) {
        return;
    }
    int newSize = (ss->size == 0) ? 256 : ss->size * 2;
    while (ss->index + need + 1 > newSize) {
        newSize *= 2;
    }
    char *p = (char *) realloc(ss->str, (size_t) newSize);
    if (p == NULL) {
        return;
    }
    ss->str = p;
    ss->size = newSize;
}

void ss_printf(str_stream *ss, char *fmt, ...)
{
    char buf[1024];
    va_list args;
    int n;

    va_start(args, fmt);
    n = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    if (n < 0) {
        return;
    }
    if (n >= (int) sizeof(buf)) {
        n = (int) sizeof(buf) - 1;
    }
    ss_reserve(ss, n);
    if (ss->str == NULL) {
        return;
    }
    memcpy(ss->str + ss->index, buf, (size_t) n);
    ss->index += n;
    ss->str[ss->index] = '\0';
}

// 存储器

mem_word read_mem_word(mem_addr addr)
{
    return (mem_word) temu_adapter_read_mem(addr, 4);
}

reg_word read_mem_byte(mem_addr addr)
{
    return (reg_word) temu_adapter_read_mem(addr, 1);
}

instruction *read_mem_inst(mem_addr addr)
{
    static instruction inst;
    inst.word = (int32) temu_adapter_read_mem(addr, 4);
    return &inst;
}

void set_mem_word(mem_addr addr, reg_word value)
{
    temu_adapter_write_mem(addr, 4, (uint32) value);
    data_modified = true;
}

void set_mem_byte(mem_addr addr, reg_word value)
{
    temu_adapter_write_mem(addr, 1, (uint32) value);
    data_modified = true;
}

void set_mem_half(mem_addr addr, reg_word value)
{
    temu_adapter_write_mem(addr, 2, (uint32) value);
    data_modified = true;
}

void set_mem_inst(mem_addr addr, instruction *inst)
{
    temu_adapter_write_mem(addr, 4, (uint32) inst->word);
    text_modified = true;
}

// 反汇编，只覆盖 TEMU 支持的指令

static const char *reg_name(uint32 r)
{
    if (r < R_LENGTH) {
        return int_reg_names[r];
    }
    return "?";
}

static void disassemble(uint32 word, char *out, int outSize)
{
    uint32 opcode = (word >> 26) & 0x3F;
    uint32 rs = (word >> 21) & 0x1F;
    uint32 rt = (word >> 16) & 0x1F;
    uint32 rd = (word >> 11) & 0x1F;
    uint32 shamt = (word >> 6) & 0x1F;
    uint32 func = word & 0x3F;
    int32 simm = (int32) (int16_t) (word & 0xFFFF);

    switch (opcode) {
    case 0x00:  // R-type
        switch (func) {
        case 0x00:
            snprintf(out, (size_t) outSize, "sll   $%s, $%s, 0x%x",
                     reg_name(rd), reg_name(rt), shamt);
            return;
        case 0x07:
            snprintf(out, (size_t) outSize, "srav  $%s, $%s, $%s",
                     reg_name(rd), reg_name(rt), reg_name(rs));
            return;
        case 0x09:
            snprintf(out, (size_t) outSize, "jalr  $%s, $%s",
                     reg_name(rd), reg_name(rs));
            return;
        case 0x21:
            snprintf(out, (size_t) outSize, "addu  $%s, $%s, $%s",
                     reg_name(rd), reg_name(rs), reg_name(rt));
            return;
        case 0x24:
            snprintf(out, (size_t) outSize, "and   $%s, $%s, $%s",
                     reg_name(rd), reg_name(rs), reg_name(rt));
            return;
        case 0x25:
            snprintf(out, (size_t) outSize, "or    $%s, $%s, $%s",
                     reg_name(rd), reg_name(rs), reg_name(rt));
            return;
        case 0x26:
            snprintf(out, (size_t) outSize, "xor   $%s, $%s, $%s",
                     reg_name(rd), reg_name(rs), reg_name(rt));
            return;
        default:
            break;
        }
        break;
    case 0x04:
        snprintf(out, (size_t) outSize, "beq   $%s, $%s, %d",
                 reg_name(rs), reg_name(rt), simm);
        return;
    case 0x05:
        snprintf(out, (size_t) outSize, "bne   $%s, $%s, %d",
                 reg_name(rs), reg_name(rt), simm);
        return;
    case 0x08:
        snprintf(out, (size_t) outSize, "addi  $%s, $%s, %d",
                 reg_name(rt), reg_name(rs), simm);
        return;
    case 0x09:
        snprintf(out, (size_t) outSize, "addiu $%s, $%s, %d",
                 reg_name(rt), reg_name(rs), simm);
        return;
    case 0x0C:
        snprintf(out, (size_t) outSize, "andi  $%s, $%s, 0x%04x",
                 reg_name(rt), reg_name(rs), word & 0xFFFF);
        return;
    case 0x0D:
        snprintf(out, (size_t) outSize, "ori   $%s, $%s, 0x%04x",
                 reg_name(rt), reg_name(rs), word & 0xFFFF);
        return;
    case 0x0F:
        snprintf(out, (size_t) outSize, "lui   $%s, 0x%04x",
                 reg_name(rt), word & 0xFFFF);
        return;
    case 0x20:
        snprintf(out, (size_t) outSize, "lb    $%s, %d($%s)",
                 reg_name(rt), simm, reg_name(rs));
        return;
    case 0x23:
        snprintf(out, (size_t) outSize, "lw    $%s, %d($%s)",
                 reg_name(rt), simm, reg_name(rs));
        return;
    case 0x28:
        snprintf(out, (size_t) outSize, "sb    $%s, %d($%s)",
                 reg_name(rt), simm, reg_name(rs));
        return;
    case 0x2B:
        snprintf(out, (size_t) outSize, "sw    $%s, %d($%s)",
                 reg_name(rt), simm, reg_name(rs));
        return;
    case 0x12:
        snprintf(out, (size_t) outSize, "temu_trap");
        return;
    default:
        break;
    }
    snprintf(out, (size_t) outSize, "<invalid opcode 0x%08x>", word);
}

// 文本段窗口按固定偏移解析：[0x地址]\t0x编码  反汇编
void format_an_inst(str_stream *ss, instruction *inst, mem_addr addr)
{
    char dis[256];
    uint32 word = (inst == NULL) ? 0 : (uint32) inst->word;

    ss_printf(ss, "[0x%08x]\t0x%08x  ", addr, word);
    disassemble(word, dis, (int) sizeof(dis));
    ss_printf(ss, "%s", dis);
}

void free_inst(instruction *inst)
{
    (void) inst;
}

// 与 TEMU 同步

static void sync_from_temu(void)
{
    int i;

    for (i = 0; i < R_LENGTH; i++) {
        R[i] = (reg_word) temu_adapter_get_gpr(i);
    }
    HI = (reg_word) temu_adapter_get_hi();
    LO = (reg_word) temu_adapter_get_lo();
    PC = (mem_addr) temu_adapter_get_pc();
    nPC = PC;
    data_modified = true;
}

// 初始化与装载

void initialize_world(char *exception_file_names, bool print_message)
{
    long instSize, dataSize;

    (void) exception_file_names;
    (void) print_message;

    temu_adapter_init();

    instSize = temu_adapter_file_size("inst.bin");
    dataSize = temu_adapter_file_size("data.bin");

    if (instSize < 0) {
        write_output(message_out,
                     "TEMU: cannot open 'inst.bin' (build the test program first: "
                     "cd mips_sc && make), memory left empty\n");
        initialize_registers();
        text_top = TEXT_BOT;
        data_top = DATA_BOT;
        text_modified = true;
        data_modified = true;
        return;
    }

    temu_adapter_clear_registers();
    temu_adapter_load_images();
    sync_from_temu();

    text_top = TEXT_BOT + (mem_addr) ROUND_UP((int) instSize, BYTES_PER_WORD);
    data_top = DATA_BOT + (mem_addr) ROUND_UP((int) (dataSize > 256 ? dataSize : 256),
                                              BYTES_PER_WORD);
    k_text_top = 0;
    k_data_top = 0;
    stack_bot = STACK_TOP;

    text_modified = true;
    data_modified = true;
    force_break = false;
}

void initialize_registers(void)
{
    int i;

    for (i = 0; i < R_LENGTH; i++) {
        R[i] = 0;
    }
    HI = LO = 0;
    PC = nPC = 0;
    memset(CPR, 0, sizeof(CPR));
    memset(CCR, 0, sizeof(CCR));
    memset(fpr_storage, 0, sizeof(fpr_storage));
    temu_adapter_clear_registers();
}

void initialize_stack(const char *command_line)
{
    // TEMU 没有栈段
    (void) command_line;
}

mem_addr starting_address(void)
{
    return TEXT_BOT;
}

void write_startup_message(void)
{
    write_output(message_out, "TEMU / QtSpim graphical front-end\n");
    write_output(message_out, "MiniMIPS32_Lite instruction set simulator (TEMU core)\n");
    write_output(message_out, "Program entry point: 0x%08x, .text 0x%08x-0x%08x, "
                              ".data 0x%08x-0x%08x\n",
                 (uint32) starting_address(), (uint32) TEXT_BOT,
                 (uint32) (text_top > TEXT_BOT ? text_top - 1 : text_top),
                 (uint32) DATA_BOT,
                 (uint32) (data_top > DATA_BOT ? data_top - 1 : data_top));
}

// TEMU 没有汇编器，File->Load 直接重新装载镜像
bool read_assembly_file(char *name)
{
    write_output(message_out,
                 "TEMU: source files are not assembled by this front-end; "
                 "loading inst.bin / data.bin instead (requested: %s)\n",
                 (name == NULL) ? "" : name);
    initialize_world(NULL, false);
    write_startup_message();
    return true;
}

// 监视点，对应控制台 w / d / info w

#define MAX_WATCHPOINTS 32

typedef struct {
    int used;
    int no;
    char expr[128];
    uint32 value;
} Watchpoint;

static Watchpoint watchpoints[MAX_WATCHPOINTS];
static int next_watchpoint_no = 1;
static int watchpoint_hit = 0;

static int watchpoint_count(void)
{
    int i, n = 0;
    for (i = 0; i < MAX_WATCHPOINTS; i++) {
        if (watchpoints[i].used) {
            n++;
        }
    }
    return n;
}

// 值有变化则提示并返回 1
static int check_watchpoints(void)
{
    int i, hit = 0;

    for (i = 0; i < MAX_WATCHPOINTS; i++) {
        uint32 v;
        if (!watchpoints[i].used) {
            continue;
        }
        if (!temu_adapter_eval_expr(watchpoints[i].expr, &v)) {
            continue;
        }
        if (v != watchpoints[i].value) {
            watchpoints[i].value = v;
            write_output(message_out, "Hint watchpoint %d at address 0x%08x (value = %u / 0x%08x)",
                         watchpoints[i].no, (uint32) PC, v, v);
            hit = 1;
        }
    }
    return hit;
}

int temu_spim_watchpoint_hit(void)
{
    int hit = watchpoint_hit;
    watchpoint_hit = 0;
    return hit;
}

void temu_spim_set_watchpoint(const char *expr_str)
{
    uint32 value;
    int i, slot = -1;

    if (expr_str == NULL || *expr_str == '\0') {
        write_output(message_out, "Usage: w <expression>");
        return;
    }
    if (!temu_adapter_eval_expr(expr_str, &value)) {
        write_output(message_out, "Wrong expression: %s", expr_str);
        return;
    }
    for (i = 0; i < MAX_WATCHPOINTS; i++) {
        if (!watchpoints[i].used) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        write_output(message_out, "No free watchpoint available");
        return;
    }
    watchpoints[slot].used = 1;
    watchpoints[slot].no = next_watchpoint_no++;
    snprintf(watchpoints[slot].expr, sizeof(watchpoints[slot].expr), "%s", expr_str);
    watchpoints[slot].value = value;
    write_output(message_out, "Watchpoint %d: %s = %u (0x%08x)",
                 watchpoints[slot].no, watchpoints[slot].expr, value, value);
}

void temu_spim_delete_watchpoint(int no)
{
    int i;

    for (i = 0; i < MAX_WATCHPOINTS; i++) {
        if (watchpoints[i].used && watchpoints[i].no == no) {
            watchpoints[i].used = 0;
            write_output(message_out, "Watchpoint %d deleted", no);
            return;
        }
    }
    write_output(message_out, "No watchpoint with number %d", no);
}

/* 供左侧 Watchpoints 面板（对应控制台 info w）显示：把监视点表格式化成纯文本 */
int temu_spim_watchpoints_snapshot(char *buf, int bufsz)
{
    int i, pos = 0, count = 0;

    if (buf == NULL || bufsz <= 0) {
        return 0;
    }
    buf[0] = '\0';

    for (i = 0; i < MAX_WATCHPOINTS; i++) {
        if (watchpoints[i].used) {
            count++;
        }
    }
    if (count == 0) {
        snprintf(buf, (size_t) bufsz, "No watchpoints set.\n");
        return 0;
    }

    pos += snprintf(buf + pos, (size_t) (bufsz - pos), "%-3s %-26s %s\n",
                    "No", "Expression", "Value");
    for (i = 0; i < MAX_WATCHPOINTS && pos < bufsz - 1; i++) {
        if (!watchpoints[i].used) {
            continue;
        }
        pos += snprintf(buf + pos, (size_t) (bufsz - pos), "%-3d %-26s %u (0x%08x)\n",
                        watchpoints[i].no, watchpoints[i].expr,
                        watchpoints[i].value, watchpoints[i].value);
        if (pos >= bufsz) {
            pos = bufsz - 1;
            break;
        }
    }
    return count;
}

// 执行

bool run_program(mem_addr pc, int steps, bool display, bool cont_bkpt,
                 bool *continuable)
{
    (void) display;
    (void) cont_bkpt;

    if (continuable != NULL) {
        *continuable = true;
    }

    if (temu_adapter_is_end()) {
        // trap 之后再次运行：重新装载，忽略界面传来的旧 PC
        initialize_world(NULL, false);
        pc = PC;
    }

    if (pc != 0 && pc != PC) {
        temu_adapter_set_pc((uint32) pc);
        PC = pc;
        nPC = pc;
    }

    while (steps > 0) {
        int chunk;

        if (force_break) {
            return false;
        }
        if (temu_adapter_is_end()) {
            if (continuable != NULL) {
                *continuable = false;
            }
            return false;
        }

        if (watchpoint_count() > 0) {
            // 有监视点时逐条执行，与控制台一致
            temu_adapter_run(1);
            sync_from_temu();
            steps -= 1;
            if (check_watchpoints()) {
                watchpoint_hit = 1;
                return false;
            }
        } else {
            chunk = (steps >= 64) ? 64 : steps;
            temu_adapter_run((uint32) chunk);
            sync_from_temu();
            steps -= chunk;
        }
    }

    if (temu_adapter_is_end() && continuable != NULL) {
        *continuable = false;
    }
    return false;
}

// 断点/符号暂不实现

void add_breakpoint(mem_addr addr)
{
    write_output(message_out,
                 "TEMU: breakpoints are not supported yet (0x%08x ignored)\n",
                 (uint32) addr);
}

void delete_breakpoint(mem_addr addr)
{
    (void) addr;
}

void list_breakpoints(void)
{
    write_output(message_out, "TEMU: breakpoints are not supported yet\n");
}

bool inst_is_breakpoint(mem_addr addr)
{
    (void) addr;
    return false;
}

void print_symbols(void)
{
    write_output(message_out, "TEMU: symbol table is not supported\n");
}

mem_addr find_symbol_address(char *symbol)
{
    (void) symbol;
    return 0;
}

// 界面直接调用的辅助函数

void temu_spim_set_gpr(int index, int value)
{
    if (index < 0 || index >= R_LENGTH) {
        return;
    }
    R[index] = value;
    temu_adapter_set_gpr(index, (uint32) value);
}

void temu_spim_set_reg_hi(int value)
{
    HI = value;
}

void temu_spim_set_reg_lo(int value)
{
    LO = value;
}

// 控制台命令 p / x / help

int temu_spim_eval_expr(const char *expr_str, int *ok)
{
    uint32 value;
    int success = temu_adapter_eval_expr(expr_str, &value);

    if (ok != NULL) {
        *ok = success;
    }
    return (int) value;
}

void temu_spim_eval_print(const char *expr_str)
{
    uint32 value;

    if (expr_str == NULL || *expr_str == '\0') {
        write_output(message_out, "Usage: p <expression>");
        return;
    }
    if (!temu_adapter_eval_expr(expr_str, &value)) {
        write_output(message_out, "Failed to evaluate expression: %s", expr_str);
        return;
    }
    write_output(message_out, "%u (0x%x)", value, value);
}

void temu_spim_examine_memory(int n, const char *addr_expr)
{
    uint32 addr, word;
    char line[256];
    int i, pos = 0;

    if (n <= 0) {
        return;
    }
    if (addr_expr == NULL || *addr_expr == '\0') {
        addr_expr = "0";
    }
    if (!temu_adapter_eval_expr(addr_expr, &addr)) {
        write_output(message_out, "Wrong expression: %s", addr_expr);
        return;
    }
    for (i = 0; i < n; i++) {
        if (i % 4 == 0) {
            pos += snprintf(line + pos, sizeof(line) - (size_t) pos,
                            "0x%08x: ", addr + (uint32) i * 4);
        }
        word = (uint32) read_mem_word(addr + (uint32) i * 4);
        pos += snprintf(line + pos, sizeof(line) - (size_t) pos,
                        "0x%08x ", word);
        if (i % 4 == 3 || i == n - 1) {
            line[pos] = '\0';
            write_output(message_out, "%s", line);
            pos = 0;
        }
    }
}

void temu_spim_help(void)
{
    write_output(message_out, "TEMU console commands <-> GUI:");
    write_output(message_out, "  c          : Simulator -> Run (F5)");
    write_output(message_out, "  q          : File -> Exit");
    write_output(message_out, "  si [N]     : Simulator -> Single Step (F10) / TEMU Commands -> si N");
    write_output(message_out, "  p EXPR     : TEMU Commands -> p  (Print expression)");
    write_output(message_out, "  x N EXPR   : TEMU Commands -> x  (Examine memory); Data Segment window");
    write_output(message_out, "  w EXPR     : TEMU Commands -> w  (Set watchpoint)");
    write_output(message_out, "  d N        : TEMU Commands -> d  (Delete watchpoint)");
    write_output(message_out, "  info r     : Registers window (Int Regs)");
    write_output(message_out, "  info w     : TEMU Commands -> info w  (Show watchpoints)");
    write_output(message_out, "  help       : TEMU Commands -> help");
    write_output(message_out, "EXPR: 0x... numbers, $at..$ra, $pc, $hi, $lo, *addr (memory), + - * / == != ! && || ( )");
}
