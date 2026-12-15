# TEMU 图形界面（QtSpim 前端 + TEMU 内核）

本目录把开源仿真器 **QtSpim**（spim 9.1.x 的 Qt 界面，BSD 许可）作为界面层接入
TEMU：界面的寄存器窗口、反汇编/文本段窗口、数据段窗口、消息窗口和 Run/Step/Stop
等操作全部保留，而"执行与存储"仍由 TEMU 内核完成。

## 目录结构

```
gui/
├── CPU/                    # 精简版 spim 内核接口头文件（QtSpim 界面 #include "../CPU/xxx.h"）
├── bridge/
│   ├── temu_adapter.h/.c   # 唯一直接访问 TEMU 的 C 适配层（低耦合接缝）
│   ├── temu_gui.h          # 界面直接调用的小接口（如修改寄存器值）
│   └── temu_spim_api.cpp   # 用 TEMU 实现 QtSpim 界面依赖的 spim API
├── qtspim/                 # QtSpim 界面源码（尽量原样，仅有 3 处小补丁）
└── README.md
```

* 界面代码对内核的依赖收敛为 `bridge/`：其中 `temu_adapter.c` 是唯一包含 TEMU 头文件、
  直接接触 `cpu / mem_read / mem_write / cpu_exec` 的文件；`temu_spim_api.cpp` 只使用
  `temu_adapter.h` 的纯 C 接口，因此界面与 TEMU 内核之间是低耦合的。
* QtSpim 界面源码的改动仅限：
  1. `main.cpp`：增加 `--temu-selftest` 自检开关（见下）；
  2. `regwin.cpp`：修改寄存器值时同步写回 TEMU（`temu_spim_set_gpr`）；
  3. `state.cpp`：默认不显示"内核文本段/内核数据段/用户栈"（TEMU 没有这些段）；
  4. `spim_support.c` 改名为 `spim_support.cpp`（QtSpim 在 Linux 上本就按 C++ 编译它）。

## 构建与运行

```bash
cd TEMU
make gui        # 先编译 TEMU 内核为 build/gui/libtemu.a，再用 qmake 构建界面
make gui-run    # 启动 ./build/temu-gui（工作目录为 TEMU，能读到 inst.bin/data.bin）
```

控制台版本 `make run` / `build/temu` 完全不受影响（默认目标未改变）。

无交互自检（用于和 `build/temu` 的结果、`golden_trace.txt` 对拍）：

```bash
./build/temu-gui --temu-selftest
# 依次调用界面里的 "Single Step"、"Run"，然后把寄存器/文本段/数据段窗口内容
# 打印到 stderr，并把窗口截图保存到 /tmp/temu-gui-*.png
```

## 常见问题

- **窗口能打开但一片空白（WSLg / 远程 X）**：这是 GLX 初始化不完整、X 窗口内容没有
  刷新到 Wayland 表面的问题（终端里会看到 `dllPath = ... IsWddmLinux = 1` 之类的
  Mesa D3D12 日志）。程序已在 `main.cpp` 启动时强制关闭 xcb 的 GLX 集成并改用软件
  光栅渲染（`QT_XCB_GL_INTEGRATION=none / QT_OPENGL=software`），正常情况下不会再出现。
  如仍有问题，可先删除旧配置再试：`rm -f ~/.config/Larus-Stone/QtSpim.conf`。

## 已实现的可视化功能

- **整数寄存器窗口**：32 个通用寄存器 + PC / HI / LO，值变化高亮；右键可修改寄存器值（写回 TEMU）。
- **文本段窗口**：按 `inst.bin` 反汇编 MiniMIPS32_Lite 指令（lui/ori/andi/addiu/addi/
  beq/bne/lw/sw/lb/sb/sll/srav/jalr/addu/and/or/xor/temu_trap），当前 PC 行高亮。
- **数据段窗口**：按 `0x80010000 ~ data_top` 显示内存（十六进制/十进制/二进制），
  双击可修改内存（写回 TEMU），字节视图同屏显示。
- **消息窗口**：装载/重装载提示、错误信息。
- **模拟器菜单**：Run(F5) / Single Step(F10) / Stop / Pause / Clear Registers(F7) /
  Reinitialize Simulator / Load（重新装载 inst.bin+data.bin）。
- **Golden Trace**：仍由 TEMU 内核在 `cpu_exec` 中写出 `golden_trace.txt`，内容与控制台版本逐行一致。

## 简化/未实现的部分（界面侧保留入口，功能暂缺）

- 汇编器（File→Load `.s/.asm`）：TEMU 没有汇编器，该操作等价于"重新装载 inst.bin/data.bin"。
- 断点：界面可设置标记，但本版本不拦截执行（避免改动 `cpu_exec` 的算法流程）。
- 浮点寄存器面板：TEMU 不模拟 FPU，显示 0。
- 符号表、异常处理程序、系统调用、内存映射 IO、运行参数等 QtSpim 高级功能。

## 地址模型说明

- 界面自身读/写内存（数据段窗口、反汇编、内存修改）在 `temu_adapter.c` 中做固定地址映射：
  `虚拟地址 & 0x7FFFFFFF`，因此 `.text 0x80000000~`、`.data 0x80010000~` 都能正常显示。
- TEMU 内核当前未实现该映射（`lw/sw/lb/sb` 按原样地址访存），所以对 `0x8001xxxx`
  数据地址的访存会触发 `dram.c` 的范围断言——**控制台版本行为完全相同**，
  这不是图形界面引入的问题；内核补上固定地址映射后界面无需任何改动。
