# os

## Page 106

100

第 6 章 扩展 Nachos 的文件系统（实验 5）
6.1 目的
理解文件系统中文件操作的实现方法，如文件打开、读、写、扩展、定位、关闭
等；
理解如何管理硬盘空闲块；
创建文件时，如何为文件分配目录项及文件头（FCB）；
理解文件扩展时，如何为要扩展的数据查找并分配空闲块；
理解文件扩展后，文件大小是如何记录与保存的；
文件被删除后，如何回收为其分配的资源，如文件头、目录项、硬盘块等；
拓展：有精力的同学可进一步尝试多级目录（目录树）的设计与实现方法。
根据上述工作， 总结操作系统 （如Nachos） 读写文件， 以及对文件追加数据的过
程与步骤（如操作系统需要操作哪些文件系统的控制信息，如何操作的等） 。
6.2 任务
目前 Nachos 实现的文件系统存在诸多限制，其中之一是文件大小不能扩展，即
无法在已经存在的文件尾部追加数据；
该实验的任务就是让你修改 Nachos 的文件系统，以满足：
（1）文件创建时，其大小可初始化为 0；
（2）当一个文件写入更多的数据时，其大小可随之增大；
（3）要求能够在从一个文件的任何位置开始写入数据，即能够正确处理命令行
参数 -ap, -hap,及-nap；
例如， 如果一个文件的大小为100 字节，当从其偏移量 50（第一个字节的偏移量
是 0）开始写入 100 个字节后，该文件的大小应该为 150 字节，如图 6-1 所示。

图 6-1 文件的扩展

Nachos 的文件系统包括如下模块：

## Page 107

101

• class Disk          //see ../machine
• class SynchDisk     //see ../filesys
• class BitMap        //see ../userprog
• class FileHeader     //see ../filesys
• class OpenFile      //see ../filesys
• class Directory      //see ../filesys
• class FileSystem     //see ../filesys

其文件系统结构如图 6-2 所示。
该实现在../lab5 下完成，需要将；
如果直接在../filesys 中完成，由于../lab5 下的两个文件 fstest.cc 与 main.cc 是专门
为实验 5 设计的，需要将其复制到../filesys 中。

图 6-2 Nachos 文件系统结构

拓展（选做）： 目前Nachos 文件系统仅仅实现了单级目录结构， 只有一个根目录。
可以尝试采用目录树对文件进行管理。
6.2.1 问题分析
在设计与实现该实验所要求的任务之前，首先你应该先读懂../machine 及../filesys
目录下的相关源代码（class Disk、class SynchDisk、class BitMap、class FileHeader、
class OpenFile、class Directory 及 class FileSystem 等）以及../lab5 下的两个模块 （mian.cc
及 fstest.cc），然后根据任务要求，回答下列问题：
（1）需要修改哪些模块，需要使用哪些不需要修改的模块；
（2）在那些需要修改的模块中，哪些函数需要修改，如何修改；
（3）在那些需要修改的模块中，是否需要添加函数与变量；

## Page 108

102

（4）是否需要在修改的模块中移动变量，或者从一个模块移动到另一个模块；
6.2.2 设计与实现
该实验需要在 code/lab5 目录中完成。工作目录../lab5 中有一个子目录 test，给目
录包含文件可用来几个测试你所修改后的文件系统。
../lab5 目录中已经存在 main.cc 及 fstest.cc 两个新文件， 这两个文件中包括几个新
的 Nachos 文件系统命令，用来测试你修改后的 Nachos 文件系统。main.cc 不需要修
改，fstest.cc 需要按如下提示做少量修改：
在 fstest.cc 中有两个函数 Append(…)与 NAppend(…)，其中函数 Append(…)实现
了在一个 Nachos 文件的尾部附加一个 UNIX 文件， 或从一个 Nachos 文件的中间位置
开始写入一个 UNIX 文件（取决于函数中的参数 half 的值）；NAppend(…)实现了将一
个 Nachos 文件附加到另一个 Nachos 文件的尾部。
Append(…)函数中有如下三条语句：
// Write the inode back to the disk, because we have changed it
// openFile->WriteBack();
// printf("inodes have been written back\n");

NAppend(…)函数中有如下三条语句：
// Write the inode back to the disk, because we have changed it
// openFileTo->WriteBack();
// printf("inodes have been written back\n");

当你在 OpenFile 类中自己编写代码实现了函数 WriteBack()的功能后，将上述语
句的后两条语句的注释去掉以让其执行。
注：OpenFile:: WriteBack()的功能是将该文件的文件头（FCB、i-node）写入硬盘
相应的扇区中；
阅读../lab5/fstest.cc 中的 Append()及 NAppend()函数， 以及涉及的模块 （特别
是../filesys/openfile.cc 中 OpenFile::Writeat()函数的实现），分析目前 Nachos 实现的文
件系统为什么不能对文件的大小进行扩展；

