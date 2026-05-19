# 实验报告 7：Nachos 多进程与 Exec/Join/Exit 实现

## 1. 实验目标
本实验在实验 6 理解 Nachos 用户程序装载、地址空间、页表和栈初始化过程的基础上，继续扩展 Nachos 原有的单进程用户程序系统，使其能够同时支持多个用户进程，并实现与进程控制相关的核心系统调用。

本次实验完成的目标如下：
- 将 `lab7-8` 目录补充为独立可编译的用户程序实验目录。
- 修改 `AddrSpace`，使用户进程不再采用虚页号与物理帧号一一对应的固定映射。
- 使用 `BitMap` 管理物理内存空闲帧，实现多进程并发装入。
- 为每个用户进程分配独立的 `pid`，而不是直接把 `SpaceId` 等同为地址空间指针。
- 在内核线程中保存进程号，建立“用户进程 - 内核线程 - 地址空间”的映射关系。
- 实现 `Exec()`、`Join()`、`Exit()` 三个进程控制系统调用。
- 实现 `Read()`、`Write()` 的控制台版本，使 `shell.noff` 可以通过控制台字符串执行新程序。
- 在 `AddrSpace` 中补充 `Print()`，输出页表信息，便于观察多进程装载结果。
- 在进程退出时正确回收页帧、释放地址空间并维护进程表。

## 2. 原系统问题分析

### (1) 原始 Nachos 只能支持单进程用户程序
原始 `userprog/addrspace.cc` 中页表初始化代码如下：
```cpp
pageTable[i].virtualPage = i;
pageTable[i].physicalPage = i;
```

这意味着第 0 个虚页固定放到第 0 个物理帧，第 1 个虚页固定放到第 1 个物理帧，依此类推。  
这种实现只有在系统中同时运行一个用户程序时才成立。

如果进程 A 已经装入了物理内存前若干帧，之后再执行 `Exec()` 装入进程 B，原实现仍会把 B 的第 0 页装入第 0 帧，结果直接覆盖 A 的代码和数据段，因此无法支持多进程。

### (2) 原系统没有独立 pid 概念
`StartProcess()` 中创建地址空间后，Nachos 直接用 `AddrSpace *space` 作为“进程标识”的实际载体：
```cpp
space = new AddrSpace(executable);
currentThread->space = space;
```

这种做法在单进程场景中足够，但一旦引入 `Exec(pid)`、`Join(pid)`、父子进程关系等概念，直接把地址空间指针当作进程号并不合适：
- 指针不是稳定、简洁、面向用户的进程标识；
- 地址空间释放后，原指针立即失效；
- `Join(pid)` 需要通过整数型 id 查询进程状态、退出码、等待信号等信息。

因此，本实验需要单独设计 `pid` 分配和进程控制块表。

### (3) 原系统缺少进程退出后的资源回收机制
原版 Nachos 只支持 `Halt()`，没有真正实现 `Exit()`、`Join()`。  
因此它也没有考虑：
- 退出状态如何保存；
- 父进程如何等待子进程；
- 地址空间与物理帧如何回收；
- 进程表项何时删除。

## 3. 修改模块与设计思路

### (0) 实验七有关源程序及修改位置
实验七主要围绕 Nachos 用户程序装载、多进程支持以及进程控制系统调用展开，涉及的源程序可以分为“阅读理解的原始源程序”和“本次实验实际修改的源程序”两类。

需要重点阅读理解的原始源程序如下：
- `userprog/progtest.cc`
  作用：理解 `StartProcess()` 如何打开可执行文件、创建地址空间、初始化寄存器并进入 `machine->Run()`。
- `userprog/addrspace.h`
- `userprog/addrspace.cc`
  作用：理解用户进程地址空间、页表、代码段/数据段装载和栈初始化过程。
- `userprog/bitmap.h`
- `userprog/bitmap.cc`
  作用：理解位示图如何管理一组有限资源，并将其用于空闲物理帧和 pid 分配。
- `userprog/exception.cc`
  作用：理解用户程序通过异常入口进入内核，以及系统调用参数从寄存器传入的方式。
- `threads/thread.h`
- `threads/thread.cc`
  作用：理解内核线程的数据结构、线程结束流程，以及用户进程与内核线程绑定时应保存哪些信息。
- `threads/system.h`
- `threads/system.cc`
  作用：理解 Nachos 全局内核对象初始化过程，以及适合放置进程表和全局位示图的位置。
- `test/shell.c`
  作用：理解 `Read/Write/Exec/Join` 的组合使用方式，并据此验证实验七系统调用是否真正可用。

本次实验中实际修改和新增的源程序位置如下：

`code/lab7-8/` 目录：
- `addrspace.h`
  修改内容：增加 `pid`、`valid`、`Print()`、`LoadSegment()` 等接口。
