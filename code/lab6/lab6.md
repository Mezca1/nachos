# os

## Page 124

118

第 7 章 Nachos 用户程序与系统调用（实验 6）
7.1 目的
为后续实验中实现系统调用 Exec()与 Exit()奠定基础
理解 Nachos 可执行文件的格式与结构；
掌握 Nachos 应用程序的编程语法，了解用户进程是如何通过系统调用与操作系
统内核进行交互的；
掌握如何利用交叉编译生成 Nachos 的可执行程序；
理解系统如何为应用程序创建进程，并启动进程；
理解如何将用户线程映射到核心线程，核心线程执行用户程序的原理与方法；
理解当前进程的页表是如何与CPU 使用的页表进行关联的；
7.2 任务
该实验将体验 Nachos 的用户程序、应用进程进程及 Nachos 系统调用的相关概
念；
理论上讲， 实验6、7、8 应该基于Nachos所实现的文件系统实现，系统调用Create、
Open、Read、Write、Close 及 Exec 应该对模拟盘 DISK 上的文件进行操作；
Nachos 实现的文件系统实现了两个版本，通过宏 FILESYS_STUB 与 FILESYS 进
行条件编译所产生的两个不同的实现 （参见../filesys/filesys.h）； 宏 FILESYS_STUB 实
现的文件操作直接利用 UNIX 所提供的系统调用实现，操作的不是硬盘 DISK 上的文
件；宏 FILESYS 实现的文件系统是通过 OpenFile 类对 DISK 上的文件进行操作（尽
管最终也是使用 UNIX 的系统调用实现）；
考察../userprog/makefile 与 makefile.local 的内容可以看出，实验 6、7、8 默认使
用的是 FILESYS_STUB 定义的相关实现，即不是对 DISK 上的文件进行操作，而是
直接对UNIX 文件进行操作；
如何设计进度比较慢，可以使用其默认设置（FILESYS_STUB），即从../test/目录
中加载Nachos 的应用程序并执行之。如果有时间，可以实现从Nachos 的硬盘中加载
Nachos 的应用程序并执行之。
（1）阅读../bin/noff.h，分析 Nachos 可执行程序.noff 文件的格式组成；
（2）阅读../test 目录下的几个Nachos 应用程序，理解 Nachos 应用程序的编程语
法，了解用户进程是如何通过系统调用与操作系统内核进行交互的；
（3）阅读../test/Makefile，掌握如何利用交叉编译生成 Nachos 的可执行程序；
（4）阅读../threads/main.cc，../userprog/ progtest.cc，根据对命令行参数-x 的处理
过程，理解系统如何为应用程序创建进程，并启动进程的；
（5）阅读../userprog/ progtest.cc，../threads/scheduler.cc（Run()），理解如何将用户
线程映射到核心线程，以及核心线程执行用户程序的原理与方法；

## Page 125

119

（6）阅读../userprog/ progtest.cc，../machine/translate.cc，理解当前进程的页表是
如何与 CPU 使用的页表进行关联的；
7.3 Nachos 应用程序与应用程序的加载
Nachos 是一个操作系统，可以运行 Nachos 应用程序。Nachos 的应用（用户）程
序采用类 C 语言语法，通过 Nachos 提供的系统调用进行编写。详情可参阅../test 目录
下的几个.c 文件。
由于 Nachos 模拟了一个执行 MIPS 指令的 CPU，因此需要将用户编写的 Nachos
应用程序编译成 MIPS 框架的可执行程序。
Nachos 提供了一个交叉编译程序 gcc-2.8.1-mips.tar.gz，可将 Nachos 用户编写的
应用程序编译成 MIPS 指令集的可执行程序，然后在 Nachos 中运行。其安装与使用
方法请参见实验一。
gcc MIPS 交叉编译器（gcc MIPS cross-compiler）将 Nachos 的应用程序编译成
COFF 格式的可执行文件，然后利用../test/coff2noff 将 COFF 格式的可执行程序转换
成Nachos CPU 可识别的 NOFF 可执行程序。
运行 Nachos 应用程序的方法：
（1）在../test 目录下运行 make，将该目下的几个现有的 Nachos 应用程序（.c 文
件）交叉编译，并转换成 Nachos 可执行的.noff 格式文件。
现有的几个应用程序：halt.c，matmult.c，shell.c，sort.c
（2）在../userprog 目录下运行 make 编译生成 Nachos 系统，键入命令./nachos -x
halt.noff 可让 Nachos 运行应用程序 halt.noff，参数-x 的作用是 Nachos 运行其应用程
序。
7.3.1 Nachos 应用程序与可执行程序
该实验中，你需要研究一下../test 目录中的Makefile 文件， 理解Nachos 生成Nachos
可执行程序的过程。目录../test 提供了 4 个示例程序（.c 文件） 。
可按下述步骤跟踪检查 Nachos 应用程序的启动与执行过程（以 halt.c 为例） ：
（1）在./test 目录中将文件 halt.c 的修改成：