coe/lab5main.cc 模块中新添加了三个 Nachos 文件系统命令：
（a）nachos [-d f] -ap Unix_filename Nachos_filename
该命令的功能是将一个 UNIX 文件（unix_filename）附加到一个 Nachos 文件
（nachos_filename）的后面，目的是用来测试当我们在一个 Nachos 的文件尾部追加数
据后，文件大小是否会增加；
（b）nachos [-d f] -hap Unix_filename Nachos_filename
该命令的功能是从一个 Nachos 文件（nachos_filename）的中间（文件大小的 1/2）
位置开始，将一个 UNIX 文件（unix_filename）写入到该 Nachos 文件中。如果这个
UNIX 文件大于 Nachos 文件的一半，则该目录执行后，新的 Nachos 文件的大小将增
加。

## Page 109

103

上述两个命令调用了 fstest.cc 中的 Append(…)函数。
（c）nachos [-d f] -nap Nachos_filename1 Nachos_filename1
该命令的功能是将一个 Nachos 文件（unix_filename1）附加到一个 Nachos 文件
（nachos_filename2）的后面，目的是用来测试当我们在一个 Nachos 的文件尾部写入
数据时，文件大写是否会增加；
该命令调用了 fstest.cc 中的 NAppend(…)函数。
注意： 只有你在 OpenFile 类中自己编写代码实现了函数 WriteBack()的功能，并
在这两个函数 Append(…)与 NAppend(…)中去掉语句 //openFile->WriteBack();或//
openFileTo->WriteBack();注释，上述三个命令才能正常执行。

注 1：你需要根据实验 2 的内容，
（1）将需要修改的模块从其它目录（如../filesys）复制到../lab5 目录中；
（2）将../filesys 目录中的 arch 目录、Makefile、Makefile.local 复制到../lab5 目录
中，并根据需要对 Makefile.local 做相应的修改。
该目录下的 Makefile 内容如下：

# NOTE: this is a GNU Makefile.  You must use "gmake" rather than "make".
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
include ../lab5/Makefile.local
#include ../vm/Makefile.local
#include ../filesys/Makefile.local

#include ../Makefile.dep
include ../Makefile.common

endif # MAKEFILE_FILESYS

Makefile.local 文件内容如下：

## Page 110

104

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
DEFINES := $(DEFINES:FILESYS_STUB=FILESYS)
else
INCPATH += -I../lab5  -I../userprog -I../filesys
DEFINES += -DFILESYS_NEEDED -DFILESYS
endif

endif # MAKEFILE_FILESYS_LOCAL

注 2：采取分而治之的策略
实现时，可以采取分而治之的策略， 如先根据你的设计方案在需要修改的模块（.cc
及.h）中定义相应的接口函数，暂时不需要编写函数体，编译通过后，再逐个对接口
进行实现；每完成一个目标，重新编译进行测试，防止一次修改太多导致无法差错与
纠错。
6.3 对新文件系统进行测试
在../lab5 目录下参照 6.4 完成文件扩展的实现与测试；
详细的测试过程见 6.4。
我们的测试需要一个干净的 Nachos 硬盘。删除原来的硬盘 DISK，再利用命令
nachos -f 新建一个 Nachos 硬盘 DISK。
然后，按顺序运行下列 Nachos 文件系统命令：

nachos -cp test/small small  //复制 Linux 文件 small 到 Nachos 文件系统中（DISK 盘）
nachos -ap test/small small  //将 Linux 文件 small 附加到 Nachos 文件 small 的尾部
nachos -cp test/empty empty  //复制 Linux 文件 empty 到 Nachos 文件系统中（DISK 盘）
nachos -ap test/medium empty /将 Linux 文件 medium 附加到 Nachos 文件 empty 的尾部

运行 nachos -D，屏幕输出系统转储的信息，内容大致如下：

## Page 111

105

