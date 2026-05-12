# os

## Page 60

54

第 3 章 Nachos 的 Makefiles（实验 2）
3.1 目的与任务
该实验在目录 lab2 中完成。
（1）熟悉 Nachos 的 makefiles 的结构；
（2）熟悉如何在几个 lab 文件目录中构造相应的 Nachos 系统；

3.2  Nachos 的 Makefile 文件
Nachos 源代码中每个子目录下一般都有 Makefile 与 Makefile.local 两个工程
文件，用于编译生成具备相应功能的 Nachos 系统。例如基于 code/threads 目录下
的这两个 makefile 文件，可以生成一个 Nachos 的最小内核，包含Nachos 线程的
创建、调度、撤销等功能；基于 code/filesys 目录下的两个 makefile 文件，可以生
成包含文件系统的 Nachos 内核。
code/目录下有两个 makefile 文件：Makefile.common 与 Makefile.dep，包含
编译、链接 Nachos 系统所需工程文件的公共设置，被其它下子目录中的 Makefile
与 Makefile.local 所共享（Makefile 中利用语句 include ../Makefile.common 包含
Makefile.common，Makefile.common 中又包含 Makefile.dep）
Nachos 的 makefile 文件结构大致如下：

../code/Makefile.common
/Makefile.dep
|
|
/threads/Makefile
/Makefile.local
|
|
/filesys/Makefile
/Makefile.local
|
|
..

3.2.1 code/下子目录中的 Makefile 文件
在终端下进入相应目录，利用 make 或 make all 命令，可依据该目录下的
Makefile 文件生成包含相应功能的 Nachos 可执行程序。
每个子目录下的 Makefile 文件的内容主要包括下述两条语句：

## Page 61

55

include Makefile.local
include ../Makefile.common

