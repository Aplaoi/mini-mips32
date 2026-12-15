#ifndef TEMU_COMPAT_MEM_H
#define TEMU_COMPAT_MEM_H

/* 存储器：界面的数据段窗口通过 read_mem_word/read_mem_byte 访问，
 * 对应 TEMU 内核的 mem_read（已包含固定地址映射）。 */

#include "spim.h"
#include "inst.h"
#include "reg.h"

typedef int32 mem_word;
typedef signed char BYTE_TYPE;

/* .text: 0x80000000 ~ 0x8000FFFF（TEMU 的固定地址映射） */
#define TEXT_BOT ((mem_addr) 0x80000000)
extern instruction **text_seg;
extern bool text_modified;
extern mem_addr text_top;

/* .data: 0x80010000 ~ 0x8001FFFF */
#define DATA_BOT ((mem_addr) 0x80010000)
extern mem_word *data_seg;
extern short *data_seg_h;
extern BYTE_TYPE *data_seg_b;
extern bool data_modified;
extern mem_addr data_top;
extern mem_addr gp_midpoint;

/* TEMU 不使用栈段，界面中默认不显示（见 state.cpp 的默认设置） */
#define STACK_TOP ((mem_addr) 0x80020000)
extern mem_word *stack_seg;
extern short *stack_seg_h;
extern BYTE_TYPE *stack_seg_b;
extern mem_addr stack_bot;

extern instruction **k_text_seg;
#define K_TEXT_BOT ((mem_addr) 0x80000000)
extern mem_addr k_text_top;

extern mem_word *k_data_seg;
extern short *k_data_seg_h;
extern BYTE_TYPE *k_data_seg_b;
#define K_DATA_BOT ((mem_addr) 0x80010000)
extern mem_addr k_data_top;

instruction *read_mem_inst(mem_addr addr);
reg_word read_mem_byte(mem_addr addr);
reg_word read_mem_word(mem_addr addr);
void set_mem_inst(mem_addr addr, instruction *inst);
void set_mem_byte(mem_addr addr, reg_word value);
void set_mem_half(mem_addr addr, reg_word value);
void set_mem_word(mem_addr addr, reg_word value);

#endif