Bit map file header:
FileHeader contents.   File size: 128. File blocks:
2
File contents:
\ff\7\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0
Directory file header:
FileHeader contents.   File size: 200. File blocks:
3 4
File contents:
\1\12\11@\5\0\0\0small\0\0\0\0G\5\8\1H\5\8\8\0\0\0empty\0\0\0\0\0\0\0\0G
\5\8\0\0\0\0\0\0\0\00\0\0\0\e0\12\11@\0\12\11@\10G\5\8X\13\0\0\d0\15\11@
\18\0\0\0\0\12\11@\c8\12\11@\80G\5\8\18\0\0\0‘\0\0\0\0\0\0\0\0\0\0\0\2\0
\0\0\a0F\5\8\0\0\0\0\0\0\0\0\18\0\0\0
\0\0\0\0\1\0\0\0\a8D\5\8\0\11\0\0\c8\15\11@H\0\0\0\f8\12\11@\f8\12\11@\0F
\5\8\0\0\0\0\0\0\0\00\0\0\0\e0\12\11@\0\12\11@\90D\5\8\c8\15\11@HH\5\8\18
\0\0\0
Bitmap set:
0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10,
Directory contents:
Name: small, Sector: 5
FileHeader contents.   File size: 168.   File blocks:
6 7
File contents:
small file small file small file\asmall file small file small
file\a***end of file***\asmall file small file small file\asm
all file small file small file\a***end of file***\a
Name: empty, Sector:  8
FileHeader contents.   File size: 162. File blocks:
9 10
File contents:
medium file medium file medium file\amedium file medium file med
ium file\amedium file medium file medium file\amedium file medi
um file medium file\a***end of file***\a

No threads ready or runnable, and no pending interrupts.
Assuming the program completed.
Machine halting!

Ticks: total 8490, idle 8000, system 490, user 0
Disk I/O:  reads 16, writes 0
Console I/O:  reads 0, writes 0
Paging: faults 0
Network I/O: packets received 0, sent 0

Cleaning up...

从上述系统转储信息中可以看出，

## Page 112

106

（1）bitmap 文件在 Nachos 硬盘的第 1 个扇区中， 大小是128 字节（1 个扇区），
从中也可以看到该文件的内容；文件 bitmap 的 i-node 默认存储在硬盘的第 0 号扇区
中。
（2）目录文件（文件目录表）占用 200 字节（2 个扇区） ，目录文件的数据块在
第 3、4 扇区中，其 i-node 处于第 1 号扇区中（默认） ；
（3） 文件small 大小是 168 字节（占用 2 个扇区），它的 i-node 在第 5 号扇区中，
数据块存储在第 6、7 号扇区中。

还需要运行 nachos -hap 等命令以测试你所设计实现的 Nachos 文件系统在各种情
况下都正常运行。
6.4 扩展文件的实现与测试
nachos -ap UnixFile NachosFile 将一个 UNIX 文件 UnixFile 附加到 Nachos 文件
NachosFile（在硬盘 DISK 中）之后；
nachos -hap UnixFile NachosFile 将一个 UNIX 文件 UnixFile 从 Nachos 文件
NachosFile 的中间开始写入，覆盖 NachosFile 后半部分内容，如果 UnixFile 文件的长
度大于 NachosFile 的一半，将在 NachosFile 后面追加 UnixFile 尚未写完的数据。
nachos -nap fromNachosFile  toNachosFile 将 Nachos 硬盘 DISK 中的 Nachos 文件
fromNachosFile 附加到另一个 Nachos 文件 toNachosFile 尾部；
可以看出，上述三个 Nachos 命令都涉及到对 Nachos 文件的扩展；
main.cc 中关于参数的处理部分可以看出，nachos -cp 命令调用的是../lab5/fstest.cc
中的 Copy()函数，nachos -ap 与 nachos -hap 命令调用的是../lab5/fstest.cc 中的 Append()
函数，nachos -nap 命令调用的是../lab5/fstest.cc 中的 NAppend()函数。
注：../lab5/ fstest.cc 与../filesys/ fstest.cc 两个文件的内容不用。
6.4.1 nachos -ap 与 nachos -hap 命令的实现
../lab5/fstest.cc 中的 Append()函数调用了 OpenFile::Write()，OpenFile::Write()又调
用了 OpenFile::WriteAt()，OpenFile::WriteAt()试图从文件尾追加另一个文件内容。
分析 OpenFile::WriteAt()的实现，首先 OpenFile::WriteAt() 从要写入文件的文件
头中获取长度（fileLength = hdr->FileLength()），如果开始写入的位置是文件尾，则函
数退出，使文件无法扩展（if ((numBytes <= 0) || (posi tion >= fileLength))  return 0; ）；
同时，即使要开始写入的位置不在文件尾，但如果从该位置开始写入的数据过多，超
出了原文件的长度，超出部分也不再写入 （  if ((position + numBytes) > fileLength)
 numBytes = fileLength - position; // numBytes 是要写入文件的字节数），也使文件
扩展操作无法进行。
如果取消将上述两个约束，数据是可以从文件尾部追加， 但由于文件数据扩展后，
文件头三元组<文件长度， 占用扇区数， 扇区列表>中的数据并没有更新， 因此这种扩
展是无意义的；更为严重的是，如果扩展的数据很多，文件最后的一个扇区原来剩余
的空间无法容纳，数据无法确定剩余将写在何处，要么造成数据丢失，要么占用或覆

