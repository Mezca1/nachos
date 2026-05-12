# os

## Page 133

127

第 8 章 地址空间的扩展（实验 7）
8.1 目的
通过考察系统加载应用程序过程，如何为其分配内存空间、创建页表并建立
虚页与实页帧的映射关系，理解 Nachos 的内存管理方法；
理解如何系统对空闲帧的管理；
理解如何加载另一个应用程序并为其分配地址空间，以支持多进程机制；
理解进程的 pid；
理解进程退出所要完成的工作；
8.2 任务
该实验与下一个实验（实验 8）可在目录../lab7-8 中完成，参照实验 2 介绍
的方法将该实验中需要修改的模块、头文件，以及依赖这些头文件的模块复制到
该目录中。
如将需要的模块从../userprog 目录复制到该目录中，还需要复制 arch 目录及
其子目录、Makefile、Makefile.local 等文件，并对Makefile 及 Makefile.local 做相
应的修改。
需要注意的是，code/test/Makefile 第75 行有 INCDIR =-I../userprog -I../threads，
意味着在/code/test 中运行 make，使用了目录userprog 与 threads 中的头文件。例
如汇编start.s 时使用了 userprog/syscall.h，而不是 lab7-8/syscall.h。
如果要使用lab7-8 中的头文件，需要将code/test/Makefile 第75 行的 INCDIR
=-I../userprog -I../threads 修改成 INCDIR =-I../lab7-8 -I../threads。

该实验中，你需要完成：
（1）阅读../prog/protest.cc， 深入理解 Nachos 创建应用程序进程的详细过程
（2）阅读理解类 AddrSpace，然后对其进行修改，使 Nachos 能够支持多进
程机制，允许 Nachos 同时运行多个用户线程；
（3）在类 AddrSpace 中添加完善 Print()函数（在实验 6 中已经给出）
（4）在类AddrSpace 中实例化类Bitmap 的一个全局对象，用于管理空闲帧；
（5）如果将 SpaceId 直接作为进程号 Pid 是否合适？如果感觉不是很合适，
应该如何为进程分配相应的 pid？
（6） 为实现Join(pid)， 考虑如何在该进程相关联的核心线程中保存进程号；
（7）根据进程创建时系统为其所做的工作，考虑进程退出时应该做哪些工
作；
（8）考虑系统调用 Exec()与Exit()的设计实现方案；

## Page 134

128

（9 ）拓展：可以 进一步 考虑 如何添加自己所需要的系统调用 ，
即../userprog/syscall.h中没有定义的系统调用， 如Time， 以获取当前的系统时间。
8.2 背景知识
假设我们希望在一个 Nachos 应用程序中通过系统调用 Exec()装入并执
行另一个 Nachos 应用程序../test/exec.noff，代码如下：
程序../test/bar.noff 的代码如下：
#include “syscall.h”
int
main()
{
  Exec(“../test/exec.noff”);
Halt();
}
其中../test/exec.noff 程序的代码如下：
#include “syscall.h”
int
main()
{
Halt();
}

即当程序../test/bar.noff 执行到语句  Exec(“../test/exec.noff”)时，系统需
要将../test/exec.noff 装入到内存，为其分配内存空间并执行它，遗憾的是目
前 Nachos 无法实现上述功能。

考察 下述 AddrSapce 的构造方法 AddrSpace::AddrSpace(OpenFile
*executable)中的程序片段：

// first, set up the translation
    pageTable = new TranslationEntry[numPages];
    for (i = 0; i < numPages; i++) {
 pageTable[i].virtualPage = i; // for now, virtual page # = phys page #
 pageTable[i].physicalPage = i;
 pageTable[i].valid = TRUE;
 pageTable[i].use = FALSE;
 pageTable[i].dirty = FALSE;
 pageTable[i].readOnly = FALSE;  // if the code segment was entirely on
        // a separate page, we could set its

## Page 135

129

        // pages to be read-only

可以看出，目前实现的 Nachos 系统，当加载一个应用程序并为其分配
内存时，总是将程序的第 0 号页面分配到内存的第 0 号帧，第 1 号页面分配
到内存的第 1 号帧，…，以此类推。
因此，Nachos 在运行其应用程序../test/bar.noff 时，内存从的第 0 号开始
的 几 个 帧 已 经分配 给程序 ../test/bar.noff ， 如果执行 到 语句
Exec(“../test/exec.noff”)加载../test/exec.noff 时，Nachos 仍然将从第 0 号开始
的几个帧分配给../test/exec.noff，导致系统为../test/bar.noff 所分配的内存空间
被../test/exec.noff 覆盖，程序显然无法正确执行。

8.3 Bitmap Class
该实验 的任务涉及到 ../userprog 目录 下的 bitmap 类。 请阅读并理
解../userprog/bitmap.h 与../userprog/bitmap.cc，然后确定如何使用它们。
思考如何利用位示图对内存的空闲帧进行管理；
