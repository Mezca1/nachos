# os

## Page 83

77

第 5 章 Nachos 的文件系统（实验 4）
5.1 目的
Nachos 模拟了一个硬盘（../lab5/DISK，或../filesys/DISK） ，实现的文件系统比较
简单， 该实验将熟悉一些文件系统的操作命令， 观察这些命令对硬盘 （DISK） 的影响，
根据结果分析理解 Nachos 文件系统的实现原理，为下一个实验 （实验5） 实现Nachos
文件的扩展功能奠定基础；
实验 5 要求能够在从一个文件的任何位置开始写入数据，即能够正确处理命令行
参数 -ap, -hap, -nap；
该实验中需要理解一些 Nachos 文件的基本知识，特别是文件头（FCB 或索引节
点）的结构与作用，空闲块的标识方法，空闲块的分配与回收过程等；
文件的扩展实质上是从一个给定的位置开始对文件进行写操作， 涉及到文件的打
开、定位，空闲块的分配等操作，写操作结束后还需要将文件头、空闲块位示图写到
硬盘中，以保存修改后的信息。
该实验完成后，需要你：
（1）理解 Nachos 硬盘是如何创建的；
（2）熟悉查看 Nachos 硬盘上的内容的方法；
（3）理解硬盘初始化的过程（如何在硬盘上创建一个文件系统）；
（4）了解 Nachos 文件系统提供了哪些命令，哪些命令已经实现，哪些需要你自
己实现；
（5）理解已经实现的文件系统命令的实现原理；
（6）理解硬盘空闲块的管理方法；
（7）理解目录文件的结构与管理；
（8）理解文件的结构与文件数据块的分配方法；
（9）了解一个文件系统命令执行后，硬盘的布局；
（10）分析目前 Nachos 不能对文件进行扩展的原因，考虑解决方案；
5.2 任务
Nachos 的文件系统实现了两个版本：
依据 宏 FILESYS_STUB 与 FILESYS 条件编译 产生 两个不同 的实现 （参
见../filesys/filesys.h）；
宏 FILESYS_STUB 实现的文件操作直接利用 UNIX 所提供的系统调用实现，操
作的不是硬盘 DISK 上的文件；
宏 FILESYS 实现的文件系统是通过 OpenFile 类对 DISK 上的文件进行操作（尽
管最终也是使用 UNIX 的系统调用实现）；
考察../filesys/makefile 及../filesys/makefile.local 可以看出，实验 4 与 5 默认是使用lab5文件夹

## Page 84

78

宏 FILESYS 所定义的代码实现 Nachos 文件操作，即在 Nachos 硬盘 DISK 上对文件
进行操作。
主要代码文件：
../filesys/fstest.cc
/synchdisk.cc
/openfile.cc
/filesys.cc
/directory.cc
/filehdr.cc
../threads/main.cc
../machine/disk.cc
../userprog/bitmap.cc

（1）../lab5/main.cc 调用了../threads/system.cc 中的 Initialize()创建了硬盘 DISK。
分析../threads/ synchdisk.cc 及../machine/disk.cc，理解 Nachos 创建硬盘的过程与方法；
（2）分析../lab5/main.cc，了解 Nachos 文件系统提供了哪些命令，对每个命令进
行测试，根据执行结果观察哪些命令已经实现（正确运行），哪些无法正确运行（尚未
完全实现，需要你自己完善）；
分析../lab5/fstest.cc 及../filesys/filessys.cc，理解 Nachos 对这些命令的处理过程与
方法；
（3）分析../filesys/filessys.cc，特别是构造函数 FileSystem::FileSystem(..)，理解
Nachos 硬盘”DISK”的创建及硬盘格式化（创建文件系统）的处理过程；
（4）利用命令 hexdump -C DISK 查看硬盘格式化后硬盘的布局，理解格式化硬
盘所完成的工作，以及文件系统管理涉及到的一些数据结构组织与使用 ，如文件头
（FCB）、目录表与目录项、空闲块管理位示图等；
结合输出结果，分析 FileSystem::FileSystem(..)初始化文件系统时涉及到的几个模
块 ， 如 ../filesys/filehdr.h(filehdr.cc) ， directory.h(directory.cc) ， ../userprog/bitmap.h
（bitmap.cc），理解文件头（FCB）的结构与组织、硬盘空闲块管理使用的位示图文
件、目录表文件及目录下的组织与结构，以及它们在硬盘上的位置；
（5）利用命令 nachos -cp ../test/small samll 复制文件../test/small 到硬盘DISK 中；
（6）利用命令 hexdump -C DISK 查看硬盘格式化后硬盘的布局，理解创建一个
文件后相关的结构在硬盘上的存储布局；
（7）复制更多的文件到 DISK 中，然后删除一个文件，利用 hexdump -C DISK 查
看文件的布局，分析文件系统的管理策略。
5.3 支持文件系统的 Nachos
5.3.1 编译 Nachos 的文件系统
命令终端下进入目录 code/ filesys，运行 make clean，然后运行 make，会在该目
录下编译生成一个支持文件系统功能的 Nachos 系统。

