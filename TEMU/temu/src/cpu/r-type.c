#include "helper.h"
#include "monitor.h"
#include "reg.h"

extern uint32_t instr;
extern char assembly[80];

/* decode R-type instrucion */
static void decode_r_type(uint32_t instr) {

    op_src1->type = OP_TYPE_REG;
    op_src1->reg = (instr & RS_MASK) >> (RT_SIZE + IMM_SIZE);
    op_src1->val = reg_w(op_src1->reg);

    op_src2->type = OP_TYPE_REG;
    op_src2->imm = (instr & RT_MASK) >> (RD_SIZE + SHAMT_SIZE + FUNC_SIZE);
    op_src2->val = reg_w(op_src2->reg);

    op_dest->type = OP_TYPE_REG;
    op_dest->reg = (instr & RD_MASK) >> (SHAMT_SIZE + FUNC_SIZE);
}

make_helper(and) {
    decode_r_type(instr);
    reg_w(op_dest->reg) = (op_src1->val & op_src2->val);
    sprintf(assembly, "and   %s,   %s,   %s", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), REG_NAME(op_src2->reg));
}

// addu rd, rs, rt : GPR[rd] = GPR[rs] + GPR[rt]
make_helper(addu) {
    decode_r_type(instr);
    reg_w(op_dest->reg) = (op_src1->val + op_src2->val);
    sprintf(assembly, "addu  %s,   %s,   %s", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), REG_NAME(op_src2->reg));
}

// or rd, rs, rt : GPR[rd] = GPR[rs] | GPR[rt]
make_helper(or) {
    decode_r_type(instr);
    reg_w(op_dest->reg) = (op_src1->val | op_src2->val);
    sprintf(assembly, "or   %s,   %s,   %s", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), REG_NAME(op_src2->reg));
}

// xor rd, rs, rt : GPR[rd] = GPR[rs] xor GPR[rt]
make_helper(xor) {
    decode_r_type(instr);
    reg_w(op_dest->reg) = (op_src1->val ^ op_src2->val);
    sprintf(assembly, "xor   %s,   %s,   %s", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), REG_NAME(op_src2->reg));
}

// sll rd, rt, sa: GPR[rd] = GPR[rt] << sa
make_helper(sll) {
    decode_r_type(instr);
    uint32_t sa = (instr & SHAMT_MASK) >> FUNC_SIZE;
    reg_w(op_dest->reg) = (op_src2->val << sa);
    sprintf(assembly, "sll   %s,   %s,   0x%04x", REG_NAME(op_dest->reg),
            REG_NAME(op_src2->reg), sa);
}

// srav rd, rt, rs: GPR[rd] = GPR[rt] >> GPR[rs] (算数右移)
make_helper(srav) {
    decode_r_type(instr);
    uint32_t s = (op_src1->val & 0x1F);
    reg_w(op_dest->reg) = ((int32_t)op_src2->val) >> s;
    sprintf(assembly, "srav   %s,   %s,   %s", REG_NAME(op_dest->reg),
            REG_NAME(op_src2->reg), REG_NAME(op_src1->reg));
}

// jalr rd, rs: GPR[rd] = pc + 8; pc = GPR[rs]
make_helper(jalr) {
    decode_r_type(instr);
    uint32_t temp = (op_src1->val);
    reg_w(op_dest->reg) = (cpu.pc + 8);
    cpu.pc = temp - 4;
    sprintf(assembly, "jalr   %s,   %s", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg));
}