#ifndef TEMU_COMPAT_INST_H
#define TEMU_COMPAT_INST_H

/* 指令视图：界面的文本段窗口只用到"取出 32 位机器码 + 反汇编成文本" */

#include "spim.h"
#include "string-stream.h"

typedef struct instruction {
    int32 word; /* 32 位机器码 */
} instruction;

extern int exception_occurred;

void format_an_inst(str_stream *ss, instruction *inst, mem_addr addr);
void free_inst(instruction *inst);
bool inst_is_breakpoint(mem_addr addr);

#endif