## Page 85

79

code/filesys 中的 Makefile 文件包含了目录 code/threads 及 code/filesys 中的
Makefile.local 文件，该目录下的 Makefile 内容如下：

# # NOTE: this is a GNU Makefile.  You must use "gmake" rather than "make".
#
# Makefile for the file system assignment
#    Defines set up assuming multiprogramming and virtual memory done first.
#    If not, use the "bare bones"  defines below.
#
# Copyright (c) 1992 The Regents of the University of California.
# All rights reserved.  See copyright.h for copyright notice and limitation
# of liability and disclaimer of warranty provisions.

ifndef MAKEFILE_FILESYS
define MAKEFILE_FILESYS
yes
endef

# You can re-order the assignments.  If filesys comes before userprog,
# just re-order and comment the includes below as appropriate.

include ../threads/Makefile.local
#include ../userprog/Makefile.local
#include ../vm/Makefile.local
include ../filesys/Makefile.local

#include ../Makefile.dep
include ../Makefile.common

endif # MAKEFILE_FILESYS

code/filesys 中的 Makefile.local 文件内容如下：

ifndef MAKEFILE_FILESYS_LOCAL
define MAKEFILE_FILESYS_LOCAL
yes
endef

# Add new sourcefiles here.

CCFILES +=bitmap.cc\
        directory.cc\
 filehdr.cc\
 filesys.cc\
 fstest.cc\
 openfile.cc\
 synchdisk.cc\
 disk.cc

ifdef MAKEFILE_USERPROG_LOCAL

## Page 86

80

DEFINES := $(DEFINES:FILESYS_STUB=FILESYS)
else
INCPATH += -I../userprog -I../filesys
DEFINES += -DFILESYS_NEEDED -DFILESYS
endif

endif # MAKEFILE_FILESYS_LOCAL
上述信息说明支持文件系统的Nachos 系统除了使用code/ filesys 目录下的C++文
件外，还使用了 code/threads 以及 code/userprog 目录下的 C++文件。Make 工具通过
code 目录下 Makefile.common 中 VPATH所定义的路径从这些目录中自动搜寻所需要
的文件。
5.3.2 测试 Nachos 的文件系统
在 Linux 目录终端中进入目录../code/ filesys，运行下述 nachos 命令，查看输出结
果：
（a）删除 DISK 文件，运行 nachos -f，将在当前目录下创建一个 Nachos 模拟硬
盘DISK 并创建一个文件系统；
（b）运行 nachos -D，显示硬盘 DISK 中的文件系统，屏幕输出：

Bit map file header :
FileHeader contents.   File size: 128. File blocks:
2
File contents:
\1f\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
Directory file header:
FileHeader contents.   File size: 200. File blocks:
3  4
File contents:
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
Bitmap set:
0, 1, 2, 3, 4,
Directory contents:

No threads ready or runnable, and no pending interrupts. Assuming the
program completed.
Machine halting!

Ticks: total 5310, idle 5000, system 310, user 0
Disk I/O:  reads 10, writes 0
Console I/O:  reads 0, writes 0
Paging: faults 0

## Page 87

81

Network I/O: packets received 0, sent 0

Cleaning up...

上述信息说明在硬盘 DISK 上已经成功创建了一个 Nachos 文件系统，不过此时
该文件系统的唯一目录中没有任何文件。
（c）运行 od -c DISK，屏幕将输出下述转储信息：

0000000   255  211  g  E  200   \0  \0  \0  001  \0  \0  \0  002  \0  \0  \0
0000010    \0  \0  \0  \0  \0  \0  \0   \0   \0   \0  \0  \0  \0   \0  \0  \0
*
0000080    \0  \0  \0  \0
  \0  \0  \0 002   \0  \0  \0  003   \0  \0  \0
0000090   004  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
00000a0    \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
*
0000100    \0  \0  \0  \0  037   \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
0000110    \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
*
0020004

（d）运行 hexdump -c DISK，屏幕将输出下述转储信息：

0000000     211  g  E  200  \0  \0  \0  001  \0  \0  \0  002  \0  \0  \0
0000020    \0  \0  \0  \0  \0  \0  \0  \0  \0   \0  \0  \0  \0   \0  \0  \0
*
0000200    \0  \0  \0  \0 310 \0  \0  \0 002   \0  \0  \0  003   \0  \0  \0
0000220   004  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
0000240    \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
*
0000400    \0  \0  \0  \0  037   \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
0000420    \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0  \0
*
0400000    \0  \0  \0  \0
0400004

（e）运行 hexdump -C DISK，屏幕将输出下述转储信息：