#include “syscall.h”
int main()
{
   int i,j,k;
  k=3;
i=2;
j=i-1;
k=i-j+k;
Halt();
/* not reached*/
}
（2）在./test 目录中重新编译生成新的 halt

## Page 126

120

（3）在./test 目录中可以通过下述命令生成 halt.c 对应的汇编代码文件 halt.s；
    /usr/local/mips/bin/decstation-ultrix-gcc -I ../userprog -I ../threads -S halt.c
（4）研究一下 halt.s， 看看函数 main 的栈帧 （stack frame）是如何创建于撤销的，
编译程序将 C 程序中的语句编译成什么样的机器指令。
（5）进入目录../userprog
（a）运行 make 编译 Nachos 的内核
（b）如果../test 中指向../arch/unknown-i386-linux/bin/halt.noff 文件的符号链接
文件是 halt，则通过命令 nachos -x ../test/halt 运行 Nachos 的应用程序 halt
如果../test 中指向../arch/unknown-i386-linux/bin/halt.noff 文件的符号链接文件
是 halt.noff，则通过命令 nachos -x ../test/halt.noff 运行 Nachos 的应用程序 halt

你可以加上参数 -d m 输出显示 Nachos 模拟的 MIPS CPU 所执行的每条指
令，即
nachos -d m -x ../test/halt.noff,
还可以再加上参数-s，以输出每条指令执行后对应寄存器的状态，如
nachos -d m -s -x ../test/halt.noff,

你也可以利用 gdb 跟踪、理解Nachos 应用程序的启动与执行过程。
7.3.2 Nachos 可执行程序格式
阅读../bin/noff.h，分析 Nachos 可执行程序.noff 文件的格式组成；
7.3.3 页表的系统转储
在后续的设计任务中，需要在 Nachos 中运行多道程序，需要理解用户进程的创
建过程。
Nachos 中的进程是通过形成一个地址空间从线程演化而来的。
Nachos 的存储管理采用分页管理方式，在类 AddrSpace 中添加成员函数 Print()，
在为一个应用程序新建一个地址空间后调用该函数，输出该程序的页表（页面与帧的
映射关系） ，显示信息有助于后续程序的调试与开发。

void AddrSpace::Print() {

printf("page table dump:  %d pages  in total \n", numPages);
printf("=============================\n");
printf("\tVirtPage, \tPhysPage\n");

for (int i=0; i < numPages;  i++) {
printf("\t %d, \t\t%d\n", pageTable[i].virtualPage, pageTable[i].physicalPage);
}
printf("============================================\n\n");
}

## Page 127

121

如在../userprog/ progtest.cc 的 void StartProcess(char *filename) 中，当为一个应用
程序新建一个空间后，调用 Print()，输出页表信息。

void StartProcess(char *filename)
{
    OpenFile *executable = fileSystem->Open(filename);
    AddrSpace *space;
    if (executable == NULL) {
  printf("Unable to open file %s\n", filename);
  return;
    }
    space = new AddrSpace(executable);
    currentThread->space = space;
space->Print();            //输出该作业的页表信息
    delete executable;   // close file

    space->InitRegisters();  // set the initial register values
    space->RestoreState();  // load page table register

    machine->Run();   // jump to the user progam
    ASSERT(FALSE);  // machine->Run never returns;
             // the address space exits
             // by doing the syscall "exit"
}

