#ifndef TEMU_ADAPTER_H
#define TEMU_ADAPTER_H

/*
 * TEMU 内核 <-> QtSpim 图形界面 之间的唯一适配层（纯 C 接口）。
 *
 * 设计目标：界面层 / 桥接层只依赖本文件的函数原型，不包含任何 TEMU 头文件，
 * 从而与 TEMU 内核保持低耦合；所有对 cpu / 存储器 / cpu_exec 的访问都集中
 * 在 temu_adapter.c 一个文件里。
 */

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* 初始化（打开 log.txt，避免调试输出宏写空指针） */
void temu_adapter_init(void);

/* 重新装载 inst.bin / data.bin（TEMU 的 restart），并把状态置为 STOP */
void temu_adapter_load_images(void);

/* 清空通用寄存器 / HI / LO / PC（界面的 "Clear Registers" 与 Reset 使用） */
void temu_adapter_clear_registers(void);

/* 是否已经遇到 HIT GOOD TRAP */
int temu_adapter_is_end(void);

/* 执行 n 条指令（内部调用 TEMU 的 cpu_exec，含 golden trace） */
void temu_adapter_run(uint32_t n);

uint32_t temu_adapter_get_pc(void);
void temu_adapter_set_pc(uint32_t pc);
uint32_t temu_adapter_get_gpr(int index);
void temu_adapter_set_gpr(int index, uint32_t value);
uint32_t temu_adapter_get_hi(void);
uint32_t temu_adapter_get_lo(void);

/* 访存（mem_read / mem_write，已包含固定地址映射） */
uint32_t temu_adapter_read_mem(uint32_t addr, int len);
void temu_adapter_write_mem(uint32_t addr, int len, uint32_t value);

/* 镜像文件大小，用于计算 .text/.data 的显示范围；失败返回 -1 */
long temu_adapter_file_size(const char *path);

#ifdef __cplusplus
}
#endif

#endif