0000000 ab 89 67 45 80 00 00 00  00 00 00 00 00 00 00 00   |. . g E . . . . . . . . . . . .|
0000010 00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |. . . . . . . . . . . . . . . .. .|
*
0000080 00 00 00 00 c 8 00 00 00  02 00 00 00 03 00 00 00  |. . . . . . . . . . . . . . . .. .|
0000090 04 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |. . . . . . . . . . . . . . . .. .|
00000a0 00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |. . . . . . . . . . . . . . . .. .|
*
0000100 00 00 00 00 1f 00 00 00  00 00 00 00 00 00 00 00  |. . . . . . . . . . . . . . . .. .|
0000110 00 00 00 00 00 00 00 00  00 00 00 00 00 00 00 00  |. . . . . . . . . . . . . . . .. .|
*

## Page 88

82

0020004

或如图 5-1 所示。

图5-1 初始化Nachos 的文件系统

5.4 Nachos 的硬盘及文件系统
前面已经提到，命令终端下进入目录 code/filesys，运行 make，会在该目录下编
译生成一个支持文件系统功能的 Nachos 系统。
Nachos 利用 UNIX 的系统调用 open()创建了一个名为”DISK”的文件作为 Nachos
的模拟硬盘（参见../machine/disk.h、disk.cc、sysdep.h 及 sysdep.cc）。
运行命令 nachos -f，将 Nachos 在当前目录下创建的 Nachos 模拟硬盘 DISK 上创
建一个 Nachos 支持的文件系统。（文件系统创建参见../filesys/filesys.cc 中的构造函数
FileSystem::FileSystem(bool format)）。
Nachos 模拟硬盘 DISK 包括有 32 个道（NumTracks） ，每个道有32 个扇区
（SectorsPerTrack） ，每个扇区有 128 字节（ SectorSize ） ，因此磁盘大容量为
SectorsPerTrack * NumTracks * SectorSize=32*32*128=131072Bytes=128KB 。（ 参
见../machine/disk.h）。
DISK 硬盘有 1024 个盘块，每个盘块仅包含一个扇区，即一个盘块大小是128 字
节。采用位示图管理空闲块，每个盘块用 1 位表示其状态，0 表示空闲，1 表示已分
配，位示图数据占用DISK 的 1 个盘块（1 个扇区）（位于第 2 号扇区，参见表 5-1 所
示）。

硬盘及文件系统具有以下特点：
（1）硬盘 DISK 包括 32 个道，每个道包括 32 个扇区，每个扇区大小是 128 字
节；故硬盘共有 32*32=1024 个扇区，硬盘大小（DiskSize = (MagicSize +
(NumSectors * SectorSize)= （4+32*32*128)B/1024=0x80KB。（参见../machine/disk.h，
及../filesys/filehdr.h）。
（2）每个盘块只包含一个扇区，大小为 128 字节；
（3）磁盘开始的 4 个字节（0~3 号字节）是硬盘标识（MagicNumber），其值为

## Page 89

83

0x456789ab，指明该硬盘上的系统是由 Nachos 文件系统，按照Nachos 文件系统对硬
盘进行布局；（参见../machine/disk.cc 中对于魔数的定义以及 Disk 类的构造函数初始
化硬盘的过程）
（4）硬盘的第 4~131 号字节为硬盘的 0 号扇区，其后的 128 个字节为1 号扇区，
以此类推，如表 5-1 所示。

表 5-1 Nachos 文件系统硬盘布局
扇区号 起止字节号 存储内容 大小
 0~3 0x456789ab 4 字节
0 0x4~0x83 空闲块管理使用的位示图文件头 128 字节
1 0x84~0x103 根目录表文件头 128 字节
2 0x104~0x183 位示图文件数据块 128 字节
3 0x184~0x203 根目录表（包含目录项） 128 字节
4 0x204~0x283 根目录表（包含目录项） 128 字节
5 0x284~0x303 第一个文件的文件头 128 字节
6 0x304~0x383 第一个文件的数据块 128 字节
7 0x384~0x403 第一个文件的数据块 128 字节
8 0x404~0x483 …… ……
9 ……… …………. ……

思考：为什么将空闲块管理的位示图文件头，与目录表文件头存放在0 号与 1 号
这两个特殊的扇区中？
（5）一个文件由“文件头+数据块组成” ，
文件头相当于 FCB（i-node in UNIX），说明文件的属性，以及文件的数据块在硬
盘上的位置等信息。
Nachos 的文件头结构如下所示：
 int numBytes;        // 文件大小，以字节为单位
 int numSectors;    // 分配给文件的逻辑块数，这里就是扇区数
 int dataSectors[NumDirect];  // 数据块数组，依次存储文件的每个数据块所对应的扇
区号；
 （参见 code/filesys/filehdr.h 中 FileHeader 类的 3 个私有变量） ：
