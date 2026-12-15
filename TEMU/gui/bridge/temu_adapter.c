/*
 * TEMU 内核适配层实现。
 *
 * 本文件是图形界面侧唯一包含 TEMU 头文件、直接访问 cpu / mem_read / cpu_exec
 * 的地方；其余界面与桥接代码只通过 temu_adapter.h 的纯 C 接口与内核交互。
 */

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>

#include "common.h"
#include "memory.h"
#include "reg.h"
#include "monitor.h"
#include "debug.h"

#include "temu_adapter.h"

/* 由 TEMU 内核提供 */
void restart(void);
void cpu_exec(volatile uint32_t n);

void temu_adapter_init(void)
{
    /* TEMU 的 Log()/Log_write() 在第一次写日志前要求 log_fp 有效 */
    if (log_fp == NULL) {
        log_fp = fopen("log.txt", "w");
    }
}

void temu_adapter_load_images(void)
{
    restart();
    /* 允许在 HIT GOOD TRAP 之后重新开始运行 */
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

/* 屏蔽 TEMU 在单步执行时输出到终端的调试信息，避免污染图形界面 */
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

/* 固定地址映射：虚拟地址最高位清 0 后访问物理内存。
 * 这样界面展示 0x8000xxxx/0x8001xxxx 的地址与控制台版本（取指时清高 3 位）
 * 以及镜像装载地址保持一致，且不需要修改 TEMU 内核。 */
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
