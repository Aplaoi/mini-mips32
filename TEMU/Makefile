include mips_sc/src/Makefile.testcase

.PHONY: run clean gui gui-run

ifndef INCLUDE_DIR
INCLUDE_DIR := ./temu/include
endif
ifndef SRC_DIR
SRC_DIR := ./temu/src
endif
ifndef BUILD_DIR
BUILD_DIR := build/
endif
DEBUG := false

# Compilation flags
CC := gcc
CFLAGS := -I$(INCLUDE_DIR) -I$(INCLUDE_DIR)/cpu -I$(INCLUDE_DIR)/memory -I$(INCLUDE_DIR)/monitor -Wall -Werror
LDFLAGS := -lreadline

# Files to be compiled
SRCS := $(wildcard $(SRC_DIR)/*.c) $(wildcard $(SRC_DIR)/memory/*.c) $(wildcard $(SRC_DIR)/cpu/*.c) $(wildcard $(SRC_DIR)/monitor/*.c)

TEMU_TARGET := temu

ifeq ($(DEBUG), true)
CFLAGS += -g
endif

export	INCLUDE_DIR
export	SRC_DIR
export	BUILD_DIR

# ********************
# Rules of Compilation
# ********************

$(BUILD_DIR)$(TEMU_TARGET): 
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ $(SRCS) $(LDFLAGS)

run: $(BUILD_DIR)$(TEMU_TARGET)
	@./$(BUILD_DIR)$(TEMU_TARGET) $(USER_PROGRAM)

clean-temu:
	rm -f -r $(BUILD_DIR)

clean:
	rm -f -r $(BUILD_DIR)
	rm -f -r ./mips_sc/build
	rm -f log.txt
	rm -f *.bin


#### QtSpim 图形界面（不影响默认目标）

GUI_BUILD_DIR := $(BUILD_DIR)gui
GUI_SRCS := $(filter-out $(SRC_DIR)/main.c $(SRC_DIR)/monitor/ui.c,$(SRCS))
GUI_OBJS := $(patsubst $(SRC_DIR)/%.c,$(GUI_BUILD_DIR)/%.o,$(GUI_SRCS))
GUI_ADAPTER_OBJ := $(GUI_BUILD_DIR)/temu_adapter.o

gui: $(GUI_BUILD_DIR)/libtemu.a
	@mkdir -p $(GUI_BUILD_DIR)/qt
	@if [ ! -f $(BUILD_DIR)temu-gui ] || [ $(GUI_BUILD_DIR)/libtemu.a -nt $(BUILD_DIR)temu-gui ]; then \
		rm -f $(BUILD_DIR)temu-gui; \
	fi
	cd $(abspath $(GUI_BUILD_DIR))/qt && qmake $(abspath gui/qtspim/temu_gui.pro) && $(MAKE)

$(GUI_BUILD_DIR)/libtemu.a: $(GUI_OBJS) $(GUI_ADAPTER_OBJ)
	ar rcs $@ $(GUI_OBJS) $(GUI_ADAPTER_OBJ)

$(GUI_BUILD_DIR)/%.o: $(SRC_DIR)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(GUI_ADAPTER_OBJ): gui/bridge/temu_adapter.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

gui-run: gui
	@./$(BUILD_DIR)temu-gui