## Page 113

107

盖其它的扇区空间（文件系统管理用的扇区或者其它文件的扇区），造成系统崩溃。
因此，Nachos 文件系统扩展功能主要是修改 OpenFile::WriteAt()函数：
（1）修正上面提到的两个约束；
（2）如果要扩展数据不多，原来文件的最后一个扇区的剩余空间足以容纳，需
要修改文件头中的文件长度，然后将文件头写回硬盘原来文件头所占用的扇区中；
（3）如果原来文件的最后一个扇区的剩余空间无法容纳要扩展的数据，需要为
这些数据分配新的扇区， 则需要修该空闲块管理使用的位示图文件以及文件头三元组
中的三个数据，并将它们适时写回到硬盘原来的扇区中；
因此文件扩展操作需要涉及的内容有：OpenFile 类、FileHeader 类、BitMap 类、
FileSystem 类以及 fstest.cc 中的 Append()函数及 NAppend()函数等；
需要修改的文件及函数：
（1）修改 OpenFile::WriteAt()，允许从文件尾部开始写数据，并可为要写入的数
据分配新的扇区；
（2）修改 FileSystem 类，添加空闲块位示图文件的硬盘读写操作；
（3）修改 OpenFile::OpenFile()及 OpenFile::WriteBack()， 实现文件头的硬盘读写；
（4）修改 FileHeader::Allocate()，为添加的数据分配硬盘块（扇区）；
（5）修改 fstest.cc 的 Append()函数， 使下次的写指针指向新写入数据的尾部，并
在扩展操作结束后调用 OpenFile::WriteBack()将修改后的文件头写入硬盘；

nachos -ap 命令具体实现方案（仅供参考）：
1、修改 OpenFile::WriteAt()
目的：允许从文件尾开始写数据；
（1）分析 main.cc， 命令nachos -cp 调用的是函数 Append() （参见../lab5/fstest.cc）；
（ 2 ） Append() 函数 调用了 OpenFile::Write() ， OpenFile::Write() 又 调用了
OpenFile::WriteAt()，因此考虑如何修改 OpenFile::WriteAt()成员函数以实现文件的扩
展；
（3）对 OpenFile::WriteAt()函数的修改
只需修改两个不能对文件进行扩展的两个约束即可，后续代码保持不变；
OpenFile::WriteAt()的两个约束：

if ((numBytes <= 0) || (position >= fileLength))   //约束 1
   return 0;  // check request
if ((position + numBytes) > fileLength)         // 约束 2
numBytes = fileLength - position;

将第一个约束修改为：

int fileLength = hdr->FileLength();  //第一次调用返回值是从硬盘读出的文件头中的值，
                              //后续的每次调用都是获取的我们重载的
//FileHeader::Allocate()中修改的值（numBytes）

## Page 114

108

if ((numBytes <= 0) || (position > fileLength))  //约束 1
   return -1;   //参数错误

对于第二个约束，如果条件(position > fileLength)成立，说明文件需要扩展；
（a）如果原来文件最后一个扇区的剩余空间足以容纳要写入的 numBytes 个
字节，就不需要为写入操作分配新的扇区，在原文件的最后一个扇区中写入
数据即可；但要修改文件头中文件大小属性；文件写操作结束后将文件头写
回硬盘原来的扇区中；
（b）如果 原来文件最后一个扇区 的剩余 空间 太小 ，无法 容纳 要写入的
numBytes 个字节， 就需要为写入操作分配新的扇区，在原文件的最后一个扇
区写满后，将剩余数据写入新分配的扇区中；
注：这里也可以根据被追加文件最后一个盘块剩余的空间，以及要追加内容
的大小， 计算出需要的数据块， 更新文件头三元组<文件长度， 占用扇区数，
扇区列表>，然后将追加数据写入到相应的数据块中。
（c）这里要修改文件头中文件大小属性，同时要将新分配的扇区在空闲块管
理位示图中对应的位置 1（已分配），然后将位示图写回硬盘原来的扇区中；
文件写操作结束后将文件头写回硬盘原来的扇区中；
因此，将第二个约束修改形如：

if ((position + numBytes) > fileLength) {  //约束 2
int incrementBytes = (position + numBytes) – fileLength;
    BitMap *freeBitMap = fileSystem-> getBitMap();    //自己实现
    bool hdrRet;
hdrRet = hdr->Allocate(freeBitMap, fileLength, incrementBytes);  //自己实现
    if ( !hdrRet )   //  Insuficient Disk Space, or File is Too Big
       return -1;
    fileSystem-> setBitMap(freeBitMap)； //自己实现
}
// OpenFile::WriteAt()中的后续代码不需修改，保持不变

