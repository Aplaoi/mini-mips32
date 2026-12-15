#ifndef TEMU_ADAPTER_H
#define TEMU_ADAPTER_H


#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// 打开 log.txt，初始化表达式正则
void temu_adapter_init(void);

// 重新装载 inst.bin / data.bin
void temu_adapter_load_images(void);

// 清空寄存器
void temu_adapter_clear_registers(void);

// 是否已 HIT GOOD TRAP
int temu_adapter_is_end(void);

// 执行 n 条指令，走 cpu_exec
void temu_adapter_run(uint32_t n);

uint32_t temu_adapter_get_pc(void);
void temu_adapter_set_pc(uint32_t pc);
uint32_t temu_adapter_get_gpr(int index);
void temu_adapter_set_gpr(int index, uint32_t value);
uint32_t temu_adapter_get_hi(void);
uint32_t temu_adapter_get_lo(void);

// 访存，地址最高位清 0 后交给 mem_read / mem_write
uint32_t temu_adapter_read_mem(uint32_t addr, int len);
void temu_adapter_write_mem(uint32_t addr, int len, uint32_t value);

// 文件大小，失败返回 -1
long temu_adapter_file_size(const char *path);

// 表达式求值（TEMU 的 expr()），成功返回 1
int temu_adapter_eval_expr(const char *expr_str, uint32_t *value);

#ifdef __cplusplus
}
#endif

#endif