其中，numBytes 与 numSectors 占用 8 个字节，NumDirect =(SectorSize - 2 *
sizeof(int)) / sizeof(int))=(128 -2*4)/4=30，即每个文件最多可分配 30 个盘块（扇区），
每个扇区大小是128 字节，因此每个Nachos 文件最大为 30*128 字节=3KB。
一个文件头大小为 4+4+30*4 字节=128 字节，恰好占用一个扇区（Nachos 有意将
一个文件头存储到一个扇区中 ，这正是 NumDirect =(SectorSize  - 2 * sizeof(int )) /
sizeof(int))=(128-2*4)/4=30 块的原因 ）（相关参数的值 参见 ../filesys/filehdr.h 及..
code/machine/disk.h）
Nachos 对文件的数据块采用了 UNIX 中的直接块的管理方式，一个文件的各数
据块可以存放到不连续的扇区中，但系统为文件分配数据块时，尽量将文件的数据分
配 到 连 续 的 扇 区 中 ， 并依次 将 各 数 据 块所在 的 扇 区 号 记 录 在数组

## Page 90

84

dataSectors[NumDirect]中。
（6）采用一级目录结构（单级目录结构），Nachos 的根目录中只有 10 个目录项，
意味着 Nachos 的硬盘中最多可创建 10 个文件。（有精力的同学可将其扩展成多级目
录结构）
（7）目录表与目录项
目录表由 10 个目录项组成。每个目录项由如下三部分组成：
 inUser：  //该目录项是否已经分配
 int sector;  // 文件头所在的扇区号，这里文件头是FCB 或者是i-node （文件头结构
参见../filesys/filehdr.h）；
 char name[FileNameMaxLen + 1];  // 文件名，规定最长为9 个字节，+1：末尾 '\0'
（参见../filesys/directory.h 中的 class DirectoryEntry）

因此，Nachos 的文件目录表结构如表 5-2 所示。
表5-2 Nachos 文件目录表
目录项是否使用
标记（inUser）
文件头（索引节点）
所在扇区号
（sector）
文件名
（name[FileNameMaxLen + 1];）
1 4 main.cc
0 6 thread.cc

Nachos 将包含 10 个目录项的目录表看做一个文件，也需要一个文件头，存放在
第1 号扇区，目录表文件头中给出了存放目录项的扇区号（3 号与 4 号扇区） 。
Nachos 的目录项采用类似于UNIX 的目录管理思想，即文件名+文件头所在的扇
区号结构。（与 UNIX 中的“文件名+索引结点”目录结构类似）
当访问一个文件时，根据文件名查找目录表，找到该文件文件头所在的扇区号，
文件头中包含了文件大小、文件数据所占用的块数以及为文件数据所分配的盘块号。
当删除一个文件时，只是将该文件对应的目录项中的inUser 标记位清 0，其余两
项并没有清除，便于文件的恢复。
（8）硬盘空闲块的管理
硬盘采用位示图（BitMap）的思想管理硬盘的空闲块，即根据硬盘的扇区数建立
一个位置图（参见../filesys/filesys.cc 中 FileSystem 的构造函数，及../userprog/bitmap.h
及bitmap.cc）；
当一个扇区空闲，位示图中对应的位为0，否则为 1；
位示图也是一个文件，由文件头+数据块组成，文件头保存在第 0 号扇区中，数
据块存放位示图数据；
由于硬盘共有 1024 个扇区，需要 1024 位表示每个扇区的状态，因此位示图文件
大小应为 1024/8=128 字节，故位示图文件也可以恰好存储在一个扇区中。
code/userprog/bitmap.cc 中的成员函数BitMap::FetchFrom()与BitMap::WriteBack()
可以将位示图文件读入内存及写入硬盘。

## Page 91

85

（9）当文件创建后，其大小不能改变；例如当复制一个文件到 Nachos 的硬盘
DISK 中，该文件大小将无法改变。课设的任务之一就是完善 Nachos 的文件系统，允
许文件扩展。
注：关于 0 号与 1 号扇区及位示图文件头及目录表文件头
在初始化文件系统时（FileSystem 类的构造函数），将这两个特殊的扇区置位（已
使用），然后将硬盘位示图文件头与目录表文件头写入到这两个特殊的扇区中；
对于一个真正的操作系统，由于系统启动时需要根据目录文件的文件头访问根目
录，因此为这两个特殊的结构分配到 0 号扇区与 1 号扇区这两个特殊的扇区中，是为
了便于系统启动时从已知的、固定的位置访问它们。

综上所述，Nachos 文件系统在硬盘 DISK 的布局如表 5-3 所示。

表5-3 Nachos 的磁盘详细布局
扇区号 起止字节 内容描述 内容 大小
 0x0~0x3 魔数：磁盘标识(文件系统标识) 0x456789ab 4 字节
0 0x4~0x83 位示图文件头 Class FileHeader 128 字节
1 0x84~0x103 目录表文件头 Class FileHeader 128 字节
2 0x104~0x183 位示图文件数据块 Class BitMap 128 字节
3 0x184~0x203 根目录表 Class Directory 128 字节
4 0x204~0x283 根目录表 Class Directory 128 字节
5 0x284~0x303 第一个文件的文件头 Class FileHeader 128 字节
6 0x304~0x383 第一个文件的数据块  128 字节
7  (文件需要的块数不定) …….
  第二个文件的文件头 Class FileHeader 128 字节
  第二个文件的数据块  128 字节
  …… ……
  第三个文件的文件头 Class FileHeader 128 字节
  第三个文件的数据块  128 字节
  ….. ……
  第一个文件的数据块（扩展第