2、修改 FileSystem 类，增加 setBitMap()与 getBitMap()
功能：从硬盘读取空闲块位示图文件，内容被修改后再将其写回硬盘；
目前在 FileHeader::Allocate()中调用， 可以将setBitMap()与 getBitMap()
与 FileHeader 的读写放在一起，以减少对硬盘的访问次数；
当文件 需要扩展时，获取 空闲块 位示图文件 （BitMap *freeBitMap =
fileSystem-> getBitMap()），然后判断是否需要为写入数据新分配扇区，如果
需要 为扩展数据 新分配 扇区，就修改新分配扇区 在位示图对应 位的状态
（hdr->Allocate(freeBitMap, fileLength, incrementBytes)），然后写回硬盘原来
的扇区（fileSystem-> setBitMap(freeBitMap)）；

## Page 115

109

其中，getBitMap()与 setBitMap()完成从硬盘读取位示图文件与将位示图
文件写回硬盘操作；
getBitMap() 调用 了 ../userprog/bitmap.cc 中 BitMap 类的
FetchFrom(OpenFile * )，setBitMap()调用了 BitMap 类的 WriteBack(OpenFile
*)完成。
fileSystem 中的 FileSystem 类没有定义实现 getBitMap()与 setBitMap()，
需要你自己实现；
直观上，类 FileSystem 在其构造函数中，维护了两个一直处于打开状态
的文件句柄 OpenFile* freeMapFile 与 OpenFile* directoryFile;directoryFile ，
freeMapFile = new OpenFile(FreeMapSector)，File* directoryFile;directoryFile =
new OpenFile(DirectorySector)， 一个是硬盘 DISK 上的位示图文件， 一个DISK
上的目录文件（参见./filesys/filesys.h 与./filesys/filesys.cc），我们可以直接使
用它们实现对 DISK 上位示图文件与目录文件的读与写操作（BitMap 类中位
示图的 读写函数 FetchFrom(OpenFile * )与 WriteBack(OpenFile * )就是使用
freeMapFile 实现的），由于这两个 OpenFile 对象是 FileSystem 类的私有变量，
因此需要在 FileSystem 类中定义实现 getBitMap()与 setBitMap()；
这两个函数的代码形如：

BitMap* FileSystem::getBitMap() {
  //numSector: DISK 上总扇区数（共有 32*32=1024 个扇区）
   BitMap *freeBitMap = new BitMap(numSector);
   freeBitMap->FetchFrom(freeMapFile);
   return freeBitMap;
}

void FileSystem::setBitMap(BitMap* freeMap) {
   freeMap->WriteBack(freeMapFile);
}

3、修改 OpenFile::OpenFile()及 OpenFile::WriteBack()
目的：将修改后的文件头写回硬盘；
OpenFile 类维护了一个 FileHeader 类对象 hdr（参见 Openfile 的构造函
数，其代码如下）：

OpenFile::OpenFile(int sector)
{
    hdr = new FileHeader;
    hdr->FetchFrom(sector);
    seekPosition = 0;
}
可以看出，构造函数从硬盘的扇区 sector 中读取该文件的文件头（FCB
或 i-node），并将读写指针（偏移量）设置为开始位置（0）；

## Page 116

110

注 ： FileHearder:: FetchFrom(int sectorNumber) 函 数 从 硬 盘 的 扇 区
sectorNumber 中读取 一个 文件的头文件信息， FileHearder:: WriteBack(int
sectorNumber)函数将一个文件的头文件写到硬盘的扇区 sectorNumber 中；
因此，需要在 OpenFile 类中定义一个私有变量，如 int hdrSector，在构
造函数中记录该文件头所在的扇区号，以便 FetchFrom()函数 WriteBack()函
数使用；代码形如：

OpenFile::OpenFile(int sector)
{
    hdr = new FileHeader;
    hdr->FetchFrom(sector);
    seekPosition = 0;
hdrSector=sector;   /打开文件的文件头所在的扇区号
}

构造函数 OpenFile(int sector) 通过 FileHeader::FetchFrom(int sector) 从硬
盘读取并维护一个打开文件的文件头 hdr， 私有变量hdrSector 记录了该文件
头所在的扇区号，因此，需要通过 FileHeader::WriteBack(int sector)实现函数
OpenFile::WriteBack()，在文件头被修改后将其回写到硬盘的扇区 hdrSector
中。代码形如：

void OpenFile::WriteBack() {
   hdr-> WriteBack(hdrSector);
}

4、修改 FileHeader::Allocate()
目的：为要写入的文件数据分配硬盘空间；（FileHeader::Allocate()）
      写入数据可能利用文件的最后一个扇区的剩余空间，也可能为其新分
