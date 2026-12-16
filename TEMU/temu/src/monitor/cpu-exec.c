#include "monitor.h"
#include "helper.h"
#include "watchpoint.h"

/* The assembly code of instructions executed is only output to the screen
 * when the number of instructions executed is less than this value.
 * This is useful when you use the `si' command.
 * You can modify this value as you want.
 */
#define MAX_INSTR_TO_PRINT 1000

#define TRACE_FILE "golden_trace.txt"

int temu_state = STOP;

void exec(uint32_t);

extern uint32_t instr;

char assembly[80];
char asm_buf[128];

// 只有写寄存器的指令才会被记录到 golden_trace.txt 中
static bool is_write_instr(uint32_t instr) {
    uint32_t opcode = instr >> 26;

    if (opcode == 0x00) {
        switch (instr & FUNC_MASK) {
        case 0x00: /* sll  */
        case 0x07: /* srav */
        case 0x21: /* addu */
        case 0x24: /* and  */
        case 0x25: /* or   */
        case 0x26: /* xor  */
            return true;
        default:
            return false;
        }
    }

    switch (opcode) {
    case 0x08: /* addi  */
    case 0x09: /* addiu */
    case 0x0c: /* andi  */
    case 0x0d: /* ori   */
    case 0x0f: /* lui   */
    case 0x20: /* lb    */
    case 0x23: /* lw    */
        return true;
    default:
        return false;
    }
}

/* Append one line of the golden trace: PC | register index | value written. */
static void trace_instr(uint32_t pc, uint32_t instr) {
    static FILE *trace_fp = NULL;
    uint32_t reg;

    if (trace_fp == NULL) {
        trace_fp = fopen(TRACE_FILE, "w");
        Assert(trace_fp, "Can not open '%s'", TRACE_FILE);
        fprintf(trace_fp,
                "PC值 | 寄存器编号 | "
                "待写入寄存器的值\n--------------------------------\n");
    }

    if (!is_write_instr(instr)) {
        return;
    }

    if ((instr >> 26) == 0x00) {
        reg = (instr & RD_MASK) >> (SHAMT_SIZE + FUNC_SIZE);
    } else {
        reg = (instr & RT_MASK) >> IMM_SIZE;
    }

    if (reg == R_ZERO) {
        return;
    }

    fprintf(trace_fp, "%08x | %02x | %08x\n", pc, reg, reg_w(reg));
    fflush(trace_fp);
}

void print_bin_instr(uint32_t pc) {
    int i;
    int l = sprintf(asm_buf, "%8x:   ", pc);
    for (i = 3; i >= 0; i--) {
        l += sprintf(asm_buf + l, "%02x ", instr_fetch(pc + i, 1));
    }
    sprintf(asm_buf + l, "%*.s", 8, "");
}

/* Simulate how the MiniMIPS32 CPU works. */
void cpu_exec(volatile uint32_t n) {
    uint32_t pc;
    if (temu_state == END) {
        printf("Program execution has ended. To restart the program, exit TEMU "
               "and run again.\n");
        return;
    }
    temu_state = RUNNING;

#ifdef DEBUG
    volatile uint32_t n_temp = n;
#endif

    for (; n > 0; n--) {

        pc = cpu.pc &
             0x1fffffff; // map the virtual address to the physical address,
                         // e.g. high 3 bits in cpu.pc are cleared

        uint32_t trace_pc = cpu.pc;

#ifdef DEBUG
        uint32_t pc_temp = pc;
        if ((n & 0xffff) == 0) {

            fputc('.', stderr);
        }
#endif
        /* Execute one instruction, including instruction fetch,
         * instruction decode, and the actual execution. */
        exec(pc);

        cpu.pc += 4;

        trace_instr(trace_pc, instr);

#ifdef DEBUG
        print_bin_instr(pc_temp);
        strcat(asm_buf, assembly);
        Log_write("%s\n", asm_buf);
        if (n_temp < MAX_INSTR_TO_PRINT) {
            printf("%s\n", asm_buf);
        }
#endif

        /* TODO: check watchpoints here. */
        if (check_wp() == true) {
            temu_state = STOP;
            return;
        }

        if (temu_state != RUNNING) {
            return;
        }
    }

    if (temu_state == RUNNING) {
        temu_state = STOP;
    }
}
