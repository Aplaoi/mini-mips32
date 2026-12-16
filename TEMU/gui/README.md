# TEMU 图形界面

界面用 QtSpim，执行与访存由 TEMU 内核完成，在WSL上测试通过。

## 目录结构

```
TEMU/
├── Makefile                   
├── temu/                      # TEMU 内核
└── gui/
    ├── README.md
    ├── CPU/                   # 精简版 spim 接口头文件
    ├── bridge/                # 内核接口的实现
    │   ├── temu_adapter.c/.h  # 直接访问 TEMU 的文件
    │   ├── temu_gui.h         # 界面直接调用的函数声明
    │   └── temu_spim_api.cpp  # 用 TEMU 实现 QtSpim 界面依赖的 spim API
    └── qtspim/                # QtSpim 界面源码
```

## 构建与运行

```bash
cd TEMU
make clean-temu
make gui       
make gui-run  
```

## 界面使用

- **左侧面板**（标签页）
  - `Register`：32 个通用寄存器 + PC/HI/LO，值变化高亮
  - `Watchpoints`：监视点列表。
- **底部消息窗口**：`p`/`x`/监视点命中信息等。
- **菜单**
  - `File`：Reload inst.bin / data.bin、Exit
  - `Simulator`：Run(F5)、Single Step(F10)、Pause、Stop、Reinitialize Registers / Simulator
  - `Registers`：Binary / Hex / Decimal（Register 面板进制）
  - `Text Segment`：User Text、Instruction Value（反汇编是否显示机器码）
  - `Data Segment`：User Data、Binary / Hex / Decimal
  - `Window`：各面板显示开关、Tile、Restore to default
  - `TEMU Commands`：`help`、`p EXPR`、`si N`、`x N EXPR`、`w EXPR`、`d N`（同控制台命令）
- **监视点**：值变化时在消息窗口提示 `Hint watchpoint N at address 0x...`，
  左侧 `Watchpoints` 面板同步更新并暂停执行，按 Run / Single Step 可继续。
- **与控制台命令的对应**：`c`→Run、`si`→Single Step / `si N`、`p`→Print expression、
  `x N EXPR`→Examine memory、`w`/`d`→Watchpoint、`info r`→Register 面板、
  `info w`→Watchpoints 面板、`q`→Exit。