配扇区（硬盘块）；
（1）FileHeader 构造函数
FileHeader 没有显式定义构造函数，编译器使用的是默认的构造函数，
导致为一个文件所分配的文件头 在有效数据之后 可能含有一些无用的 数据
（但不影响使用），但这些无效数据可能影响对 hexdump -C DISK 输出的数
据进行分析，可以在 FileHeader 的构造函数中对文件头内容进行清除，代码
形如：

FileHeader:: FileHeader()
{
    numBytes=0;      //文件大小
    numSectors=0;     //文件扇区数
    for (int i=0;i<NumDirector;i++)  // NumDirector=30：文件最多拥有的扇区数

## Page 117

111

      dataSectors[i]=0;  /文件扇区索引表/
}

（2）FileHeader::Allocate()
FileHeader::Allocate(BitMap *freeMap, int fileSize)函数根据文件大小为文
件分配所需的所有扇区块，并在位示图中标记所分配的扇区块，设置头文件
三元组 < numBytes, numSectors, dataSectors[30] > ， 我 们 可 以 重 载
FileHeader::Allocate(BitMap *freeMap, int fileSize, int incrementBytes)，以根据
要扩展的数据大小 incrementBytes 判断是否需要分配新的扇区块，并更新文
件头三元组；

原 FileHeader::Allocate()函数的代码如下：

Bool FileHeader::Allocate(BitMap *freeMap, int fileSize)
{
    numBytes = fileSize;
    numSectors  =  divRoundUp(fileSize, SectorSize);
    if (freeMap->NumClear() < numSectors)
     return FALSE;  // not enough space

    for (int i = 0; i < numSectors; i++)
       dataSectors[i] = freeMap->Find();
    return TRUE;
}

语句 hdr->Allocate(freeBitMap, fileLength, incrementBytes)判断是否需要
为写入数据分配新的扇区，如果需要就为其分配，并更新位示图及文件头三
元组；重载后的 FileHeader::Allocate()代码形如：

Bool FileHeader::Allocate(BitMap *freeMap, int fileSize, int incrementBytes)  {
if (numSectors > 30)    //限定每个文件最多可分配 30 个扇区
   return false;        //超出限定的文件大小（文件最大限定 128*30 个字节）
if ( (fileSize==0) &&( incrementBytes>0) ) {  //在一个空文件后追加数据
    if (freeMap->NumClear() <1)     //至少需要一个扇区块
       return false;      //磁盘已满，无空闲扇区可分配
//为添加数据先分配一个空闲磁盘块，并更新文件头信息
dataSectors[0] = freeMap-Find();
numSectors = 1;
numBytes = 0;
}
numBytes=fileSize;
int offsetr= numBytes % SectorSize;  //原文件最后一个扇区块数据偏移量
int newSectorBytes = increment  - (SectorSize - (offset + 1));
//最后一个扇区块剩余空间足以容纳追加数据, 不需分配新的扇区块

## Page 118

112

if (newSectorBytes < =  0 ) {
    numBytes = numBytes + incrementBytes;   //更新文件头中的文件大小
    return TRUE;
}
//最后一个扇区的剩余空间不足以容纳要写入的数据，分配新的磁盘块
int moreSectors = divRoundUp(newSectorBytes, SectorSize);  //新加扇区块数
if (numSectors + moreSectors > 30)
   return FALSE;  //文件过大，超出 30 个磁盘块
if (freeMap->NumClear() < moreSectors)  //磁盘无足够的空闲块
    return false;
//没有超出文件大小的限制，并且磁盘有足够的空闲块
for ( int i = numSectors; i < numSectors + moreSectors; i++ )
dataSectors[i] =  freeMap->Find();
numBytes = numBytes + incrementBytes;   / /更新文件大小
numSectors = numSectors + moreSector;    //更新文件扇区块数
return TRUE;
}
注：应该在文件扩展结束后，将文件头写入硬盘
4、修改 fstest.cc 的 Append()
（1）修改写指针
对 fstest.cc 中的 Append()函数还要做少量修改， while{ … } 循环中的去掉语句
start += amountRead 的注释，使每次写操作都是从上次写入的数据之后的位置开始进
行（第一次是从 start 开始，默认是从文件尾或文件中间开始写入）；
（2）将文件头写回硬盘
fstest.cc 中 的 Append() 函 数 调 用了 我们 修 改 后 的 OpenFile::WriteAt()函数 ，
OpenFile::WriteAt()函数调用了函数 FileHeader::Allocate()（重载），FileHeader::Allocate()
根据每次写入的数据修改文件头三元组，但一直在内存中，尚未写回硬盘，因此在
fstest.cc 中的 Append()函数中写操作结束后， 应该调用 OpenFile::WriteBack()将修改后
的文件头写回到硬盘的相应的扇区中。
代码大致如下：