- `addrspace.cc`
  修改内容：将原先固定 `virtualPage = physicalPage` 的单进程装载方式改为基于 `frameMap` 的空闲物理帧分配；实现地址空间回收与页表打印。
- `exception.cc`
  修改内容：实现 `Exec()`、`Join()`、`Exit()`、控制台版 `Read()` 和 `Write()`，并增加用户态/内核态缓冲区拷贝辅助函数。
- `progtest.cc`
  修改内容：修改 `StartProcess()`，使第一个用户进程也通过 pid 与 PCB 机制启动。
- `bitmap.h`
- `bitmap.cc`
  修改内容：复制到 `lab7-8` 目录中，供本实验独立编译和引用。
- `syscall.h`
  修改内容：复制到 `lab7-8` 目录中，供 `test` 目录中的用户程序通过 `../lab7-8` 头文件编译。
- `Makefile.local`
  修改内容：将头文件搜索路径切换到 `../lab7-8`，确保编译时使用实验七目录下的实现。

`code/threads/` 目录：
- `thread.h`
  修改内容：在线程类中加入 `processId` 字段，用于保存该内核线程关联的用户进程号。
- `thread.cc`
  修改内容：在线程构造函数中初始化 `processId = -1`。
- `system.h`
  修改内容：增加 `ProcessControlBlock` 结构、`frameMap`、`pidMap`、`processTableLock` 和 `processTable` 等全局声明。
- `system.cc`
  修改内容：初始化和销毁全局进程管理数据结构，并实现 `CreateProcess()`、`GetProcess()`、`DestroyProcessRecord()` 等辅助函数。

`code/test/` 目录：
- `Makefile`
  修改内容：将头文件目录从 `../userprog` 改为 `../lab7-8`。
- `exec.c`
  新增内容：用于测试子进程 `Exit(7)` 是否能正确返回退出码。
- `bar.c`
  新增内容：用于测试父进程 `Exec()` 子进程后再 `Join()` 获取退出码的完整流程。

因此，从“实验七在哪些源程序上修改”的角度看，本次实现主要改动集中在三部分：
- `lab7-8`：实验七自己的用户程序内核模块；
- `threads`：为多进程增加内核线程侧的 pid/PCB 支持；
- `test`：增加验证 `Exec/Join/Exit` 的用户程序和编译入口。

### (1) 进程表与 pid 管理
修改文件：
- `threads/system.h`
- `threads/system.cc`
- `threads/thread.h`
- `threads/thread.cc`

主要新增内容：
- 在 `system.h` 中定义 `ProcessControlBlock`。
- 增加全局 `frameMap`，用于管理 32 个物理页帧。
- 增加全局 `pidMap`，用于分配 `pid`。
- 增加全局 `processTableLock`，保护物理帧表和进程表。
- 增加全局 `processTable[MaxProcesses]`，保存所有进程的 PCB。
- 在线程结构中加入 `processId` 字段，记录当前线程绑定的进程号。

本实验中 PCB 主要保存：
- `pid`
- `parentPid`
- 对应内核线程 `thread`
- 对应地址空间 `space`
- `joinSemaphore`
- 退出标志 `exited`
- 退出码 `exitStatus`
- `joinConsumed`

其中：
- `pid` 通过 `BitMap::Find()` 动态分配；
- `pid` 是面向 `Join(pid)` 的稳定整数标识；
- `joinSemaphore` 用于父进程阻塞等待子进程退出。

### (2) AddrSpace 改造
修改文件：
- `lab7-8/addrspace.h`
- `lab7-8/addrspace.cc`

主要新增和修改：
- `AddrSpace(OpenFile *executable, int processId)`：构造地址空间时显式绑定 `pid`。
- `bool valid`：表示装载是否成功。
- `int pid`：记录所属进程号。
- `bool LoadSegment(...)`：将代码段和数据段按虚地址逐字节映射到实际物理页帧中。
- `void Print()`：输出页表映射信息。

新的地址空间创建流程如下：
1. 读取 NOFF 头，计算程序所需总字节数和页数。
2. 检查物理帧位示图中是否还有足够空闲页帧。
3. 从 `frameMap` 中逐页分配空闲物理帧。
4. 为每个虚页建立 `virtualPage -> physicalPage` 映射。
5. 将每个物理页先清零，以覆盖原先内存中的残留内容。
6. 分别装载代码段和初始化数据段。
7. 若装载成功，设置 `valid = TRUE`。

地址空间销毁时：
1. 遍历页表；
2. 将对应物理帧在 `frameMap` 中清零；
3. 释放页表。

### (3) StartProcess 与多进程启动
修改文件：
- `lab7-8/progtest.cc`

