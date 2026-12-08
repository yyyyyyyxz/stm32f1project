# OpenOCD 烧录手册

这份说明讲怎么用 OpenOCD 把 `Projects\Output\Led.hex` 写进 STM32F103C8。编译看同目录的《SCons配置说明书》。

烧录走 SWD。OpenOCD 按 hex 文件里的地址写入，本工程从 Flash 起始地址 `0x08000000` 开始。链接脚本把这块 Flash 定为 64 KB。

## 本机已经放好的位置

| 内容 | 路径 |
| --- | --- |
| OpenOCD 0.12.0 | `D:\APP\openocd-v0.12.0-i686-w64-mingw32\bin\openocd.exe` |
| 接口和芯片脚本 | `D:\APP\openocd-v0.12.0-i686-w64-mingw32\share\openocd\scripts` |
| 要烧录的 hex | `Projects\Output\Led.hex` |
| 当前选中的仿真器 | `.vscode\probe.txt` |

`openocd.exe` 所在的 `bin` 已经在系统环境变量 PATH 里。工程终端若被 `.vscode/settings.json` 的 `terminal.integrated.env.windows.PATH` 整段替换，这项末尾要保留 `${env:PATH}`，否则新开的终端也找不到 `openocd`。改完设置后关掉当前终端再开一个。

确认：

```powershell
openocd --version
```

应看到 `Open On-Chip Debugger 0.12.0`。

## 烧录前

1. 在工程根目录编译，生成 `Projects\Output\Led.hex`。SCons 执行 `scons -j8`，Keil 的输出目录也是 `Projects\Output\`，两边的文件名都是 `Led`。
2. 仿真器与板子接好 SWDIO、SWCLK、GND，目标板已供电。NRST 接上时复位更稳；没接时 OpenOCD 使用内核复位。
3. 命令里的接口脚本要和插上的仿真器一致。`.vscode\probe.txt` 里现在是 `interface/stlink.cfg`。

`interface/` 和 `board/` 来自 OpenOCD 安装目录里的 `scripts`，不用拷进工程。hex 使用相对路径，所以要在工程根目录执行。

## 烧录命令

在工程根目录执行其中一条。

ST-Link：

```powershell
openocd -f interface/stlink.cfg -f board/stm32f103c8_blue_pill.cfg -c "program Projects/Output/Led.hex verify reset exit"
```

CMSIS-DAP：

```powershell
openocd -f interface/cmsis-dap.cfg -f board/stm32f103c8_blue_pill.cfg -c "program Projects/Output/Led.hex verify reset exit"
```

J-Link 默认会选中 JTAG。这块板子使用 SWD，要先指定传输：

```powershell
openocd -f interface/jlink.cfg -c "transport select swd" -f board/stm32f103c8_blue_pill.cfg -c "program Projects/Output/Led.hex verify reset exit"
```

`-c` 后面这一段的含义：

| 参数 | 作用 |
| --- | --- |
| `program` | 按 hex 中的地址擦除并写入 |
| `verify` | 写完后读回比较 |
| `reset` | 复位，从 Flash 启动新程序 |
| `exit` | 退出 OpenOCD，并释放调试器。不加 `exit` 时进程会留下，占用 USB，并在 3333 端口等待 GDB |

成功时输出里会依次出现 `Programming Finished`、`Verified OK`、`Resetting Target`，然后进程结束。

## 只连接、不写入

先确认仿真器和芯片通信正常：

```powershell
openocd -f interface/cmsis-dap.cfg -f board/stm32f103c8_blue_pill.cfg -c "init; shutdown"
```

把 `interface/cmsis-dap.cfg` 换成实际使用的接口脚本。连上 STM32F103 时能看到：

```text
Info : SWD DPIDR 0x1ba01477
Info : [stm32f1x.cpu] Cortex-M3 r2p0 processor detected
```

`shutdown` 用来立刻退出。ST-Link 和 CMSIS-DAP 在 0.12.0 里会自动选择 SWD。J-Link 仍要加上 `-c "transport select swd"`。

## 脚本各自负责什么

| 文件 | 作用 |
| --- | --- |
| `interface/stlink.cfg` | ST-Link，驱动为 HLA，自动选择 `hla_swd` |
| `interface/cmsis-dap.cfg` | CMSIS-DAP，自动选择 `swd` |
| `interface/jlink.cfg` | J-Link。本机这版会自动选择 `jtag`，SWD 要另写 `transport select swd` |
| `board/stm32f103c8_blue_pill.cfg` | Blue Pill 板级脚本，设置 Flash 容量后转去芯片脚本 |
| `target/stm32f1x.cfg` | STM32F1 目标：SWD、Flash 银行 `0x08000000`、适配器时钟 1000 kHz |

板级脚本里有 `set FLASH_SIZE 0x20000`，OpenOCD 因此按 128 KB 接受写入范围。本工程的链接脚本 `Projects/gcc/STM32F103C8Tx_FLASH.ld` 只使用前 64 KB，hex 里的地址仍然从 `0x08000000` 起。

## 工程菜单里的仿真器

终端配置「编译命令」会运行 `.vscode/menu.ps1`。

| 菜单项 | 作用 |
| --- | --- |
| 仿真器 | 在 ST-Link、CMSIS-DAP、J-Link 之间切换，选择写入 `.vscode\probe.txt` |
| 输入命令 | 打印一条与当前仿真器对应的烧录示例，也可以手工输入命令 |
| 下载、编译并下载 | 交给 `.vscode\build.ps1` |

当前仓库没有 `build.ps1`。菜单里的「下载」还不能烧录，使用上面的 `openocd` 命令。

## 常见问题

**提示找不到 `openocd`。**  
当前终端的 PATH 里没有 `D:\APP\openocd-v0.12.0-i686-w64-mingw32\bin`。确认系统 PATH 含有该目录，并且工程终端的 PATH 末尾保留了 `${env:PATH}`，然后新开终端。

**`Error: open failed`。**  
接口脚本和插上的仿真器不一致，或 USB 没被识别。ST-Link 用 `interface/stlink.cfg`，CMSIS-DAP 用 `interface/cmsis-dap.cfg`。上一个 OpenOCD 没有退出时也会占用设备，先结束那个进程再试。

**`No J-Link device found`，或 J-Link 已插上但找不到 Cortex-M3。**  
命令中加入 `-c "transport select swd"`，并放在 `-f board/stm32f103c8_blue_pill.cfg` 之前。

**`unable to select a session transport`。**  
在板级脚本之前加上传输选择：ST-Link 用 `transport select hla_swd`，CMSIS-DAP 和 J-Link 用 `transport select swd`。

**打不开 `Projects/Output/Led.hex`。**  
先编译。命令要在工程根目录执行，路径用正斜杠。

**`Verified OK` 没有出现，或中途掉线。**  
检查 SWDIO、SWCLK、GND 和供电。线较长时把时钟降到 480 kHz，加在板级脚本之前：

```powershell
openocd -f interface/cmsis-dap.cfg -c "adapter speed 480" -f board/stm32f103c8_blue_pill.cfg -c "program Projects/Output/Led.hex verify reset exit"
```

**提示 Flash 写保护或读保护。**  
解除保护会整片擦除。确认芯片可以清空后执行：

```powershell
openocd -f interface/cmsis-dap.cfg -f board/stm32f103c8_blue_pill.cfg -c "init; reset halt; stm32f1x unlock 0; exit"
```

然后再烧录 hex。