void Append(char *from, char *to, int half)   //nachos -ap UNIX_from nachos_to
                                     //nachos -hap UNIX_from nachos_to
{
    FILE *fp;
    OpenFile* openFile;
    int amountRead, fileLength;
    char *buffer;

   int start; //start position for appending
//--------------------------------------------------------------------
// Open UNIX file
    if ((fp = fopen(from, "r")) == NULL) {
printf("Couldn't open source file \"%s\".\n", from);
return;

## Page 119

113

    }

// Figure out length of UNIX file
    fseek(fp, 0, 2);
    fileLength = ftell(fp);
    fseek(fp, 0, 0);

    if (fileLength == 0)
    {
printf("Nothing to append from file \"%s\".\n", from);
return;
    }
// Nachos file
if ( (openFile = fileSystem->Open(to)) == NULL)
{
   if (!fileSystem->Create(to, 0))
{
   printf("Couldn't create destination file \"%s\" to append.\n", to);
   fclose(fp);
   return;
}
openFile = fileSystem->Open(to);
}
ASSERT(openFile != NULL);
start = openFile->Length();
fileLength=openFile->Length();
if (half)    //从文件中间位置开始添加
 start = start / 2;

openFile->Seek(start);
// Append the data in TransferSize chunks
buffer = new char[TransferSize];     //TransferSize=10
while ((amountRead = fread(buffer, sizeof(char), TransferSize, fp)) > 0)
{
int result;
result = openFile->Write(buffer, amountRead);
if (result < 0)   //文件过大，或空闲磁盘块不足
{
printf("\nERROR!!!!!!\n");
printf("Insuficient Disk Space, or File is Too Big!\n");
printf("Writting Terminated.\n\n");
break;
}
ASSERT(result == amountRead);
start += amountRead;
} //emd of while
delete [] buffer;
openFile->WriteBack();  //将文件头写回硬盘
DEBUG('f',"inodes have been written back\n");
// Close the UNIX and the Nachos files

## Page 120

114

delete openFile;
fclose(fp);
}

至此，对 fstest.cc 中的 Append()函数的修改全部完成，可以利用 nachos -ap 及
nachos -hap 测试你的修改。
6.4.2 nachos -nap 的实现
分析 fstest.cc 中 的 NAppend() 函数 可以 看出 ， NAppend() 函数也是 调用
OpenFile::Write() 实现 文件的写操作， 我们 也知道， OpenFile::Write() 通过 调用
OpenFile::WriteAt()实现，我们已经修改了 OpenFile::WriteAt()，实现了从文件的任何
位置开始写入数据；
因此，你只需在 fstest.cc 中的 NAppend()函数中与 Append()做同样的修改即可：
去掉语句 start += amountRead 及 openFileTo->WriteBack();的注释；
代码大致如下：