在../userprog 中运行 nachos -x ../test/halt.noff，从输出结果中可以看看程序
halt.noff 的页面与帧（虚页与实页）的对应关系，以及Nachos 为该程序分配的实
页数（Nachos 为该程序分配了11 个实页）。
7.3.4 应用程序进程的创建与启动
阅读../userprog/ progtest.cc 的void StartProcess(char *filename)函数：
（1）理解 Nachos 为应用程序创建进程的过程；
（2）理解系统为用户进程分配内存空间、建立页表的过程，分析目前的处理方
法存在的问题？
（3）理解应用进程如何映射到一个核心线程；
（4）如何启动主进程（父进程）；
（5）理解当前进程的页表是如何与 CPU 使用的页表进行关联的
（6）思考如何在父进程中创建子进程，实现多进程机制；
（7）思考进程退出要完成的工作有哪些？
7.3.5 分配更大的地址空间

我们的用户程序有时需要系统为其分配更大的地址空间，方法之一就是在程序中

## Page 128

122

定义一个静态数组。例如在用户程序 halt.c 定义了一个大小为 40 个元素的静态整型
数组，运行时系统为其分配相应的地址空间，大小为 12 个页面。

#include “syscall.h”
static int a[40];
int
main()
{
   Halt();
.*/  not reached */
}
7.4 几点注记
7.4.1 Nachos 可执行程序的结构
Nachos 的应用程序是作者自己定义的一种文件类型，文件头部分结构相对简单，
编程方便。
分析../test/Makefile 可以看出，首先利用交叉编译器提供的 gcc、as、ld（注：不
是通常的 gcc 等）等工具将 nachos 应用程序 .c 编译链接 成,coff 文件，然后利
用../bin/arch/unknown-i386-linux/bin/coff2noff 将 coff 文件转变成 noff 文件，简单的可
执行文件头结构便于程序实现（参见 AddrSpace:: AddrSpace()中将程序装入主存，并
设置PC 的值部分代码）。
NOFF 文件头结构如下（参见../bin/arch/unknown-i386-linux/bin/noff.h）：

#define NOFFMAGIC 0xbadfad  /* magic number denoting Nachos object code file */

typedef struct segment {
  int virtualAddr;  /* location of segment in virt addr space */  //progtam entry
  int inFileAddr;  /* location of segment in this file */
  int size;   /* size of segment */
} Segment;

typedef struct noffHeader {
   int noffMagic;      /* should be NOFFMAGIC */
   Segment code;      /* executable code segment */
   Segment initData;  /* initialized data segment */
   Segment uninitData;  /* uninitialized data segment */
/* should be zero'ed before use */
} NoffHeader;

具体内容可自己分析；可阅读../bin/arch/unknown-i386-linux/bin/coff2noff.cc 详细
理解COFF 文件与 NOFF 文件的格式；

## Page 129

123

可以看出，文件头给出了每个段的大小，在文件中的开始位置，以及程序的入口
地址等信息；
AddrSpace 的构造函数在将 NOFF 文件装入内存之前，先打开该文件，读入文件
头，然后根据文件头信息确定程序所占用的空间，将相应的段装入内存，将程序的入
口地址，给PC 赋值。
7.4.2 页表
将应用程序装入内存后，页表实现了虚页与实页（帧）的对应关系，系统根据页
表实现存储保护，页面置换算法根据页表信息进行页面置换等操作；

Nachos 使用的页表结构如下：（参见../machine/translate.h）
class TranslationEntry {
  public:
    int virtualPage;   // The page number in virtual memory.
    int physicalPage;   // The page number in real memory (relative to the
           //  start of "mainMemory"
    bool valid;        // If this bit is set, the translation is ignored.
           // (In other words, the entry hasn't been initialized.)
    bool readOnly; // If this bit is set, the user program is not allowed
           // to modify the contents of the page.
    bool use;         // This bit is set by the hardware every time the
//  page is referenced or modified.
    bool dirty;        // This bit is set by the hardware every time the  page is modified.
};

7.4.3 用户进程的创建与启动
Nachos 的参数 -x （ nachos -x filename ）调用 ../userprog/ progtest.cc 的
StartProcess(char *filename)函数，为用户程序创建 filename 创建相应的进程，并启动
该进程的执行。
系统要运行一个应用程序，需要为该程序创建一个用户进程，为程序分配内存空
间，将用户程序（代码段与数据段，数据段包括初始化的全局变量与未初始化的全局
变量， 以及静态变量）装入所分配的内存空间， 创建相应的页表， 建立虚页与实页（帧）
的映射关系；（参见 AddressSpace:: AddressSpace()）；
然后将用户进程映射到一个核心线程；（参见 StartProcess() in progtest.cc）
为使该核心线程能够执行用户进程的代码，需要核心在调度执行该线程时，根据
用户进程的页表读取用户进程指令；因此需要将用户页表首地址传递给核心的地址变
换机构；（machine.h 中维护一个 pageTable 指针，指向当前正在 运行的 Nachos 应用
进程的页表）
Instruction 类封装了一条 Nachos 机器指令（参见 Machine 类）；
machine::ReadMem(registers[PCReg], 4, &raw))（在 translate.cc 中实现），实现读内
存操作。当对内存进行读写时，MMU 需要进行虚实地址变换，并实现存储保护，还

