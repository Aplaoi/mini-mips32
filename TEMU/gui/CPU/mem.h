#ifndef TEMU_COMPAT_MEM_H
#define TEMU_COMPAT_MEM_H

// 访存转发到 TEMU 的 mem_read / mem_write

#include "spim.h"
#include "inst.h"
#include "reg.h"

typedef int32 mem_word;
typedef signed char BYTE_TYPE;

// .text
#define TEXT_BOT ((mem_addr) 0x80000000)
extern instruction **text_seg;
extern bool text_modified;
extern mem_addr text_top;

// .data
#define DATA_BOT ((mem_addr) 0x80010000)
extern mem_word *data_seg;
extern short *data_seg_h;
extern BYTE_TYPE *data_seg_b;
extern bool data_modified;
extern mem_addr data_top;
extern mem_addr gp_midpoint;

// TEMU 没有栈段，界面默认不显示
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
