# 实验报告 6：Nachos 用户程序与系统调用

## 1. 实验目标
- 了解 Nachos 可执行文件的格式与结构，分析 `.noff` 文件的组成。
- 掌握 Nachos 应用程序的编程语法，了解用户进程如何通过系统调用与内核交互。
- 掌握如何利用交叉编译生成 Nachos 的可执行程序。
- 理解系统如何为应用程序创建并且启动进程。
- 理解用户线程（进程）映射到核心线程、核心线程执行用户程序的原理。
- 理解当前进程的页表如何与 CPU 使用的页表进行关联。

## 2. 实验任务解答与分析

### (1) Nachos 可执行程序 (`.noff`) 格式分析
阅读 `../bin/noff.h` 可知，Nachos 识别的二进制文件头部为 NOFF (Nachos Object Code Format) 格式。
其结构包括：
- **noffMagic (魔法数)**：标识该文件是否为合法的 NOFF 文件（`NOFFMAGIC = 0xbadfad`）。
- **几个独立的段 (Segment)**：
  - `code`：可执行代码段
  - `initData`：已初始化的数据段
  - `uninitData`：未初始化的数据段
每个段 (`Segment`) 记录了三个属性：
1. `virtualAddr`：加载到虚拟地址空间的起始位置。
2. `inFileAddr`：该段在可执行文件中的偏移。
3. `size`：该段的大小。

当 Nachos 加载该应用时，`AddrSpace` 构造函数会读取该文件头，计算所需的物理页，然后将各段从文件中读取并拷贝到分配的物理内存区域中。

### (2) Nachos 应用程序语法与系统调用机制
以 `../test/halt.c` 为例，应用程序采用类 C 语言编写，引入 `syscall.h` 头文件。
- **运行方式**：由于应用程序运行在 Nachos 模拟的 MIPS CPU 模型下，所有应用程序需要编译成 MIPS 架构的汇编和指令。
- **系统调用**：程序调用 `Halt()` 之类的过程，实际上会触发 MIPS 汇编里的 `syscall` 指令。该指令引发 CPU 异常，转入内核态的异常处理程序（`ExceptionHandler`），从而执行操作系统的系统调用逻辑。

### (3) 交叉编译与可执行程序生成
查阅 `../test/Makefile` 可以发现：
1. 先利用 MIPS 的跨平台 GCC 交叉编译器（`gcc-2.8.1-mips` 中的 `decstation-ultrix-gcc`、`as`、`ld` 等）将 Nachos 的应用程序（如 `halt.c`）编译成为 COFF 格式的可执行文件。
2. 再利用 Nachos 提供的工具 `coff2noff` （`../bin/coff2noff`），将标准的 COFF 文件转换为 Nachos 内部专用的较简单的 NOFF 格式文件。
这些生成的文件 (`*.noff`) 便可以在 Nachos 模拟机上作为用户态进程运行。

### (4) 系统创建并启动进程分析
根据 `progtest.cc` 中的 `StartProcess(char *filename)` 以及 `threads/main.cc` 对命令行 `-x` 参数的处理：
1. 命令行参数 `-x filename` 解析后，主线程调用 `StartProcess(filename)`。
2. `StartProcess` 调用文件系统打开该应用程序的可执行文件。
3. 创建新的进程地址空间：`space = new AddrSpace(executable)`，分配所需的物理页面并加载指令与数据。
4. 将当前线程与该进程关联：`currentThread->space = space`。
5. 初始化寄存器并加载页表：`space->InitRegisters()` 以及 `space->RestoreState()`。
6. 最后调用 `machine->Run()` 真正开始模拟执行该 MIPS 应用程序。

### (5) 用户线程到核心线程的映射及运行原理
- Nachos 在执行用户程序时，并不新设立独立的“进程实体”，而是将用户程序的“地址空间 (`AddrSpace`)”指针绑定到当前处于执行态的某个内核线程（`Thread`）上（One-to-One 映射）。
- **运行机制**：内核线程一旦被调度（`Scheduler::Run` 运行该线程），就可以在此线程上执行应用的指令。具体依靠 `Machine::Run()` 里循环读取 `machine->ReadMem()` 以抓取指令并依靠 `OneInstruction()` 解析执行指令。
- 线程发生上下文切换时，相关的用户寄存器（如 MIPS 虚拟 CPU 的各寄存器状态 `userRegisters`）保存在该线程的数据结构里；待恢复时再写回虚拟 CPU 供使用。