## Page 130

124

需要维护 TLB 。 machine::ReadMem() 调用了 Machine::Translate() （参
见../machine/translate.cc） ， 实现存储保护并对虚实地址进行转换（Machine::Translate()，
然后根据转换后的物理地址从内存中读出一条指令；
Machine::OneInstruction(Instruction *instr)（../machine/mipssim.cc 中实现），对通过
machine::ReadMem(registers[PCReg], 4, &raw))读出的指令进行译码并根据指令规定的
操作执行该条指令；
machine::Run() （ ./machine/mipssim.cc 中 实现 ） 循 环 调 用
Machine::OneInstruction(Instruction *instr)执行程序指令，直到程序退出或遇到一个异
常；
因此，需要将用户进程的页表传递给 Machine 类维护的页表，才能执行用户程序
指令；
AddrSpace::RestoreState() 将用户进程的页表传递给 Machine 类，该页表在为用户
进程分配地址空间时创建（参见AddressSpace 构造函数）；
为便于上下文切换时保存与恢复寄存器状态，Nachos 设置了两组寄存器， 一组是
CPU 使用的寄存器 int registers[NumTotalRegs]（参见 Machine 类 in Machine.h），用于
保存执行完一条机器指令时该指令的执行状态；另一组是运行用户程序时使用的用户
寄存器int userRegisters[NumTotalRegs]，用户保存执行完一条用户程序指令后的寄存
器状态（参见 Thread.h）；
由于 CPU 只有一个（系统初始化时创建了一个 CPU），因此 CPU 寄存器也只有
一套；而每个核心线程都可能执行用户程序（一个用户进程至少需要映射到一个核心
线程）， 因此每个核心线程都需要维护一套用户寄存器 userRegisters[]，因此 Nachos 为
每个核心线程设置了一组用户寄存器，用于保存与恢复相应的用户程序指令的执行状
态；
当用户进程进行上下文切换时（实质上是执行用户进程的核心线程发生上下文切
换），将老进程的 CPU 的寄存器状态保存到用户寄存器 userRegisters[]中，并将新用户
进程的寄存器状态恢复到 CPU 的寄存器中，以便CPU 能够继续执行上次被中断的用
户程序；参见 Scheduler::Run()中核心进程切换时对 CPU 寄存器与用户寄存器的保存
与恢复；
考察 progtest.cc 中的函数 StartProcess(char *filename)的代码，分析系统为应用程
序创建进程与启动进程的过程。

StartProcess(char *filename)   // filename：应用程序文件名，如../test/halt.noff
{
    OpenFile *executable = fileSystem->Open(filename);
    AddrSpace *space;
    if (executable == NULL) {
    printf("Unable to open file %s\n", filename);
    return;
    }
    space = new AddrSpace(executable);
    currentThread->space = space;

## Page 131

125

    delete executable;   // close file

    space->InitRegisters();  // set the initial register values
    space->RestoreState();  // load page table register
    machine->Run();   // jump to the user progam
    ASSERT(FALSE);   // machine->Run never returns;
     // the address space exits by doing the syscall "exit"
}