一个文件时）
 128 字节
  以此类推

5.5 Nachos 的文件系统命令
这些文件操作命令在文件 ../threads/main.cc 及文件../threads/system.cc 中进行了定
义说明。与文件系统相关的命令如下：
注：可选参数[-d f]的作用是打印出所有与文件系统有关的调试信息。

nachos [ -d f]  -f：格式化 Nachos 模拟的硬盘 DISK，在使用其它文件系统命令之

## Page 92

86

前需要将该硬盘格式化；
格式化硬盘（参见../machine/disk.cc 中 DISK 类的构造函数）所做的工作就是在
硬盘 DISK 上创建一个文件系统（参见../filesys/filesys 中 FileSystem 类的构造函数），
初始化用于空闲块管理的位示图文件及目录文件后，将位示图文件的文件头写入 0 号
扇区，将目录表文件的头文件写入1 号扇区，并为上述两个文件数据分配扇区后，再
将位示图文件的数据 块（128=0x80 字节）写入 2 号扇区，将目录文件的数据块
（200=0xC8 字节）写入3 号及 4 号扇区中。 。
nachos [-d f] -cp UNIX_filename nachos_filename：将一个 Unix 文件系统中的文
件UNIX_filename 复制到 Nachos 文件系统中，重新命名为 nachos_filename；
该命令调用了 code/filesys/fstest.cc 中的函数 void Copy(char *from, char *to)，已经
可以正常实现文件的复制功能（Unix fileNachos file）。
目前实现的 Nachos 文件系统尚未提供 creat()系统调用（实验 6、7、8 中实现），
也就没有提供创建文件的命令。如果要在 Nachos 的硬盘中创建文件，目前只能通过
该命令从你的 UNIX 系统中复制一个文件到 Nachos 硬盘中；
nachos [-d f] -p nachos_filename：该命令输出 nachos 文件 nachos_filename 的内
容，类似于 UNIX 中的 cat 命令；
nachos [ -d f] -r nachos_filename：删除 Nachos 文件 nachos_filename，类似于
UNIX 中的 rm 命令；
nachos [-d f] -l：输出当前目录中的文件名 （类似于DOS 中的 dir，UNIX 中的 ls）；
nachos [-d f] -t：测试 Nachos 文件系统的性能（目前尚未实现）；
nachos [-d f] -D：输出Nachos 的文件系统在磁盘上的组织。打印出整个文件系统
的所有内容，包括位图文件（bitmap） 、文件头（file header） 、目录文件（directory）
和普通文件（file）
5.6 Nachos 提供的三个测试文件
目录../filesys/test 中的三个文件 small、medium 以及 big 将用于测试 Nachos 的文
件系统，可以先看看它们的内容。
在调试 Nachos 的文件系统之前，需要使用 UNIX 的命令 od（Octal Dump ）或
hexdump（Hexadecimal Dump）检查模拟硬盘DISK 的内容。
5.6.1 small
首先，运行命令 nachos  -cp test/small small，将 test 目录下的 UNIX 文件 small
复制到Nachos 文件系统中；运行命令 nachos -l，nachos -p small 以及 nachos -D，根据
输出结果检查Nachos 文件系统中是否存在文件 small（在硬盘 DISK 中存储）。
利用命令 nachos -D，od -c DISK，hexdump -c DISK 及 hexdump -C DISK 根据转
储内容查看硬盘DISK 有何变化。
运行 od -c test/small，屏幕将输出：

0000000   T   h   i   s       i   s       t   h   e       s   p   r   i

## Page 93

87

0000020   n   g       o   f       o   u   r       d   i   s   c   o   n
0000040   t   e   n   t   .  \n
0000046

每一行输出 16 个字符，字符在文件中的偏移量（左边数字）以 8 进制表示；

运行 hexdump -c test/small.，屏幕将输出：

0000000   T   h   i   s       i   s       t   h   e       s   p   r   i
0000010   n   g       o   f       o   u   r       d   i   s   c   o   n
0000020   t   e   n   t   .  \n
0000026
偏移量以 16 进制表示。

命令 hexdump -C test/small 以 ASCII 形式输出文件内容：

00000000  54 68 69 73 20 69 73 20  74 68 65 20 73 70 72 69  |This is the spri|
00000010  6e 67 20 6f   66 20 6f 75   72 20 64 69 73 63  6f 6e  |ng of our discon|
00000020  74 65 6e 74 2e 0a                             |tent..|
00000026
关于 od 与 hexdump 的进一步使用可参阅 man od 及 man hexdump。