void NAppend(char *from, char *to)   //nachos -nap nachos_from nachos_to
{
    OpenFile* openFileFrom;
    OpenFile* openFileTo;
    int amountRead, fileLength;
    char *buffer;

    //  start position for appending
    int start;

    if (!strncmp(from, to, FileNameMaxLen))
    {
printf("Source and destination should be different files.\n");
return;
}
if ( (openFileFrom = fileSystem->Open(from)) == NULL)
{
printf("Source file \"%s\" does not exist.\n", from);
return;
}
fileLength = openFileFrom->Length();
if (fileLength == 0)
{
printf("NAppend: nothing to append from file \”%s\”\n", from);
return;
}
if ( (openFileTo = fileSystem->Open(to)) == NULL)
{
// file "to" does not exits, then create one
if (!fileSystem->Create(to, 0))

## Page 121

115

{
printf("Couldn't create destination file \"%s\" to append.\n", to);
   printf("File already exists, or file too big, or files on disk over 12, or insufficient
disk space.\n");
delete openFileFrom;
return;
}
openFileTo = fileSystem->Open(to);
}
ASSERT(openFileTo != NULL);
// append from position "start"
start = openFileTo->Length();
openFileTo->Seek(start);
fileLength=openFileTo->Length();
// Append the data in TransferSize chunks
buffer = new char[TransferSize];
openFileFrom->Seek(0);
while ( (amountRead = openFileFrom->Read(buffer, TransferSize)) > 0)
{
int result;
result = openFileTo->Write(buffer, amountRead);
if (result < 0)
{
printf("\nERROR!!!!!!\n");
printf("Insuficient Disk Space, or File is Too Big!\n");
printf("Writting Terminated.\n\n");
break;
}
ASSERT(result == amountRead);
start += amountRead;
}  //end of while
delete [] buffer;
openFileTo->WriteBack();   //将文件头写回磁盘
DEBUG('f',"inodes have been written back\n");
// Close both Nachos files
delete openFileTo;
delete openFileFrom;
}  //end of NAppend(char *from, char *to)

6.4.3 nachos 文件系统测试
一、测试内容：
1. Nachos 文件系统的几个命令
nachos -f，nachos -D，nachos -r，nachos -cp，nachos -ap，nachos -hap，nachos -nap，
nachos -l，nachos -p 等（参见 main.cc 中关于文件的操作命令）；
2．Nachos 文件系统的限制

## Page 122

116

最多可创建多少个文件，每个文件最大是多少字节等；

二、测试过程：
（1）为容易识别硬盘 DISK 信息的改变，将../file/test/下的 small 文件的内容修改
为”This is a small file.”，
类似的，将../file/test/下的 medium 文件的内容修改为”This is a medium file.”，并
设置多行；
将../file/test/下的 big 文件的内容修改为”This is a big file.”，并设置更多的多行；
为便于识别在 DISK 上的文件内容，你也可以在该目录下建立其它的文本文件，
内容自定；
（2）nachos -f ，在硬盘 DISK 上初始化一个 Nachos 文件系统；
（3）nachos -D 及 hexdump -C DISK 考察 Nachos 在硬盘 DISK 上初始化的文件
系统情况；
包括空闲块位示图的头文件 （0 号扇区） 、 空闲块位示图文件数据块（2 号扇区）、
目录表头文件（1 号扇区）、目录表数据块（目录表）（3、4 号扇区）
（4）nachos -cp test/small smal， 复制test 目录下的 UNIX 文件 small 到 DISK 中；
（5）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
包括空闲块位示图的头文件 （0 号扇区） 、 空闲块位示图文件数据块（2 号扇区）、
目录表头文件（1 号扇区）、目录表数据块（目录表）（3、4 号扇区）、文件 small 的头
文件、文件 small 的数据块等信息；
看看 0~6 号扇区有哪些改变；
（6）nachos -ap test/small small，将 test 目录下的 UNIX 文件 samll 附加到 Nachos
文件 small 中；测试为一个已存在的文件追加数据；
（7）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
查看系统是否将 small 文件的内容扩展到 small 文件原扇区的剩余空间中；
（8）nachos -ap test/big small，将 UNIX 文件 big 附加到一个 small 中；测试为文
件分配新扇区的功能；
（9）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
    考察系统是否将 samll 文件原扇区的剩余空间写满后，为 small 分配新的扇
区块，写入 big 的内容；
（10）nachos -ap test/medium medium ，测试给一个空文件追加数据的 功能；在
Append()中如果 DISK 中不存在文件 medium，将会自动创建一个空的 medium 文件，
然后将 test/medium 文件内容追加到 Nachos 空文件 medium 中；
（11）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
（12）nachos -ap test/big small ，将 UNIX 文件 big 附加到一个 small 中；测试
Nachos 为 small 新分配的扇区块的位置，即 Nachos 是否为 small 分配不连续的扇区
块，理解操作系统中索引分配的机理；
（13）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
在执行（12）之前，由于 small 的数据块之后的扇区是 medium 文件的文件头及

## Page 123

117

其数据块，因此， （12）执行后，系统会在 medium 文件之后为 small 分配新的扇区；
体现出 small 文件的数据块在硬盘上不是连续的，体现出文件数据块索引分配的
特点；
（14）nachos -hap test/medium small，测试从 small 的中间写入文件的功能；
（15）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
查看系统是否在 small 的中间写入文件 test/medium 的内容；
（16）nachos -nap medium small，测试将一个 nachos 文件附加到另一个 nachos 文
件的功能；
（17）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
查看系统是否将 nachos 文件 medium 附加到 nachos 文件 small 的尾部；
（18）nachos -r small，测试文件删除功能，以及删除后硬盘 DISK 的信息变化；
（19）nachos -D 及 hexdump -C DISK 查看硬盘 DISK 中的文件信息；
考察位示图数据块、目录表数据块、small 的文件头以及 small 文件内容有哪些变
化；
（20）测试 nachos -l（列目录），nachos -p small（显示 small 的内容）等命令；
（21）反复运行 nachos -ap test/big small ，测试 nachos 文件系统中对一个文件长
度的限制（一个文件最多可分配 30 个扇区，每个扇区 128 字节，因此文件最大限制
为 3KB）；
（22）反复运行 nachos -ap 或 nachos -cp 在硬盘 DISK 上新建文件，测试 nachos
文件系统中最多可创建多少个文件（nachos 采用一级目录，最多有 10 个目录项，因
此对多可存储 10 个文件）；
（23）测试其它你想测试的内容，并利用 nachos -D 及 hexdump -C DISK 查看结
果是否是你的预期。
