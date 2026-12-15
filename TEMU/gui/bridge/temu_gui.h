#ifndef TEMU_GUI_API_H
#define TEMU_GUI_API_H

/* 界面直接调用的少量桥接函数（如"修改寄存器值"） */

#ifdef __cplusplus
extern "C" {
#endif

void temu_spim_set_gpr(int index, int value);
void temu_spim_set_reg_hi(int value);
void temu_spim_set_reg_lo(int value);

#ifdef __cplusplus
}
#endif

#endif