主要修改：
- `StartProcess()` 不再只是简单构造地址空间，而是先创建 PCB、分配 pid。
- 将当前内核线程 `main` 与第一个用户进程绑定。
- 在进入 `machine->Run()` 前打印页表。

这意味着通过命令：
```bash
./nachos -x ../test/bar.noff
```
启动的第一个用户程序同样拥有正规 pid 和 PCB，而不是特殊对待。

### (4) 系统调用实现
修改文件：
- `lab7-8/exception.cc`

本实验实现了以下系统调用：
- `Halt`
- `Exec`
- `Join`
- `Exit`
- `Read`（控制台输入）
- `Write`（控制台输出）

辅助函数包括：
- `AdvanceProgramCounter()`：防止系统调用返回后重复执行同一条 `syscall` 指令。
- `CopyUserString()`：从用户虚拟地址读取字符串，供 `Exec(filename)` 使用。
- `CopyFromUser()` / `CopyToUser()`：在内核缓冲区与用户缓冲区之间拷贝数据。

### (5) 测试程序与头文件路径
修改文件：
- `test/Makefile`
- `test/bar.c`
- `test/exec.c`
- `lab7-8/Makefile.local`

主要修改：
- 将 `test/Makefile` 中头文件搜索路径从 `../userprog` 改为 `../lab7-8`。
- 为自动验证 `Exec/Join/Exit` 新增：
  - `exec.c`：直接执行 `Exit(7)`；
  - `bar.c`：执行 `Exec("../test/exec.noff")`，再 `Join(child)`，最后以子进程退出码退出。
- 在 `lab7-8/Makefile.local` 中改用 `../lab7-8` 目录下的头文件与实现。

## 4. 实现功能的原理

### (1) 为什么不能把 SpaceId 直接当 pid
如果直接把 `AddrSpace *` 作为进程号，会有几个问题：
- 用户程序看到的是地址值，不直观；
- 地址空间删除后，该标识立即悬空；
- 无法方便地建立父子进程关系和查询退出状态；
- `Join()` 需要一个稳定的整型索引访问进程控制块。

因此，本实验使用独立的 `pidMap` 分配 `pid`，并让 `pid` 作为 `processTable` 的索引。  
这样 `Join(pid)` 可以直接查询对应 PCB，得到：
- 该 pid 是否存在；
- 该进程是否是当前进程的子进程；
- 是否已经退出；
- 退出码是多少；
- 是否已经被其他线程 `Join` 过。

### (2) Exec 的工作流程
`Exec(filename)` 的核心流程如下：
1. 从用户空间拷贝出文件名字符串；
2. 用文件系统打开可执行文件；
3. 创建新的 PCB，并为子进程分配 pid；
4. 创建新的 `AddrSpace`，从位示图中分配空闲页帧；
5. 创建新的内核线程；
6. 将 `pid`、`space`、`thread` 绑定到 PCB 中；
7. 在线程入口中初始化寄存器和页表，调用 `machine->Run()` 开始运行用户程序；
8. 父进程立即返回子进程 pid。

由于每个子进程获得的是独立页帧集合，因此多个进程可以同时存在于物理内存中，只要总页数不超过 `NumPhysPages`。

### (3) Join 的工作流程
`Join(pid)` 的主要逻辑如下：
1. 检查 pid 合法性，不能为自己，也必须存在于进程表中；
2. 检查父子关系，保证只能等待自己的子进程；
3. 检查该子进程是否已经被别人 `Join` 过；
4. 若子进程尚未退出，则在 `joinSemaphore->P()` 上阻塞；
5. 子进程退出后，父进程被唤醒，读取 `exitStatus`；
6. 父进程取走退出码后，删除该 PCB 并回收 pid。

这里 `Join` 的同步核心是信号量。  
父进程等待时执行 `P()`；子进程退出时执行 `V()`，从而实现“一次退出，对应一次唤醒”。

### (4) Exit 的工作流程
当用户程序执行 `Exit(status)` 时，内核完成如下工作：
1. 根据当前线程中的 `processId` 找到 PCB；
2. 记录 `exited = TRUE` 与 `exitStatus = status`；
3. 输出进程退出信息，便于测试；
4. 清空 `machine->pageTable`；
5. 删除 `currentThread->space`，从而触发 `AddrSpace` 析构函数回收所有物理页帧；
6. `V()` 唤醒可能在 `Join()` 中等待的父进程；
7. 如果是最初由 `-x` 启动的根进程，则直接销毁 PCB；
8. 调用 `currentThread->Finish()` 结束对应内核线程。

