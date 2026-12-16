#ifndef TEMU_GUI_API_H
#define TEMU_GUI_API_H

// 界面直接调用的桥接函数

#ifdef __cplusplus
extern "C" {
#endif

void temu_spim_set_gpr(int index, int value);
void temu_spim_set_reg_hi(int value);
void temu_spim_set_reg_lo(int value);

// 对应控制台命令 p / x / w / d / info w / help
int  temu_spim_eval_expr(const char *expr_str, int *ok);
void temu_spim_eval_print(const char *expr_str);
void temu_spim_examine_memory(int n, const char *addr_expr);
void temu_spim_set_watchpoint(const char *expr_str);
void temu_spim_delete_watchpoint(int no);
int  temu_spim_watchpoints_snapshot(char *buf, int bufsz);
int  temu_spim_watchpoint_hit(void);
void temu_spim_help(void);

#ifdef __cplusplus
}
#endif

#endif