5.6.2 medium 与 big
利用命令 nachos  -cp test/medium  medium ，及 nachos  -cp test/big big 将 UNIX
文件复制到Nachos 文件系统中。运行命令 nachos -D，od -c DISK，hexdump -c DISK
及hexdump -C DISK 根据转储内容查看硬盘DISK 有何变化。运行od -c test/ medium，
hexdump -c test/ medium，hexdump -C test/ medium 和 od -c test/ big，hexdump -c test/
big，hexdump -C test/ big 查看相应文件的内容。
测试 5.5 节介绍的有关文件系统命令，如 nachos -r 命令等。
5.6.3 思考
（a） 利用nachos -cp 命令复制几个UNIX 文件到Nachos 文件系统后，运行nachos
-D，    od -c DISK（and/or hexdump -c DISK, hexdump -C  DISK ），根据输出结果
查看硬盘DISK 上有几个文件？
（b）文件 big 的数据块（data blocks）的扇区号是多少？
（c）文件 big 的文件头（file header）的扇区号是多少？
（e）Nachos 硬盘的扇区大小是 128 字节。你能根据 od -c DISK（and/or hexdump
-c DISK, hexdump -C  DISK ）命令的输出结果确认文件 big 的数据块及文件头（the
data blocks and the file header of big）处于硬盘正确位置吗？

## Page 94

88

5.7 Nachos 文件系统在硬盘上的布局
5.7.1 硬盘格式化
（1）将“DISK”删除
（2）nachos -f 格式化硬盘（在硬盘 DISK 上创建一个文件系统）
（3）hexdump -C DISK 屏幕输出如图 5-2 所示。

图 5-2 Nachos 文件系统初始化状态

数据分析解读：

（a）0x0~0x3 字节：硬盘开始 的 4 个字节（0x0~0x3）是该磁盘的标识
（ MagicNumber ）， 为 0x456789ab （参见  disk.cc 中 #define MagicNumber
 0x456789ab）；
（b）0x4~0x83：扇区0，128 字节；存放位示图文件头（FCB，i-node）；
根据../filesys/filehdr.h中对文件头的定义， 文件头由三部分组成：（int numBytes,
int numSectors, int dataSectors[NumDirect];），即文件头所描述的三元组<文件的大
小，占用的扇区数，各数据块所在扇区列表>，对应如下：
 0x4~0x7：4 个字节，位示图文件所占的字节数，值为 0x80，表示位
示图文件大小为 0x80=128 字节
 0x8~0xB：4 个字节，系统为位示图文件数据所分配的扇区数，其值为
0x1，表示位示图文件数据只需要一个扇区；
 0xC~0xF：位示图文件数据块所在的扇区号，其值为 0x2，说明系统
将位示图文件的数据保存在第 2 号扇区中。
（c）0x84~0x103：扇区1，128 字节；存放目录表文件头；
对应文件头由三部分（int numBytes, int numSectors, int dataSectors[NumDirect]）
如下：
 0x84~0x87：4 个字节，目录表文件大小，值为 0xC8，表示目录表文件
大小为 0xC8=200 字节；
注：关于目录文件的大小，每个目录项（DirectoryEntry）大小为20 个
字节，Nachos 为目录表建立了 10 个目录项，因此目录表大小为 200 字
节；

## Page 95

89

 0x88~0x8B：4 个字节，系统为存放目录表所分配的扇区数，其值为0x02，
表示目录文件数据需要 2 个扇区（目录文件大小为 200 字节，需要占
用两个扇区）；
 0x8C~0x8F：系统为目录表的前半部分分配的扇区号，其值为 0x3；
 0x90~0x93：系统为目录表的后半部分分配的扇区号，其值为 0x4；
（d）0x104~0x183：扇区2，128 字节；位示图的数据块，存储位示图文件内
容，值为 0x1f。
（e）0x184~0x203，扇区 3，0x204~0x283：扇区4：这两个扇区存放目录表；
目前没有任何文件，因此目录项中的值为 0；

运行 nachos  -D，输出如图 5-3 所示。

图 5-3 nachos  -D 显示文件系统的初始化状态

从中可以看出，目前只有 5 个扇区被分配（扇区 0,1,2,3,4），其余都空闲，因此在
位示图中只有这5 个扇区对应的位被置 1，其余均为 0，位示图的值为 0x1F，对应的
二进制是0001 1111，5 个标记为1 的扇区已分配。其中最左边的 1 表示第 0 号扇区，

## Page 96

90

最右边的1 表示第 4 号扇区。详情参见code/userprog/bitmap.cc 中类 BitMap 的成员函
数BitMap::Mark(int which)对位示图的置位过程。
void BitMap::Mark(int which)
{
    ASSERT(which >= 0 && which < numBits);
    map[which / BitsInWord] |= 1 << (which % BitsInWord);
}

5.7.2 复制一个文件到硬盘
（1）nachos -cp test/small small 复制一个 Linux 文件文件 small 到 NachosDISK
中；
（2）hexdump -C DISK，屏幕输出如图 5-4 所示。

图 5-4 复制一个文件 small 到硬盘

