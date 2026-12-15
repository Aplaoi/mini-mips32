#ifndef TEMU_COMPAT_REG_H
#define TEMU_COMPAT_REG_H

/* 寄存器：TEMU 内核的 CPU_state 的镜像（见 gui/bridge/temu_spim_api.cpp） */

#include "spim.h"

typedef int32 reg_word;
typedef uint32 u_reg_word;

#define R_LENGTH 32
extern reg_word R[R_LENGTH];
extern reg_word HI, LO;
extern mem_addr PC, nPC;

extern char *int_reg_names[];

#define REG_SP 29

extern reg_word CCR[4][32], CPR[4][32];

#define CP0_BadVAddr_Reg 8
#define CP0_BadVAddr (CPR[0][CP0_BadVAddr_Reg])
#define CP0_Count_Reg 9
#define CP0_Count (CPR[0][CP0_Count_Reg])
#define CP0_Compare_Reg 11
#define CP0_Compare (CPR[0][CP0_Compare_Reg])
#define CP0_Status_Reg 12
#define CP0_Status (CPR[0][CP0_Status_Reg])
#define CP0_Status_CU 0xf0000000
#define CP0_Status_IM 0x0000ff00
#define CP0_Status_UM 0x00000010
#define CP0_Status_EXL 0x00000002
#define CP0_Status_IE 0x00000001
#define CP0_Cause_Reg 13
#define CP0_Cause (CPR[0][CP0_Cause_Reg])
#define CP0_Cause_ExcCode 0x0000007c
#define CP0_ExCode ((CP0_Cause & CP0_Cause_ExcCode) >> 2)
#define CP0_EPC_Reg 14
#define CP0_EPC (CPR[0][CP0_EPC_Reg])

#define FPR_LENGTH 16
#define FGR_LENGTH 32
extern double *FPR;
extern float *FGR;
extern int *FWR;
#define FPR_S(REGNO) (FGR[REGNO])
#define FPR_D(REGNO) (((REGNO) & 0x1) ? 0.0 : FPR[(REGNO) / 2])
#define FPR_W(REGNO) (FWR[REGNO])

#define FCR (CPR[1])
#define FIR_REG 0
#define FIR (FCR[FIR_REG])
#define FCCR_REG 25
#define FCCR (FCR[FCCR_REG])
#define FEXR_REG 26
#define FEXR (FCR[FEXR_REG])
#define FENR_REG 28
#define FENR (FCR[FENR_REG])
#define FCSR_REG 31
#define FCSR (FCR[FCSR_REG])

#endif