将相应目录下的工程文件 Makefile.local 与 code 目录下的公共工程文件
Makefile.common 包含到每个目录下的 Makefile 文件中。
3.2.2 各子目录中的 Makefile.local 文件
该文件的作用主要是在相应目录中编译 Nachos 时，对编译、链接及运行时
所使用的参数或宏进行定义。
Makefile.local 一般包括下述三个变量：
• CCFILES：指明在该目录下生成 Nachos 时所涉及到的 C++源文件，即要
编译哪些 C++源文件。
• INCPATH：指明所涉及的 C++源程序中的头文件(.h 文件)所在的路径，以
便利用 g++进行编译链接时通过这路径查找这些头文件。
需要注意的是，编译程序根据 INCPATH中设置的路径顺序依次查找要编译
的头文件，因此，这里设置的路径顺序至关重要。例如code/threads/Makefile.local
中，INCPATH +=  -I../threads -I../machine，这里编译程序首先查找路径../threads
中涉及到的头文件，如果找不到，继续在路径../machine 中查找，以此类推。
• DEFINES：传递给 g++的一些 标号或者宏 （g++的编译参数）。例如
code/threads 下的 Makefile.local 中的语句 DEFINES += -DTHREADS，这里
DTHREADS 的作用相当于在该目录的 C++程序（如 main.cc）中定义了一个宏
THREADS，等价于宏定义语句#deffine THREADS，说明 THREADS 被定义过，
供条件编译时使用。 例如在code/threads 目录中的 main.cc 中， 条件编译语句#ifdef
THREADS ThreadTest(); #endif ，如果宏 THREAD 被定义过，则编译函数
ThreadTest()，否则不编译它。
注 1：INCPATH 与 DEFINES 赋值时使用”+=”而不是”=”，如 DEFINES +=
-DTHREADS，表示将参数 DTHREADS 添加到字符串 DEFINES 的尾部。
注 2：考察 code 目录下的公共工程文件 Makefile.common 中大约第 57 行的
语句： CFLAGS = -g -Wall -Wshadow $(INCPATH) $(DEFINES) $(HOST) -
DCHANGED。其中，变量CFLAGS 是 g++编译 Nachos 时所使用的编译参数，参
见 Makefile.common 中的第 100 行语句$(CC) $(CFLAGS) -c -o $@ $< ，其中的
$(CC）又引用了 code/Makefile.dep 中第 20 行所定义的编译器 CC = g++ -m32。
从语句 CFLAGS = -g -Wall -Wshadow $(INCPATH) $(DEFINES) $(HOST) -
DCHANGED 中可以看出，这里 使用$(INCPATH) $(DEFINES)将相应子目录
Makefile.local 中定义的变量INCPATH与DEFINES 的值包含进变量CFLAGS中。
因此，在不同的目录中编译 Nachos 系统时，编译程序会根据相应目录中
Makefile.local 的配置生成不同的 Nachos 运行程序。
注 3：Makefile.local 中变量 CCFILES 的使用参见 code/Makefile.commom 第
130 行语句 cc_dfiles = $(CCFILES:%.cc=$(depends_dir)/%.d)。

## Page 62

56

3.2.3 code/目录下的 Makefile.dep 文件
目前 Nachos 可以在四种操作系统平台上进行编译，code/threads/arch 目录下
的四个子目录分别对应着四个平台（也可添加其它目录，如 code/filesys/arch 目
录）。其中，Ubuntu 使用的目录是code/threads/arch/unknown-i386-linux.
Code/目录下的文件 Makefile.common 包含 Makefile.dep。Makefile.dep 文件
根据你安装 Nachos 时所使用的操作系统环境，定义一些相应的宏，供 g 编译链
接使用。
Makefile.dep 中，首先利用语句
CC = g++
LD = g++
AS = as
指明所使用的编译程序、汇编程序以及链接程序。
若在 64 位环境中编译 Nachos，还应该设置支持 32 位 Nachos 的参数，如下
所示。
CC = g++ -m32
LD = g++ -m32
AS = as --32

然后利用语句 uname = $(shell uname) 获取安装 Nachos 所使用的操作系统平
台。如在 Ubuntu 的一个命令终端中运行 uname，将会输出“Linux”，可在 uname
= $(shell uname)后添加语句$(info $(uname))或$(warning $(uname))查看变量uname
的内容，然后利用语句 ifeq ($(uname),xxxx)根据所使用的平台定义相应的宏，为
g++所使用（xxxx 是相应的平台名，如Linux）。
如 Ubuntu 平台：
uname = $(shell uname)
$(info $(uname))      #输出变量uname 的内容
#Ubuntu 平台输出uname 的内容为”Linux”

Makefile.dep 中大约第28 行开始，关于Ubuntu 等类Linux 平台的宏定义如下：

# 386, 386BSD Unix, or NetBSD Unix (available via anon ftp
# from agate.berkeley.edu)
ifeq ($(uname),Linux)
HOST_LINUX=-linux
HOST = -DHOST_i386 -DHOST_LINUX
CPP=/lib/cpp
CPPFLAGS = $(INCDIR) -D HOST_i386 -D HOST_LINUX
arch = unknown-i386-linux
ifdef MAKEFILE_TEST
#GCCDIR = /usr/local/nachos/bin/decstation-ultrix-
GCCDIR = /usr/local/mips/bin/decstation-ultrix-
LDFLAGS = -T script -N

## Page 63

57

ASFLAGS = -mips2
endif
endif

从中可以看出，这些宏主要包括： HOST, arch, CPP, CPPFLAGS, GCCDIR,
LDFLAGS 以及 ASFLAGS。
其中，GCCDIR 给出 gcc mips 交叉编译器所在的路径及其前缀，从中可以看
出我们需要将 mips 交叉编译器编译器需要安装到/usr/local/目录的原因。
根据上述操作系统平台所依赖的宏（变量），在 Makefile.dep 文件的最后几
行，给出了 makefile.common 所使用的几个宏（g++使用）：

arch_dir = arch/$(arch)
obj_dir = $(arch_dir)/objects
bin_dir = $(arch_dir)/bin
depends_dir = $(arch_dir)/depends

code/目录下的几个子目录下有个 arch 目录。如 code\threads\arch，该目录下
又有四个子目录：dec-alpha-osf/、dec-mips-ultrix/、sun-sparc-sunos/及unknown-i386-
linux/，分别对应所使用的操作系统平台。每个目录下又有 3 个子目录：bin/、
depends/及 objects/，分别存放编译链接 Nachos 时所产生的 Nachos 可执行文件
（nachos）、依赖文件（dependence files，形如xxxx.d）以及目标文件（object files,
形如 xxx.o）。
如果我们使用的操作系统是Ubuntu（Linux 系统），使用的是 arch/unknown-
i386-linux/目录。也就是说，利用 make 命令生成的 Nachos 可执行程序会放在
arch/unknown-i386-linux/bin 中，即 arch/unknown-i386-linux/bin/nachos，然后
Makefile.common 中利用 ln 命令在 code/ 子目录下建立一个 可执行文件
arch/unknown-i386-linux/bin/nachos 的链接文件 nachos，如在 code/threads/目录
下会有一个符号链接文件 nachos， 指向文件 arch/unknown-i386-linux/bin/nachos。
3.2.4 code/目录下的 Makefile.commom 文件
在这些 makefile 文件中，最复杂的是 Makefile.common 文件，它定义了编译
链接生成一个完整的 Nachos 可执行文件所需要的所有规则。
文件 Makefile.common 首先利用 inlcude 语句把文件 Makefile.dep 包含进去
（include ../Makefile.dep ），然后利用 vpath 定义了一些编译时查找相关文件的路
径，如：
vpath %.cc  ../network:../filesys:../vm:../userprog:../threads:../machine
vpath %.h   ../network:../filesys:../vm:../userprog:../threads:../machine
vpath %.s   ../network:../filesys:../vm:../userprog:../threads:../machine
当利用 make 命令编译生成 Nachos 系统时， 如果在当前目录下找不到相应的
文件，会在 vpath 给出的路径中查找这些文件。
实验中，若在一个目录中（如 code/lab3/）生成 Nachos 系统时，如果只是使

## Page 64

58

用涉及到的文件而不需要修改它们（如.cc、.c 或.h 文件），则不需要将这些文件
复制到 code/lab3/中，可以用 vpath 设置指向这些文件的路径，make 命令会依据
vpath 的设置自动查找这些文件。
语句 CFLAGS = -g -Wall -Wshadow $(INCPATH) $(DEFINES) $(HOST) -
DCHANGED 定义了 g++使用的参数。
下述语句给出了生成Nachos 系统所需要产生的的目标文件名（object files）、
可执行文件名以及它们的存放路径。
s_ofiles = $(SFILES:%.s=$(obj_dir)/%.o)
c_ofiles = $(CFILES:%.c=$(obj_dir)/%.o)
cc_ofiles = $(CCFILES:%.cc=$(obj_dir)/%.o)

ofiles = $(cc_ofiles) $(c_ofiles) $(s_ofiles)
program = $(bin_dir)/nachos
利用语句$(warning $(bin_dir))可以查看（宏）变量 bin_dir 的值，Ubuntu 环境
下，该值应该是 arch/unknown-i386-linux/bin/。
下述语句可链接生成 Nachos 的可执行文件 nachos（在 arch/unknown-i386-
linux/bin/目录下，即 arch/unknown-i386-linux/bin/nachos），并在当前目录下建立
一个指向该文件的符号链接文件 nachos。其中，%是一个通配符，可以匹配任意
的非空字符串，自动化变量$@指的是目标文件名（最终要生成的可执行程序，如
nachos），$^指的是所有依赖文件，$<指的是第一个搜索到的依赖文件。（如）
$(program): $(ofiles)
$(bin_dir)/% :
 @echo ">>> Linking" $@ "<<<"
 $(LD) $^ $(LDFLAGS) -o $@
 ln -sf $@ $(notdir $@)    #在当前目录下建立文件
# arch/unknown-i386-linux/bin/nacho 的符号链接文件。
在当前目录下打开一个终端，输入./nachos，可执行生成的 nachos 系统，而
不必到目录 arch/unknown-i386-linux/bin/下去执行它。

下述语句依据 C++源程序生成相应的 object 文件（.o 文件），存放 在
arch/unknown-i386-linux/objects 目录中。

$(obj_dir)/%.o: %.cc
 @echo ">>> Compiling" $< "<<<"
 $(CC) $(CFLAGS) -c -o $@ $<
下述语句依据 C 源程序生成相应的 object 文件（.o 文件），存放在
arch/unknown-i386-linux/objects 目录中。
$(obj_dir)/%.o: %.c
 @echo ">>> Compiling" $< "<<<"
 $(CC) $(CFLAGS) -c -o $@ $<
下述 语句依据 汇编 程序生成相应的 object 文件（ .o 文件） ，存放在
arch/unknown-i386-linux/objects 目录中。

## Page 65

59

$(obj_dir)/%.o: %.s
 @echo ">>> Assembling" $< "<<<"
 $(CPP) $(CPPFLAGS) $< > $(obj_dir)/tmp.s
 $(AS) -o $@ $(obj_dir)/tmp.s
 rm $(obj_dir)/tmp.s

下述语句依据 .cc 文件 本身以及相关的 头文件（ .h）文件生成相应的
dependence 文件（.d 文件） ，存放在arch/unknown-i386-linux/ depends 目录中。
其中，g++参数-MM 自动寻找源文件（.cc 文件）直接或间接关联的头文件（包括
系统头文件，如果希望不包括头文件，可用参数-M），并生成相应的依赖关系文
件（.d），即 g++自动维护源文件与头文件之间的关联关系，不需要用户去指定，
以防止用户的疏忽而漏掉关联的头文件。
s_dfiles = $(SFILES:%.s=$(depends_dir)/%.d)
c_dfiles = $(CFILES:%.c=$(depends_dir)/%.d)
cc_dfiles = $(CCFILES:%.cc=$(depends_dir)/%.d)

dfiles = $(cc_dfiles) $(c_dfiles) $(s_dfiles)

$(depends_dir)/%.d: %.cc
 @echo ">>> Building dependency file for " $< "<<<"
 @$(SHELL) -ec '$(CC) -MM $(CFLAGS) $< \
 | sed '\''s@$*.o[ ]*:@$(depends_dir)/$(notdir $@) $(obj_dir)/&@g'\'' > $@'

下述语句依据.c 文件本身以及相关的.h 文件生成相应的 dependence 文件 （.d
文件） ，存放在arch/unknown-i386-linux/ depends 目录中。
$(depends_dir)/%.d: %.c
 @echo ">>> Building dependency file for" $< "<<<"
 @$(SHELL) -ec '$(CC) -MM $(CFLAGS) $< \
 | sed '\''s@$*.o[ ]*:@$(depends_dir)/$(notdir $@) $(obj_dir)/&@g'\'' > $@'

下述语句依据.s 文件本身以及相关的.h 文件生成相应的 dependence 文件 （.d
文件） ，存放在arch/unknown-i386-linux/ depends 目录中。

$(depends_dir)/%.d: %.s
 @echo ">>> Building dependency file for" $< "<<<"
 @$(SHELL) -ec '$(CPP) -MM $(CPPFLAGS) $< \
 | sed '\''s@$*.o[ ]*:@$(depends_dir)/$(notdir $@) $(obj_dir)/&@g'\'' > $@'

语句 include $(dfiles)将所有创建的.d 文件包括进 makefile.common 中，其目
的是通知 g++，当$(dfiles)中的任何一个.d 文件所依赖的源文件（.cc、.c、.s 文件）
以及与其相关的头文件（.h 文件）被修改后，.d 文件需要重新编译，相应的.o 文
件以及最终的可执行文件也需要重新编译生成。
这样做的目的是无论是源文件还是关联的 .h 文件有更新，都会对源文件进

## Page 66

60

行重新编生成新的目标文件。

关于 makefile 更多的内容请参考 Nachos_Introduction.pdf.中 Lab2 的相关内
容。

3.2.5 在其它目录中修改 Nachos 代码并生成修改后的 Nachos 系统
在目录 code/threads、code/filesys、code/userprog 及目录 code/monitor 所对应
的终端运行 make 命令所编译生成功能的 Nachos 系统功能也有所不同。
理论上讲，对于 lab1 与 lab2，可在 code/threads 下完成；对于 lab3，可在
code/monitor 下完成；对于 lab4 与 lab5，可在 code/ filesys 下完成；对于 lab6、
lab7 与 lab8，可在 code/ userprog 下完成。
我们课程设计的任务是要求你在阅读、理解 Nachos 代码的基础上，扩展修
改 Nachos 的功能。因此，需要对 Nachos 现有的源代码做一定的修改，但最好不
要在相应目录中直接修改其中的源文件，以免导致 Nachos 工作不正常。
为便于你的设计修改工作，在 code 目录下设计了几个工作目录 lab2、lab3、
lab5 及 lab7-8，在做相应的 lab 所规定的任务时，你可以将要修改的文件复制到
这些目录下，然后在这些目录下利用 make 命令生成相应的 Nachos 系统，来测试
你的工作。
这就需要在这些工作目录下 不仅包括要修改的源文件，还要 建立正确的
Makefile 文件及 Makefile.local 文件。
例如，如果在 lab2 中需要修改 code/threads 目录下的类 scheduler.cc，然后根
据你对scheduler.cc 的修改生成一个新的Nachos 系统以测试你的修改是否符合要
求，可以将文件 scheduler.h 与 scheduler.cc 从 code/threads 目录复制到目录 lab2
中进行修改，而不要直接修改code/threads 中的两个文件。
首先将目录 code/threads 中 Makefile 和 Makefile.local 复制到目录 lab2 中。
然后将目录 code/threads 中的 code/threads/arch 及其子目录全部复制到目录 lab2
中，在 lab2 目录对应的命令窗口中运行 make clean 将三个目录 arch/unknown-
i386-linux/bin/ 、 arch\unknown-i386-linux\depends\ 及 arch\unknown-i386-
linux\objects\清空（我们一般使用 intel 公司的芯片及相应的 Linux 系统，因此使
用这三个目录）。
最后，需要修改 lab2 中的文件 Makefile.local，以正确编译生成你修改后的
Nachos 系统，lab2 中的文件 Makefile 不需要修改。
文件 Makefile.local 定义了宏变量 CCFILES（说明需要使用哪些 C++源程
序.cc）及 INCPATH（说明需要从哪里查找相关.h 头文件）。
在本例中，由于需要修改的 C++源程序（scheduler.cc 和 scheduler.h）已经在
当前目录 lab2 中，对于其它不需要修改的 C++源程序，编译 Nachos 时，make 会
根据 INCPATH设置的路径去查找它们， 因此CCFILES 不需要修改，但INCPATH
需要修改。

## Page 67

61

例如这里因为我们对目录 lab2 中的 scheduler.h 做了修改，当在 lab2 中运行
make 命令，编译目录 lab2 中的 scheduler.cc 时，应该编译关联修改后的 lab2 目
录中的 scheduler.h，而不是 code/threads 目录中的 scheduler.h。当然，在其它目录
中编译 Nachos 时，make 程序会依据当前目录中 makefile.local 的设置选择是否使
用 code/threads 目录中的 scheduler.cc 与 scheduler.h。
修改 lab2/INCPATH的方法：
在 INCPATH中将目录../lab2 添加到../threads 之前，如下：
NCPATH += -I../lab2 -I../threads -I../machine
#注意-I../lab2 必须放在要查找路径的最前面，以便编译器首先从查找
lab2 中查找所需要的头文件。

lab2 目录中，文件 Makefile.local 的变量 NCPATH 包括三项：-I../lab2、-
I../threads 以及-I../machine，它们在变量 NCPATH中的顺序决定了在 lab2 中运行
make 程序编译 nachos 时，编译预处理程序（CPP）会依次从目录lab2、threads 和
machine 中查找相关的头文件。由于目录../lab2 在目录../threads 之前， CPP 在处
理目录../lab2 中.cc 源文件的#include 语句时，会首先从目录../lab2 中搜索相应的
头文件，如果目录../lab2 中不存在，会依次从../threads 及../machine 中依次查找。
只有目录 lab2 下的 scheduler.cc 使用目录 lab2 下的 scheduler.h，其它目录中
的.cc 源文件仍然使用目录../threads 下的 scheduler.h。
如下示例可说明这一问题：
将 lab2 作为当前目录，打开目录 lab2 对应的命令终端。
1、利用 ls 显示目录 lab2 下的文件：
lab2 对应的命令终端：lab2$  ls
Makefile  Makefile.local   arch/  scheduler.cc   scheduler.h
2、利用 make 编译链接生成 Nachos
命令控制端：../lab2$  make
…...
>>> Linking arch/unknown-i386-linux/bin/nachos <<<
g++ arch/unknown-i386-linux/objects/main.o ........
.......................
ln -sf arch/unknown-i386-linux/bin/nachos nachos

3、利用 touch 命令修改 lab2 目录中的 scheduler.h 的时间为当前时间，make
程序会认为 scheduler.h 已被修改，运行 make 时会重新编译 lab2 中与 scheduler.h 关
联的所有C++源程序 lab2/scheduler.cc。
重新生成 Nachos，查看与 scheduler.h 相关联的源程序是否被重新编译。
命令控制端：../lab2$   touch scheduler.h
命令控制端：../lab2$  make

>>> Building dependency file for   scheduler.cc <<<

## Page 68

62

....................
>>> Compiling scheduler.cc <<<
....................
g++ -g -Wall -Wshadow -I../lab2 -I../threads -I../machine
 -DTHREADS -DHOST_i386  -DHOST_LINUX -DCHANGED
-c -o arch/unknown-i386-linux/objects/scheduler.o scheduler.cc
>>> Linking arch/unknown-i386-linux/bin/nachos <<<
g++ arch/unknown-i386-linux/objects/main.o ............
....................
ln -sf arch/unknown-i386-linux/bin/nachos nachos

从上面的信息可以看出，文件 scheduler.h 被修改后（利用 touch 修改了
文件的时间相当于文件内容被修改且保存），make 程序检测到该文件的修改
重新对相关的源文件进行编译，只有目录 lab2 中的 scheduler.cc 被重新编
译，其它与 scheduler.h 有关联的文件（如 threads 目录中的 main.cc，
sysch.cc，syschtest.cc，system.cc，thread.cc 及 threadtest.cc 等）没有被重新
处理。
4、如果利用 touch 命令修改 threads 目录中的 scheduler.h 的时间为当前时
间，重新生成 Nachos，查看哪些文件被重新处理。
命令控制端：../lab2$  touch  ../threads/scheduler.h
命令控制端：../lab2$  make

>>> Building dependency file for  ../machine/timer.cc <<<
>>> Building dependency file for  ../machine/sysdep.cc <<<
...
>>> Building dependency file for  ../threads/system.cc <<<
>>> Building dependency file for  ../threads/synch.cc <<<
>>> Building dependency file for  ../threads/main.cc <<<
>>> Compiling ../threads/main.cc <<<
…….
>>> Linking arch/unknown-i386-linux/bin/nachos <<<
g++ arch/unknown-i386-linux/objects/main.o .........
..........
ln -sf arch/unknown-i386-linux/bin/nachos nachos

从上面的信息可以看出，目录 threads 中的文件 scheduler.h 被修改后，
目录 machine 与 threads 中涉及 scheduler.h 的源程序全部被重新编译。这是
因为在 code 目录中的 Makefile.common 文件中，有如下命令：

## Page 69

63

# The following set of rules define how to build dependency files
# automatically from various source files.  These rules have been
# taken from the gmake documentation with minor modifications.

$(depends_dir)/%.d: %.cc
 @echo ">>> Building dependency file for " $< "<<<"
 @$(SHELL) -ec '$(CC) -MM $(CFLAGS) $< \
 | sed '\''s@$*.o[ ]*:@$(depends_dir)/$(notdir $@) $(obj_dir)/&@g'\'' > $@'

$(depends_dir)/%.d: %.c
 @echo ">>> Building dependency file for" $< "<<<"
 @$(SHELL) -ec '$(CC) -MM $(CFLAGS) $< \
 | sed '\''s@$*.o[ ]*:@$(depends_dir)/$(notdir $@) $(obj_dir)/&@g'\'' > $@'

$(depends_dir)/%.d: %.s
 @echo ">>> Building dependency file for" $< "<<<"
 @$(SHELL) -ec '$(CPP) -MM $(CPPFLAGS) $< \
 | sed '\''s@$*.o[ ]*:@$(depends_dir)/$(notdir $@) $(obj_dir)/&@g'\'' > $@'

上述命令生成 Nachos 的依赖文件保存在相应目录的 arch\unknown-i386-
linux\depends 中，如 code\lab2\arch\unknown-i386-linux\depends。
g++中参数-MM 的作用之一是搜索与.cc 文件相同目录下的.h 文件，生
成依赖关系文件.d，保存在目录 arch\unknown-i386-linux\depends 中。
例如文件../threads/main.cc 通过 system.h 文件间接包含文件 scheduler.h
（main.cc 包含 system.h 文件，system.h 包含 scheduler.h），因此 g++ -MM 首
先搜索与../threads/main.cc 文件相同目录下的 scheduler.h 文件
即../threads/scheduler.h（而不是../lab2/ scheduler.h） 。具体信息可查
看../lab2/arch/unknown-i386-linux/depends/中的文件 main.d。
我们希望当 lab2/scheduler.h 文件被修改后，不管是直接还是间接使用
lab2/scheduler.h 的.cc 源程序都应重新编译，以生成新的 Nachos 系统。因此
需要将../threads 目录中直接或间接使用 scheduler.h 的文件都复制到 lab2 目
录中。
Linux 提供的工具 grep 可以检查哪些文件中包含字符串 scheduler.h。
命令窗口进入 code/threads 目录，输入命令 grep scheduler.h *，屏幕输
出与 scheduler.h 相关联的文件列表。
命令控制端：../threads$  grep scheduler.h *

grep: arch: Is a directory
scheduler.cc: #include "scheduler.h"
scheduler.h:// scheduler.h
system.h: #include "scheduler.h"

由于头文件 system.h 中也包含 scheduler.h，因此我们需要进一步查找包

## Page 70

64

含 system.h 的文件。

命令控制端：../threads$  grep system.h *
屏幕输出包含 system.h 的文件列表：

grep: arch: Is a directory
main.cc:#include "system.h"
scheduler.cc:#include "system.h"
synch.cc:#include "system.h"
synchtest.cc:#include "system.h"
system.cc:#include "system.h"
system.h:// system.h
thread.cc:#include "system.h"
threadtest.cc:#include "system.h"

由此，我们只将下述几个文件从code/threads 目录复制到 code/lab2 目录
中即可（使用 schduler.h 的最小文件子集）：
system.h
main.cc
synch.cc
synchtest.cc
system.cc
thread.cc
threadtest.cc

至此，lab2 目录下包含下述文件：
命令控制端：../lab2$ ls
Makefile arch/ scheduler.cc synchtest.cc thread.cc
Makefile.local main.cc scheduler.h system.cc threadtest.c
c Makefile.local˜ nachos synch.cc system.h
现在，我们可以依据对 schduler.cc 及 schduler.h 的修改编译生成 Nachos
系统。
（1）首先利用 touch 更新 shcduler.h 的时间
命令控制端：../lab2$ touch scheduler.h
命令控制端：../lab2$ make clean
命令控制端：../lab2$ make

## Page 71

65

>>> Building dependency file for  ../machine/timer.cc <<<
...
>>> Compiling main.cc <<<
g++ -g -Wall -Wshadow  -I../lab2 -I../threads  -I../machine-DTHREADS
 -DHOST_i386  -DHOST_LINUX -DCHANGED
-c -o arch/unknown-i386-linux/objects/main.o main.cc
........
>>> Linking arch/unknown-i386-linux/bin/nachos <<<
g++ arch/unknown-i386-linux/objects/main.o .......
............
ln -sf arch/unknown-i386-linux/bin/nachos nachos

（2）利用 touch 更新 threads/scheduler.h 的时间，在 code/lab2 下重新运
行make 命令，测试对 threads/scheduler.h 的改变是否影响 Nachos 的生成。
命令控制端：../lab2$ touch  ../threads/scheduler.h
命令控制端：../lab2$ make
make:  ‘arch/unknown-i386-linux/bin/nachos’ is up to date.  或
make: “arch/unknown-i386-linux/bin/nachos”已是最新。

该信息说明在 lab2 目录下，修改 code/threads/scheduler.h 后，重新编译生成的
Nachos 所涉及的模块都会优先选择使用lab2 中的文件，不会使用 threads/scheduler.h
文件。
详细原因：
利用 touch ../threads/scheduler.h 更新了 threads/scheduler.h，导致包含
threads/scheduler.h 的所有 c++源程序都要被重新编译。
而 threads/system.h 中包含 threads/scheduler.h，因此包含 threads/system.h 的 c++
源文件也就间接包含 threads/scheduler.h。
包含 threads/system.h 的文件有：
lab2/scheduler.cc，以及 threads 目录下的 main.cc、synch.cc、synchtest.cc、
system.cc、thread.cc、threadtest.cc，以及 scheduler.cc。
因此，在 lab2 中运行 make 时，根据lab2 中 Makefile.local 的设置（INCPATH
+= -I../lab2 -I../threads -I../machine） ，会按顺序依次从lab2、threads 与 machine 目录
中查找使用涉及到的头文件，并将直接或间接包含 threads/scheduler.h 的 c++源文件
重新编译。
由于 scheduler.cc 已经在 lab2 中，因此 make 会编译 lab2/scheduler.cc，不会编译
threads/scheduler.cc。
如果将 threads 目录下涉及到 threads/scheduler.h（也就涉及到 threads/system.h）
所有头文件以及c++源程序复制到 lab2 目录后，在 lab2 目录中，先用
touch ../threads/scheduler.h 更新 threads/scheduler.h，再运行 make，make 程序都会首
先查找使用lab2 中的相应文件（.h 与.cc） ，就不会涉及到code/threads 目录中的内
容，也就不会重新编译它们。

## Page 72

66

注 1：命令 touch fileName 的功能：若fileName 已存在，则将文件 fileName 的时
间标签更新为系统当前的时间（默认方式） ，文件的数据不做修改；若 fileName 不存
在，则新建文件名为若 fileName 的空文件。
命令 touch 的有关参数及使用方法请参阅网上资料。
注 2：grep（global search regular expression(RE) and print out the line，全面搜索正
则表达式并把行打印出来）是一个文本搜索工具，它能使用正则表达式搜索文本，并
把匹配的行打印（显示）出来。如命令 grep scheduler.h * 列出当前目录中包含字
符串scheduler.h 的所有文件。
命令 grep 的有关参数及使用方法请自行查阅资料。