数据解读：
（a）0 号扇区（0x4~0x83）与1 号扇区（0x84~0x103）存储的位示图文件头及目
录表文件头内容不变，改变的是它们对应的文件内容；
（b） 2 号扇区（0x104~0x183）存储的位示图文件内容发生改变，位示图文件内
容由11111000 0000…..0000（1024 位）改变为 1111 1110 0000…..0000（1024 位），第
一个字节 11111110 在 Nachos 中表示成 0x7F，说明 0~6 号 7 个扇区被使用；

## Page 97

91

（c）3 号扇区（0x184~0x203）存储的目录表也发生了改变，因为我们新建了一
个文件 small，需要在一个空闲的目录项中添加文件 small 对应的信息；目录表有 10
个目录项 组成， 每 个目录项 是一个 三 元组< bool inUse ，int sector ，char
name[FileNameMaxLen + 1]>，由上图中可以看出：
 0x184~0x187 所示的 4 个字节对应三元组中的 inUse（注：尽管 inUse 占
用一个字节， 但根据编译器对各成员变量的起始地址对齐的原则， 为inUse
分配与 sector 相同的字节数，4 个字节）表示该目录项是否已被使用，该
值为 1，说明该目录项正被一个文件使用。
 0x188~0x18B 所示的 4 个字节对应三元组中的 sector，说明该目录项所记
录的文件（即文件 samll）的文件头所在的扇区号，这里是5，说明该目录
项对应的文件（small）的文件头在第 5 号扇区；若要考察文件 small 的详
细信息，需要到 5 号扇区访问其文件头。
 0x18C~0x195 的 10 个字节是文件名（文件名占用 9 个字节，最后一个字
节是字符串结束符’\0’），这里文件名是 small；目前该硬盘上只有一个文
件（samll），目录文件中的其余目录项都是空的（目前共 19 个目录项）（3
号扇区其余部分及 4 号扇区全部都是空的）；
（d）4 号扇区（0x204~0x283）：目录表文件的第 2 个扇区，目前是空的；
（e）5 号扇区（0x284~0x303）是“samll”的文件头；
根据../filesys/filehdr.h 所定义的文件头是一个三元组< int numBytes; int numSectors;
 int dataSectors[NumDirect];>，分别指明文件数据大小，文件数据所占用的扇区数，
以及文件数据所分配扇区索引表。
根据文件头的三元组（FCB，i-node）信息，考察 small 文件的属性：
 0x284~0x287：4 个字节，文件大小，该值是 0x54，说明 small 文件大小
是 0x54 个字节；
 0x288~0x28B：4 个字节，系统为文件数据所分配的扇区数，该值为1，说
明系统只为文件small 的数据分配了一个扇区 （一个扇区大小为128 字节，
文件 small 的大小为 84 字节）
 0x28C~0x28F：系统为文件数据所分配的扇区列表。这里 samll 文件数据
只需一个扇区，将其存放在第 6 号扇区；
如果想考察 samll 文件的内容，需要访问第 6 号扇区。
 理论上讲，该扇区其余内容都应该为空（从 0x290~0x303）。由于 FileHeader
类没有显示的构造函数，编译器就为其自动设定了构造函数 FileHeader::
FileHeader {}，为该类实例化对象时，所分配的内存可能含有信息，因此
可以 0x290~0x303 的内容，在此没有意义。
注：最好自己为FileHeader 类定义构造函数，将成员变量进行初始化。如
构造函数如下：
FileHeader:: FileHeader() {
numBytes=0;
numSectors=0;

## Page 98

92

for (int i=0;i<NumDirect;i++)
   dataSectors[i]=0;
}

（f）6 号扇区（0x304~0x383）是“samll”的文件的数据块，其中 0x304~0x357
（0x357-0x304+1=0x54 是文件的长度 ）是文 件 内 容 ， 其 余 空 闲；可以 考
察../filesys/test/small 文件的内容，与这里显示的内容进行比较，查看文件在硬盘的存
储方式。其中0x324 中的 0x0a 是换行符。
（g）小结
0x4~0x83：   0 号扇区，位示图文件头
0x84~0x103： 1 号扇区，目录表文件头
0x104~0x183；2 号扇区，位示图文件数据块
0x184~0x203：3 号扇区，目录表文件第一个数据块
0x204~0x283：4 号扇区，目录表文件第二个数据块
0x284~0x303：5 号扇区，small 文件头
0x304~0x383：6 号扇区，small 文件数据块

nachos  -D 的输出也说明了上述观点，如图 5-5 所示。

## Page 99

93

图 5-5 复制一个文件 small 到硬盘后 nachos -D 的输出

5.7.3 复制另一个文件到硬盘
（1）nachos -cp test/big big 复制另一个一个 Linux 文件 big 到 NachosDISK 中；
（2）hexdump -C DISK，屏幕输出如图 5-6 所示。

## Page 100

94

图 5-6 复制第二个文件 big 到硬盘

数据解读：
（a）0 号扇区（0x4~0x83）与1 号扇区（0x84~0x103）存储的位示图文件头及目

## Page 101

95

