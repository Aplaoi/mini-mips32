// QtSpim 界面与 TEMU 内核之间的适配层

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#include "common.h"
#include "memory.h"
#include "reg.h"
#include "monitor.h"
#include "expr.h"
#include "debug.h"

#include "temu_adapter.h"

// 由 TEMU 内核提供
void restart(void);
void cpu_exec(volatile uint32_t n);
void init_regex(void);

void temu_adapter_init(void)
{
    static int inited = 0;

    if (inited) {
        return;
    }
    inited = 1;

    if (log_fp == NULL) {
        log_fp = fopen("log.txt", "w");
    }
    // 控制台在 init_monitor() 里做，界面没有 init_monitor
    init_regex();
}

void temu_adapter_load_images(void)
{
    restart();
    // 允许 trap 之后重新运行
    temu_state = STOP;
}

void temu_adapter_clear_registers(void)
{
    int i;
    for (i = 0; i < 32; i++) {
        cpu.gpr[i]._32 = 0;
    }
    cpu.hi = 0;
    cpu.lo = 0;
    cpu.pc = 0;
    temu_state = STOP;
}

int temu_adapter_is_end(void)
{
    return temu_state == END;
}

// 屏蔽 TEMU 打到终端的调试输出
static int quiet_exec_begin(void)
{
    int saved = dup(STDOUT_FILENO);
    int devnull = open("/dev/null", O_WRONLY);
    if (devnull >= 0) {
        dup2(devnull, STDOUT_FILENO);
        close(devnull);
    }
    return saved;
}

static void quiet_exec_end(int saved)
{
    fflush(stdout);
    if (saved >= 0) {
        dup2(saved, STDOUT_FILENO);
        close(saved);
    }
}

int temu_adapter_eval_expr(const char *expr_str, uint32_t *value)
{
    // expr() 只在失败时置 false，需先置 true
    bool ok = true;
    uint32_t v;
    int saved;

    if (expr_str == NULL || value == NULL) {
        return 0;
    }
    // expr() 失败时会往 stdout 打印，一并屏蔽
    saved = quiet_exec_begin();
    v = expr((char *) expr_str, &ok);
    quiet_exec_end(saved);

    *value = v;
    return ok ? 1 : 0;
}

void temu_adapter_run(uint32_t n)
{
    int saved;

    if (n == 0 || temu_state == END) {
        return;
    }
    saved = quiet_exec_begin();
    cpu_exec(n);
    quiet_exec_end(saved);
}

uint32_t temu_adapter_get_pc(void)
{
    return cpu.pc;
}

void temu_adapter_set_pc(uint32_t pc)
{
    cpu.pc = pc;
    if (temu_state == END) {
        temu_state = STOP;
    }
}

uint32_t temu_adapter_get_gpr(int index)
{
    if (index < 0 || index > 31) {
        return 0;
    }
    return cpu.gpr[index]._32;
}

void temu_adapter_set_gpr(int index, uint32_t value)
{
    if (index < 0 || index > 31) {
        return;
    }
    cpu.gpr[index]._32 = value;
}

uint32_t temu_adapter_get_hi(void)
{
    return cpu.hi;
}

uint32_t temu_adapter_get_lo(void)
{
    return cpu.lo;
}

// 虚拟地址最高位清 0 后访问物理内存
#define TEMU_VADDR_TO_PADDR(vaddr) ((uint32_t) (vaddr) & 0x7FFFFFFFu)

uint32_t temu_adapter_read_mem(uint32_t addr, int len)
{
    return mem_read(TEMU_VADDR_TO_PADDR(addr), (size_t) len);
}

void temu_adapter_write_mem(uint32_t addr, int len, uint32_t value)
{
    mem_write(TEMU_VADDR_TO_PADDR(addr), (size_t) len, value);
}

long temu_adapter_file_size(const char *path)
{
    struct stat st;
    if (path == NULL || stat(path, &st) != 0) {
        return -1;
    }
    return (long) st.st_size;
}