### (5) Read/Write 的作用
为了让 `shell.noff` 正常工作，还需要最基本的控制台输入输出：
- `Read(buffer, size, ConsoleInput)`：从标准输入读字符，再写回用户缓冲区；
- `Write(buffer, size, ConsoleOutput)`：从用户缓冲区取出字符，输出到标准输出。

这样 `shell.c` 中：
```cpp
Read(&buffer[i], 1, input);
Write(prompt, 2, output);
newProc = Exec(buffer);
Join(newProc);
```
这一整套流程才能完整跑通。

## 5. 关键数据结构变化

### (1) PCB
本实验显式引入轻量级 PCB：
```cpp
struct ProcessControlBlock {
    bool inUse;
    int pid;
    int parentPid;
    Thread *thread;
    AddrSpace *space;
    Semaphore *joinSemaphore;
    bool exited;
    int exitStatus;
    bool joinConsumed;
};
```

### (2) 线程到进程的映射
在线程类中新增：
```cpp
int processId;
```

这样在 `ExceptionHandler()` 中处理 `Exit()`、`Join()` 等系统调用时，可以直接通过当前线程查到对应用户进程。

### (3) 物理帧位示图
在 `system.cc` 初始化：
```cpp
frameMap = new BitMap(NumPhysPages);
```

每一位表示一个物理页帧是否已被占用。  
`AddrSpace` 创建时调用 `Find()` 分配帧，销毁时调用 `Clear()` 回收帧。

## 6. 测试过程与结果

### (1) 编译
在 `code/lab7-8` 下执行：
```bash
make
```

在 `code/test` 下执行：
```bash
make
```

结果：
- `lab7-8/nachos` 编译链接成功；
- `test` 目录中的 `shell.noff`、`bar.noff`、`exec.noff` 编译成功；
- 编译过程中有 Nachos 原始代码已有的字符串常量告警，但不影响实验运行。

### (2) 测试 Exec/Join/Exit 主路径
执行：
```bash
cd code/lab7-8
./nachos -x ../test/bar.noff
```

`bar.noff` 的逻辑：
1. `Exec("../test/exec.noff")`
2. `Join(child)`
3. `Exit(status)`

`exec.noff` 的逻辑：
1. `Exit(7)`

运行结果观察到：
- 进程 0 和进程 1 分别打印了各自的页表；
- 进程 1 的物理页帧从 11 开始分配，没有覆盖进程 0；
- 内核输出：
```text
Process 1 exited with status 7
Process 0 exited with status 7
```

说明：
- `Exec()` 正确创建了新进程；
- `Join()` 正确等待到了子进程结束；
- 子进程退出码 7 被正确传回父进程；
- 物理页帧分配和回收逻辑正确。

### (3) 测试 shell.noff
执行：
```bash
cd code/lab7-8
printf '../test/exec.noff\n../test/halt.noff\n' | ./nachos -x ../test/shell.noff
```

测试过程：
1. `shell.noff` 先通过 `Read()` 读入 `../test/exec.noff`；
2. 调用 `Exec()` 创建子进程并 `Join()`；
3. 子进程 `exec.noff` 执行 `Exit(7)`；
4. `shell.noff` 再次读入 `../test/halt.noff`；
5. 新子进程执行 `Halt()`，系统正常停机。

观察结果：
- `shell` 能正确显示提示符 `--`；
- 能连续两次执行用户命令；
- 第一次命令对应的子进程正常退出并被 `Join`；
- 第二次命令执行 `Halt()` 后系统正常关闭。

说明：
- `Read()` / `Write()` 控制台系统调用有效；
- `shell.noff` 所依赖的 `Exec()` 和 `Join()` 逻辑工作正常；
- 多次创建子进程时，物理页帧可以重复回收再利用。

## 7. 实验结果总结
本实验完成了 Nachos 从“单用户进程装入器”到“支持基本多进程控制的用户程序系统”的关键扩展：
- 通过位示图管理物理空闲帧，解决了多个进程装入时相互覆盖的问题；
- 通过进程表与独立 pid 机制，使 `Exec/Join/Exit` 具备了可管理、可查询、可同步的基础；
- 通过在线程中保存 `processId`，建立了用户进程与内核线程之间的一一绑定关系；
- 通过 `Join()` 与信号量机制，实现了父子进程同步；
- 通过 `Exit()` 回收地址空间和页帧，完成了进程生命周期的闭环；
- 通过实现控制台 `Read/Write`，使 `shell.noff` 可以真实驱动多进程执行。

当前实现仍是实验性质的最小版本，后续还可以继续扩展：
- 完整的文件系统调用 `Open/Close/Create/Read/Write`；
- 更完善的 PCB 资源管理；
- 用户级 `Fork/Yield`；
- 更严格的异常处理与 EOF 处理；
- 进一步的虚拟内存与换页机制（实验 8）。
