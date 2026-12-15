#ifndef TEMU_COMPAT_SPIM_UTILS_H
#define TEMU_COMPAT_SPIM_UTILS_H

#include "spim.h"
#include "string-stream.h"

void add_breakpoint(mem_addr addr);
void delete_breakpoint(mem_addr addr);
void list_breakpoints(void);
void initialize_registers(void);
void initialize_stack(const char *command_line);
void initialize_world(char *exception_file_names, bool print_message);
bool read_assembly_file(char *name);
bool run_program(mem_addr pc, int steps, bool display, bool cont_bkpt, bool *continuable);
mem_addr starting_address(void);
void write_startup_message(void);

#endif