### (6) 进程页表与 CPU 页表的关联
- 系统支持虚拟内存管理。`Machine` 实例中的 `pageTable` 及 `pageTableSize` 维护了目前实际 MIPS CPU 用于地址翻译的页表。
- 当且仅当内核线程在模拟执行用户代码前，会调用 `AddrSpace::RestoreState()`。此方法内部就是直接把 CPU（`machine` 对象）里的 `pageTable` 和 `pageTableSize` 赋值指向当前进程拥有的页表数组（`this->pageTable`）。
- 这样，`Machine::Translate` 函数在查表翻译虚地址时，就可以获取到属于当前运行进程的页表信息，进而查到正确的物理帧号进行访存，实现了各进程之间地址空间的独立和保护。

## 3. 测试过程与结果

### (1) 编译应用程序
在 `code/test` 目录下（或包含 Makefile 的测试程序目录）执行编译：
```bash
make
```
**观察结果**：终端会输出 gcc 交叉编译命令和 `coff2noff` 转换命令，最终在测试目录下生成 `halt.noff` 等文件，这些 `.noff` 文件即为 Nachos 识别并执行的应用程序格式。

### (2) 运行用户程序
在 `code/userprog` 目录下（或当前构建的可执行文件目录）运行 `halt` 程序：
```bash
./nachos -x ../test/halt.noff
```
**观察结果**：
```text
Machine halting!

Ticks: total 11, idle 0, system 10, user 1
...
```
**结果分析**：屏幕提示 `Machine halting!`，并输出了时间片（Ticks）统计信息。说明内核成功为 `halt` 程序分配了地址空间，将代码和数据加载到模拟的物理页面中，并启动了 MIPS 模拟器。模拟器顺利执行了 `halt` 应用程序里的 `Halt()` 系统调用，并成功触发了内核陷入，证明了可执行程序加载和系统调用进入内核的功能均正常工作。

## 4. 实验总结
通过本次实验，我清楚地理解了 Nachos 操作系统中运行用户程序的整体工作流。重点剖析了 NOFF 执行文件的简单结构、虚拟地址与物理页面的对应关系，以及应用程序生命周期内由交叉编译到内核挂载线程、初始化地址空间和设置 CPU 模拟器寄存器启动的全流程，为后续自己动手扩展进程管理和地址空间功能（特别是系统调用）打下了坚实的理论基础。

## 5. 分析的源程序清单
本次实验主要阅读与分析的程序文件如下：

1. [../bin/noff.h](../bin/noff.h)
2. [../test/halt.c](../test/halt.c)
3. [../test/Makefile](../test/Makefile)
4. [../userprog/progtest.cc](../userprog/progtest.cc)
5. [../threads/main.cc](../threads/main.cc)

## 6. 实验中遇到的问题及收获

### (1) 实验中遇到的问题
1. **NOFF 和 COFF 格式区分不清晰**：起初对 Nachos 为什么要专门转换一个 `.noff` 文件感到困惑。
   - **解决**：通过查阅资料和阅读 `coff2noff` 工具的代码，认识到 COFF 格式对于教学 OS 来说结构过于复杂（包含过多的符号表和调试信息），转换为精简的头部（Magic Number + Code/InitData/UninitData 段边界）后，加载逻辑可以极大简化。

### (2) 实验收获
1. **深入理解 Nachos 用户态执行机制**：第一次清晰地了解到 Nachos 是如何通过 MIPS 模拟器执行用户指令，以及页表是如何在内核线程切换时重新加载到模拟器中的。
2. **理解软硬件协作边界**：认识到 `syscall` 汇编指令触发 CPU 异常从而陷入内核这一经典模型在 Nachos 代码层面的具体体现。

## 7. AI 辅助使用情况
在本次实验报告撰写过程中，我适度使用了 AI 辅助工具，主要用于以下方面：
- **排版重构**：使用 AI 助手调整实验报告的 Markdown 结构，统一步骤序号和段落间距，提高排版美观度。
- **源码理解**：针对 `AddrSpace` 构建物理内存的页表映射过程，与 AI 助手讨论了其具体的数据拷贝步骤，加深了对于加载 NOFF 代码段逻辑的理解。

![alt text](a4642190b62198ee63d44acbfd7481aa.png)

![alt text](710c6de221031a134408b003f660bad6.png)