录表文件头内容不变，改变的是它们对应的文件内容；
（b） 2 号扇区（0x104~0x183）存储的位示图文件内容发生改变，位示图文件内
容由11111000 0000…..0000（1024 位）改变为 1111 1111 1110…..0000（1024 位），前
3 个字节 1111 1111 1110 在 Nachos 中表示成 0xFF7（复制 big 文件之前是 0x7F，比原
来多了4 个被使用的扇区），说明0~0xa 号 11 个扇区被使用；
多出的 4 个扇区：big 文件头 1 个，big 数据块 3 个；
（c）3 号扇区（0x184~0x203）存储的目录表也发生了改变，增加了 big 文件的
目录项（每个目录项占用 20 字节）；
（d）7 号扇区（0x384~0x403），big 文件的文件头；
samll 的文件的数据块存储在 6 号扇区，其后的第 7 号扇区分配给了 big 文件
的文件头；
 0x384~0x387：4 个字节，big 文件大小是0x154 字节；
 0x388~0x38B：4 个字节，big 文件的数据占用了3 个扇区（一个扇区大小为128 字
节，文件big 的大小为340 个字节，需要分配3 个扇区）
 0x38C~0x38F：系统将 big 文件的数据分配到第0x8、0x9、0xa 号3 个扇区中；
如果想考察big 文件的内容，需要访问这三个扇区。
（e）8 号扇区 （0x404~0x483）、9 号扇区 （0x484~0x503）、10 号扇区 （0x504~0x583）
存放big 文件的数据；
（f）小结
0x4~0x83：   0 号扇区，位示图文件头
0x84~0x103： 1 号扇区，目录表文件头
0x104~0x183；2 号扇区，位示图文件数据块
0x184~0x203：3 号扇区，目录表文件第一个数据块
0x204~0x283：4 号扇区，目录表文件第二个数据块
0x284~0x303：5 号扇区，small 文件头
0x304~0x383：6 号扇区，small 文件数据块
0x384~0x403：7 号扇区，big 文件头
0x404~0x483：8 号扇区，big 文件第 1 块数据（开始的 128 字节）
0x484~0x503：9 号扇区，big 文件第 2 块数据（中间的 128 字节）
0x504~0x583：10 号扇区，big 文件第 3 块数据（最后的 84 字节）

nachos  -D 的输出也说明了上述观点，如图 5-7 所示。

## Page 102

96

图 5-7 复制第二个文件 big 到硬盘（nachos -D）

5.7.4 删除 Nachos 硬盘上的文件
（1）nachos -r  small，删除 small 文件；
（2）hexdump -C DISK，屏幕输出如图 5-8 所示。

## Page 103

97

图 5-8 删除文件 small

删除 small 文件的过程：
（a）依据 small 文件头所提供的 small 文件数据块所在的扇区号，在位示图中
清除 samll 文件数据块所占用的扇区（6 号扇区），然后清除 samll 文件头所占用的
扇区；上图中可以看出，位示图数据所在的 2 号扇区中，0x104、0x105 的内容由
0xFF7 修改为 0x9F7，即 small 文件头所占用的 5 号扇区及数据块所占用的 6 号扇
区变为空闲；
（b）清除目录表中为 samll 文件所分配的目录项中的 inUse 位（3 号扇区中
0x184 内容 1 变为 0，即位 small 文件分配的目录项变为空闲）
（c）可以看出，删除一个文件后，该文件在目录表中文件名、文件头所占的扇
区号均未清除，只是将该目录项变为空闲；
文件头中的信息（文件大小、文件所占用的扇区数以及为文件数据分配的扇区
列表）也未清除；
文件的内容也未清除；

命令 nachos -D 的输出也说明了上述观点，如图 5-9 所示。

## Page 104

98

图 5-9 删除文件 small（nachos -D）

Nachos 调用 FileSystem::Remove(char *name) 删除 一 个 文 件 ，参见
FileSytem::Remove()，Directory::Remove()等对删除文件的实现。

因此，要恢复一个删除的文件，只要该文件的上述信息未被新建的文件覆盖，
就可以根据文件名在目录项中找到该文件所对应的项，将对应的 inUser 位置 1，
并在位示图中恢复文件头所占用的扇区号，再根据文件头的信息在位示图中恢复
文件数据所占用的扇区号即可；
上述删除文件的策略为恢复一个删除的文件带来了极大的便利； （其实 FAT 文
件系统就采用该策略）；
5.8 打开 Nachos 文件的过程

基于上述对 Nachos 磁盘布局以及对文件结构的分析， 打开一个Nachos 文件的过
程为：
1、将存放到固定位置的目录表的文件头读到内存中； （这里是1 号扇区）
2、 根据目录表的文件头找到目录表的存放位置， 将目录表的数据读到内存中； （3、

## Page 105

99

4 号扇区）
3、根据要打开文件文件名查找目录项，如果文件不存在，返回错误信息；如果文
件存在，从该文件目录表项中获取要打开文件的文件头；
4、将该文件头读到内存中，称为活动的 inode；
5、返回打开文件的文件描述符；
