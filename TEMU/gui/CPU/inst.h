#ifndef TEMU_COMPAT_INST_H
#define TEMU_COMPAT_INST_H

// 指令，界面只用机器码

#include "spim.h"
#include "string-stream.h"

typedef struct instruction {
    int32 word;
} instruction;

extern int exception_occurred;

void format_an_inst(str_stream *ss, instruction *inst, mem_addr addr);
void free_inst(instruction *inst);
bool inst_is_breakpoint(mem_addr addr);

#endif