语句 space = new AddrSpace(executable)为应用程序 filename 分配内存空间并将其
装入所分配的内存空间中，然后建立页表，并建立虚页与实页（帧）的映射关系；
这时 space 就是该进程的标识，这里并没有像 UNIX 中为每个进程分配一个进程
号（pid，Nachos 中称为 SpaceId），你自己可以为进程分配一个 pid，并建立 pid 与 space
的映射关系，以后通过 pid 标识该进程；
语句 currentThread->space = space 将该进程映射到一个核心进程；对于第一个用
户进程，映射到核心的主线程”main”，即 currentThread 指向主线程；
线程维护一个私有变量 AddrSpace *space ，Thread 类的构造函数中， 设置
space=NULL；当该线程与一个应用进程捆绑后，space 指向系统为该进程所分配的内
存空间，以便被调度时执行该进程所对应的应用程序；
语句 space->InitRegisters()初始化CPU 的寄存器，包括数据寄存器、PC 以及栈指
针等；
其中由于 Nachos 将应用程序的可执行文件转变为.noff 格式时，将程序的入口地
址设置为0，因此，应用进程从虚地址0 开始执行，因此 PC=0；
系统为应用程序栈分配了 1KB 的空间，将栈顶指针初始化为应用程序空间的尾
部（向上生长），为防止发生偶然访问到程序地址空间外部，将栈指针从底部向上偏
移了16 字节（这是个实现问题）；
语句 space->RestoreState()看似是恢复用户寄存器的内容， 但这里只是将用户进程
的页表传递给系统核心（Machine 类），以便 CPU 能从用户进程的地址空间中读取应
用程序指令；
CPU 的寄存器状态被设置后，就开始用户进程的执行；Machine::Run()从程序入
口开始，完成取指令、译码、执行的过程，直到进程遇到 Exit()语句或者异常才退出；
对于一个真正的操作系统，理论上讲，不应该创建进程后立刻执行，而应该将进
程放入就绪队列，等待进程的调度；
Nachos 目前不支持多进程，
在应用程序执行过程中，如果与应用进程所关联的核心线程发生上下文切换，则
引起用户进程的上下文切换；
7.4.4 PCB
核心线程 不需要单独分配内存 ；利用 Thread::Fork()创建的线程， 只需调用
Thread::StackAllocate() 为其 分配栈空间， 在几个 CPU 寄存器 中设置 线程入口
ThreadRoot()，线程的执行体，以及线程知悉结束时需要做的工作（线程结束时调用

## Page 132

126

Thread::Finish()）；
而应用程序运行时，需要为其创建一个用户进程，为程序分配内存空间，将用户
程序（代码段与数据段，数据段包括初始化的全局变量与未初始化的全局变量，以及
静态变量）装入所分配的内存空间，创建相应的页表，建立虚页与实页（帧）的映射
关系； （参见AddressSpace:: AddressSpace()）；
理论上讲，系统应该首先为应用程序分配一个 PCB，存放应用程序进程的相应信
息；
进程号 pid 可以是 PCB 数组的索引号；
根据应用程序的文件头计算所需的实页数（帧数），根据内存的使用情况为其分
配足够的空闲帧（不一定是连续的帧），将应用程序的代码与数据读入内存所分配的
帧中，创建页表，建立虚页与实页的映射关系；
还要为应用程序分配栈与堆；
还应该在 PCB 中建立打开文件的列表，列表的索引即为文件描述符；
最后将 pid、页表位置、栈位置及堆位置等信息记录在 PCB 中，在 PCB 中建立三
个标准设备的映射关系，并记录进程与线程的映射关系，以及进程的上下文等；
目前 Nachos 实现的比较简单，没有显式地定义 PCB（AddrSpace 类体现了 PCB
的概念，但信息不是很完整），而是将进程的信息分散到相应的类对象中；例如利用
所分配内存空间的对象指针标识一个进程，该对象中含有进程的页表、栈指针、与核
心线程的映射等信息；
进程的上下文保存在核心线程中，当一个线程被调度执行后，依据线程所保存的
进程上下文中执行所对应的用户进程；
同时，进程被创建后不应立即执行，应该将程序入口等记录到 PCB 中，一旦相应
的核心线程引起调度，就从 PCB 中获取所需的信息执行该进程；
7.4.5 用户线程映射到核心线程
在实现系统调用 Fork()之前，Nachos 不支持用户多线程机制（可以认为只有一个
线程， 否则无法建立进程与核心线程的映射关系） ； 要求系统调用 Fork()实现在同一个
用户空间中创建多个用户线程。并建立用户线程与核心线程之间的映射，映射关系最
简单的就是One to One 模型；
7.4.6 线程调度算法
目前 Nachos 默认的线程调度算法是 FCFS，当然，你可以利用 Thread::Yield()模
拟抢先机制； 如果运行时加上-rs 参数，nachos -rs random-seeds，可以实现轮转法 （RR）
线程调度，参见../thread/system.cc 中 Initilize()函数初始化 Nachos 内核时对参数-rs 的
处理。
