# TEMU 图形界面

用 QtSpim（spim 9.1.x 的 Qt 界面，BSD 许可）作为界面，执行与访存仍由 TEMU 内核完成。

## 目录

```
gui/
├── CPU/                # QtSpim 界面用到的 spim 内核接口头文件
├── bridge/             # 内核接口的实现
│   ├── temu_adapter.h/.c   # 唯一直接访问 TEMU 的文件
│   ├── temu_gui.h
│   └── temu_spim_api.cpp
├── qtspim/             # QtSpim 界面源码
└── temu_gui.pro
```

## 构建与运行

```bash
cd TEMU
make gui        # 生成 build/temu-gui，不影响 build/temu
make gui-run
```

无交互自检与控制台对拍：

```bash
./build/temu-gui --temu-selftest
```

## 与控制台命令的对应

| 控制台 | 图形界面 |
| --- | --- |
| `help` | TEMU Commands → help |
| `c` | Simulator → Run (F5) |
| `q` | File → Exit |
| `si [N]` | Single Step (F10)；N 条：TEMU Commands → si N |
| `p EXPR` | TEMU Commands → p |
| `x N EXPR` | TEMU Commands → x；Data Segment 窗口 |
| `w EXPR` | TEMU Commands → w |
| `d N` | TEMU Commands → d |
| `info r` | Registers 窗口 |
| `info w` | TEMU Commands → info w |

监视点值变化时在消息窗口提示并暂停，按 Run / Single Step 继续。

## 简化未实现

- 汇编器：File→Load 直接重新装载 inst.bin / data.bin
- 断点只标记不拦截
- 浮点寄存器面板、符号表、异常处理、系统调用、运行参数

## 常见问题

- 窗口空白（WSLg）：已在 main.cpp 里关闭 GLX、改用软件渲染；仍有问题可删
  `~/.config/Larus-Stone/QtSpim.conf` 再试。
- 界面读内存时把虚拟地址最高位清 0；TEMU 内核的 `lw/sw/lb/sb` 尚未做该映射，
  所以用 `0x8001xxxx` 数据地址的程序会触发 dram.c 断言，控制台版本行为相同。
