#include "helper.h"
#include "monitor.h"
#include "reg.h"

extern uint32_t instr;
extern char assembly[80];

static int32_t sign_extend(uint32_t imm) {
    return (int32_t)(int16_t)imm;
}

/* decode I-type instrucion with unsigned immediate */
static void decode_imm_type(uint32_t instr) {

    op_src1->type = OP_TYPE_REG;
    op_src1->reg = (instr & RS_MASK) >> (RT_SIZE + IMM_SIZE);
    op_src1->val = reg_w(op_src1->reg);

    op_src2->type = OP_TYPE_IMM;
    op_src2->imm = instr & IMM_MASK;
    op_src2->val = op_src2->imm;

    op_dest->type = OP_TYPE_REG;
    op_dest->reg = (instr & RT_MASK) >> (IMM_SIZE);
    op_dest->val = reg_w(op_dest->reg);
}

make_helper(lui) {

    decode_imm_type(instr);
    reg_w(op_dest->reg) = (op_src2->val << 16);
    sprintf(assembly, "lui   %s,   0x%04x", REG_NAME(op_dest->reg),
            op_src2->imm);
}

make_helper(ori) {
    decode_imm_type(instr);
    reg_w(op_dest->reg) = op_src1->val | op_src2->val;
    sprintf(assembly, "ori   %s,   %s,   0x%04x", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), op_src2->imm);
}

// bne rs, offset: if (GPR[rs] != GPR[rt]) pc = pc + sign_extended(offset << 2)
make_helper(bne) {
    decode_imm_type(instr);
    if (op_src1->val != op_dest->val) {
        cpu.pc += (uint32_t)(sign_extend(op_src2->imm) * 4);
    }
    sprintf(assembly, "bne   %s,    0x%04x", REG_NAME(op_src1->reg),
            op_src2->imm);
}

// andi rt, rs, imm: GPR[rt] = GPR[rs] & imm
make_helper(andi) {
    decode_imm_type(instr);
    reg_w(op_dest->reg) = op_src1->val & op_src2->val;
    sprintf(assembly, "andi   %s,   %s,   0x%04x", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), op_src2->imm);
}

// addiu rt, rs, imm: GPR[rt] = GPR[rs] + sign_extended(imm)
make_helper(addiu) {
    decode_imm_type(instr);
    reg_w(op_dest->reg) = op_src1->val + (uint32_t)sign_extend(op_src2->imm);
    sprintf(assembly, "addiu   %s,   %s,   0x%04x", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), op_src2->imm);
}

// beq rs, rt, offset: if (GPR[rs] == GPR[rt]) pc = pc + sign_extended(offset <<
// 2)
make_helper(beq) {
    decode_imm_type(instr);
    if (op_src1->val == op_dest->val) {
        cpu.pc += (uint32_t)(sign_extend(op_src2->imm) * 4);
    }
    sprintf(assembly, "beq   %s, %s,    0x%04x", REG_NAME(op_src1->reg),
            REG_NAME(op_dest->reg), op_src2->imm);
}

make_helper(lw) {
    decode_imm_type(instr);
    uint32_t addr = op_src1->val + (uint32_t)sign_extend(op_src2->imm);
    Assert(addr % 4 == 0, "Unaligned memory access at address 0x%08x", addr);
    reg_w(op_dest->reg) = mem_read(addr, 4);
    sprintf(assembly, "lw   %s,   %d(%s)", REG_NAME(op_dest->reg),
            sign_extend(op_src2->imm), REG_NAME(op_src1->reg));
}

make_helper(sw) {
    decode_imm_type(instr);
    uint32_t addr = op_src1->val + (uint32_t)sign_extend(op_src2->imm);
    Assert(addr % 4 == 0, "Unaligned memory access at address 0x%08x", addr);
    mem_write(addr, 4, reg_w(op_dest->reg));
    sprintf(assembly, "sw   %s,   %d(%s)", REG_NAME(op_dest->reg),
            sign_extend(op_src2->imm), REG_NAME(op_src1->reg));
}

make_helper(lb) {
    decode_imm_type(instr);
    uint32_t addr = op_src1->val + (uint32_t)sign_extend(op_src2->imm);
    reg_w(op_dest->reg) = (uint32_t)(int32_t)(int8_t)mem_read(addr, 1);
    sprintf(assembly, "lb   %s,   %d(%s)", REG_NAME(op_dest->reg),
            sign_extend(op_src2->imm), REG_NAME(op_src1->reg));
}

make_helper(sb) {
    decode_imm_type(instr);
    uint32_t addr = op_src1->val + (uint32_t)sign_extend(op_src2->imm);
    mem_write(addr, 1, reg_b(op_dest->reg));
    sprintf(assembly, "sb   %s,   %d(%s)", REG_NAME(op_dest->reg),
            sign_extend(op_src2->imm), REG_NAME(op_src1->reg));
}

make_helper(addi) {
    decode_imm_type(instr);
    int32_t a = (int32_t)op_src1->val;
    int32_t b = sign_extend(op_src2->imm); /* addi sign-extends imm */
    /* 整型溢出 */
    Assert(!((b > 0 && a > INT32_MAX - b) || (b < 0 && a < INT32_MIN - b)),
           "Integer overflow in addi instruction");
    reg_w(op_dest->reg) = (uint32_t)(a + b);

    sprintf(assembly, "addi   %s,   %s,   0x%04x", REG_NAME(op_dest->reg),
            REG_NAME(op_src1->reg), op_src2->imm);
}