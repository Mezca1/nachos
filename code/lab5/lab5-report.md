# 实验报告 5：Nachos 文件系统动态扩展与追加写实现

## 1. 实验目标
本实验在实验 4 理解 Nachos 文件系统磁盘布局、目录项、位示图和文件头结构的基础上，继续扩展 Nachos 原有文件系统，使普通文件不再只能在创建时一次性确定固定大小，而是可以在写入数据时按需增长。

本次实验完成的目标如下：
- 支持创建长度为 0 的 Nachos 文件。
- 支持向文件尾部追加数据，使文件长度随写入内容自动增加。
- 支持从文件中间位置开始写入，如果写入范围超过原文件末尾，则扩展文件。
- 支持实验新增命令 `-ap`、`-hap`、`-nap`。
- 在文件扩展后正确维护并写回文件头 i-node 和空闲块位示图。
- 理解文件系统中文件打开、读、写、扩展、定位、关闭等基本文件操作的实现方法。
- 理解文件系统如何管理硬盘空闲块，以及位示图在空闲块分配与回收中的作用。
- 理解创建文件时如何为文件分配目录项和文件头（FCB/FileHeader）。
- 理解文件扩展时如何为新增数据查找空闲块、分配空闲块，并更新块映射关系。
- 理解文件扩展后，文件大小如何通过文件头中的长度字段进行记录和持久化保存。
- 理解文件删除后，如何回收文件头、目录项以及数据块等文件系统资源。
- 在此基础上，进一步思考多级目录（目录树）的设计与实现方法。

## 2. 原系统问题分析
原始 Nachos 文件系统中的文件大小由 `FileHeader` 固定记录：
```cpp
int numBytes;
int numSectors;
int dataSectors[NumDirect];
```

在原实现中，`FileSystem::Create` 根据初始文件大小调用 `FileHeader::Allocate`，一次性为文件分配所有数据扇区。之后 `OpenFile::WriteAt` 写入文件时，只允许写入已有长度范围内的数据：
```cpp
if ((numBytes <= 0) || (position >= fileLength))
    return 0;
if ((position + numBytes) > fileLength)
    numBytes = fileLength - position;
```

因此，原系统存在两个限制：
1. 文件创建时必须提前确定大小，长度为 0 的文件没有数据扇区，后续不能追加。
2. 写操作超过文件末尾时会被截断，文件头中的 `numBytes`、`numSectors` 和 `dataSectors` 不会改变。

本实验的关键就是让写操作在超过 EOF 时主动申请新扇区，并将新的文件长度和数据块映射写回硬盘。

## 3. 修改模块与设计思路

### (1) FileHeader 模块
修改文件：
- `filehdr.h`
- `filehdr.cc`

主要新增和修改：
- 增加 `FileHeader()` 构造函数，初始化 `numBytes`、`numSectors`，并把未使用的 `dataSectors` 项置为 `-1`，避免脏数据影响调试输出。
- 修改 `Allocate(BitMap *freeMap, int fileSize)`，允许 `fileSize == 0`，即创建空文件时不分配数据扇区。
- 新增 `Extend(BitMap *freeMap, int newFileSize)`，用于把文件扩展到指定大小。

`Extend` 的主要逻辑：
1. 判断目标大小是否合法，不能为负数，也不能超过 `MaxFileSize`。
2. 如果 `newFileSize <= numBytes`，说明不需要扩展，直接返回成功。
3. 根据新大小计算新的扇区数 `newNumSectors`。
4. 计算需要额外分配的扇区数 `extraSectors`。
5. 检查位示图中是否有足够空闲扇区。
6. 调用 `freeMap->Find()` 分配新扇区，并追加到 `dataSectors` 后部。
7. 更新 `numSectors` 和 `numBytes`。

为了保持一致性，如果分配过程中发生异常失败，代码会回滚已经分配的新扇区，避免位示图被部分污染。

### (2) OpenFile 模块
修改文件：
- `openfile.h`
- `openfile.cc`

主要新增和修改：
- 在 `OpenFile` 中增加 `hdrSector`，记录当前文件头所在硬盘扇区。
- 新增 `OpenFile::WriteBack()`，调用 `hdr->WriteBack(hdrSector)` 将内存中的文件头写回硬盘。
- 修改 `WriteAt(char *from, int numBytes, int position)`，使其支持扩展写。
- 修改 `Read` 和 `Write`，只有读写成功时才推进 `seekPosition`。

新的 `WriteAt` 流程如下：
1. 检查参数，允许 `position == fileLength`，从而支持尾部追加。
2. 计算写入结束位置 `endPosition = position + numBytes`。
3. 如果 `endPosition > fileLength`，说明写操作会越过原文件末尾，需要扩展文件。
4. 通过 `fileSystem->GetBitMap()` 读取当前空闲块位示图。
5. 调用 `hdr->Extend(freeMap, endPosition)` 申请新增数据扇区。
6. 调用 `fileSystem->SetBitMap(freeMap)` 把更新后的位示图写回硬盘。
7. 按原有逻辑处理非扇区对齐写入：读入首尾部分扇区，拷贝数据，再把相关扇区写回。
8. 如果文件头发生变化，调用 `WriteBack()` 写回新的文件长度和数据块号。

其中，边界扇区读取没有继续调用 `ReadAt`，而是直接调用 `synchDisk->ReadSector`。原因是扩展写时 `ReadAt` 会按旧文件长度裁剪读取范围，不能可靠处理刚刚扩展出的最后一个扇区。

### (3) FileSystem 模块
修改文件：
- `filesys.h`
- `filesys.cc`

主要新增：
- `BitMap *GetBitMap()`：从磁盘中的位示图文件读取当前空闲块状态。
- `void SetBitMap(BitMap *freeMap)`：把修改后的位示图写回磁盘。

这两个接口让 `OpenFile::WriteAt` 可以在普通文件扩展时修改全局空闲块管理信息。因为文件扩展需要分配新的数据扇区，仅修改文件头是不够的，必须同步更新位示图，否则新分配的块可能被其他文件再次使用。

另外，整理了格式化分支中的资源释放逻辑，使 `freeMap`、`directory`、`mapHdr`、`dirHdr` 不依赖 debug 开关也会被释放。

### (4) fstest 测试模块
修改文件：
- `fstest.cc`

主要完成：
- 打开 `Append` 和 `NAppend` 中原本注释掉的 `openFile->WriteBack()`、`openFileTo->WriteBack()` 逻辑。
- 在追加写失败时打印错误信息。
- 修正空文件早退路径中的资源释放。

`Append` 对应命令：
- `-ap Unix_filename Nachos_filename`：把 UNIX 文件追加到 Nachos 文件尾部。
- `-hap Unix_filename Nachos_filename`：从 Nachos 文件一半位置开始写入 UNIX 文件。

`NAppend` 对应命令：
- `-nap Nachos_filename1 Nachos_filename2`：把一个 Nachos 文件追加到另一个 Nachos 文件尾部。

## 4. 实现功能的原理
本实验实现文件动态扩展的核心原理是：当写操作的结束位置超过原文件长度时，系统不再截断写入请求，而是先扩展文件的元数据和磁盘空间，再执行普通的扇区写入。

### (1) 文件追加的本质
文件追加并不是简单地把数据写到磁盘最后一个扇区后面，而是把写入起点设置为当前文件长度：
```cpp
start = openFile->Length();
openFile->Seek(start);
```

随后调用 `OpenFile::Write()`。`Write()` 内部继续调用 `WriteAt()`，此时 `position` 等于原文件长度。如果写入 `numBytes` 字节，则新文件末尾位置为：
```text
endPosition = position + numBytes
```

只要 `endPosition > fileLength`，就说明本次写入会越过原来的 EOF，文件必须扩展。

### (2) 文件扩展的控制流程
扩展写入时，`OpenFile::WriteAt()` 会先读取当前磁盘空闲块位示图：
```cpp
BitMap *freeMap = fileSystem->GetBitMap();
```

然后调用文件头的扩展函数：
```cpp
hdr->Extend(freeMap, endPosition);
```

`FileHeader::Extend()` 根据新的文件大小计算需要的数据扇区数。如果新文件需要更多扇区，就从位示图中查找空闲扇区，把这些扇区号追加到 `dataSectors` 数组中，并更新：
- `numBytes`：新的文件字节数。
- `numSectors`：新的数据扇区数量。
- `dataSectors[]`：新增数据块的扇区号。

扩展成功后，再通过：
```cpp
fileSystem->SetBitMap(freeMap);
```

把新的位示图写回磁盘。这样新增的数据块会被标记为已占用，后续创建或扩展其他文件时不会重复分配这些扇区。

### (3) 数据写入与文件头回写
文件扩展完成后，`WriteAt()` 仍然按 Nachos 原有方式处理实际数据写入：先判断写入范围涉及哪些扇区，如果写入没有按扇区边界对齐，就先读出边界扇区，保留未被覆盖的部分；再把用户数据复制到缓冲区，最后按扇区写回磁盘。

与原实现不同的是，本实验在写入完成后会调用：
```cpp
WriteBack();
```

该函数把内存中的 `FileHeader` 写回文件头所在扇区。这样文件的新长度和新分配的数据块号才能永久保存到 DISK 中。否则本次运行期间虽然内存里能看到文件变大，但 Nachos 退出后再次打开文件时，磁盘上的文件头仍然是旧内容，文件扩展就会丢失。

### (4) 中间写入与尾部追加的统一处理
`-ap`、`-hap` 和 `-nap` 最终都会落到 `OpenFile::WriteAt()` 的同一套逻辑中：
- `-ap`：写入起点是文件末尾，因此一定是追加写。
- `-hap`：写入起点是文件长度的一半，如果写入内容较长，就会覆盖后半部分并继续扩展文件。
- `-nap`：数据来源是另一个 Nachos 文件，但写入目标文件时仍然是尾部追加。

因此，本实验没有分别为三个命令写三套扩展逻辑，而是在底层 `WriteAt()` 中统一支持“写越过 EOF 时自动扩展”。这样文件系统接口更一致，也更接近真实操作系统中文件写入的处理方式。

## 5. 关键数据结构变化
本实验没有改变 Nachos 文件头在磁盘上的整体布局，仍然使用一级直接索引：
```cpp
#define NumDirect ((SectorSize - 2 * sizeof(int)) / sizeof(int))
#define MaxFileSize (NumDirect * SectorSize)
```

因此，本次实现解决的是直接索引范围内的动态扩展问题，单文件最大长度仍然受到 `MaxFileSize` 限制。扩展后的文件头仍然保存在原来的文件头扇区中，新增的数据扇区号被继续写入 `dataSectors` 数组。

扩展一次文件时，需要更新三类控制信息：
1. 文件头中的 `numBytes`：记录新的文件字节数。
2. 文件头中的 `numSectors` 和 `dataSectors`：记录新的数据扇区映射。
3. 空闲块位示图：把新分配的数据扇区标记为已占用。

## 6. 测试过程与结果

### (1) 编译
在 `code/lab5` 下执行：
```bash
make clean
make
```

结果：编译和链接成功，生成 `nachos` 可执行文件。编译过程中仍有 Nachos 原始代码常见的字符串常量转换警告，但没有阻止实验功能运行。

### (2) 测试尾部追加 `-ap`
执行：
```bash
./nachos -f
./nachos -cp test/small small
./nachos -ap test/small small
./nachos -cp test/empty empty
./nachos -ap test/medium empty
./nachos -D
```

测试文件大小：
- `test/small` 为 84 字节。
- `test/medium` 为 162 字节。
- `test/empty` 为 0 字节。

观察 `-D` 输出：
- `small` 文件大小从 84 字节扩展为 168 字节，占用 2 个数据扇区。
- `empty` 文件从 0 字节扩展为 162 字节，占用 2 个数据扇区。
- 位示图中新增的数据扇区被正确标记为已占用。

说明：尾部追加时，`WriteAt` 正确识别 `position == fileLength`，并通过 `Extend` 分配新扇区和更新文件头。

### (3) 测试中间写入 `-hap`
执行：
```bash
./nachos -f
./nachos -cp test/small small
./nachos -hap test/medium small
./nachos -D
```

`small` 原长度为 84 字节，`-hap` 从一半位置 42 字节处写入 162 字节，因此新长度应为：
```text
42 + 162 = 204
```

观察结果：
- `small` 文件大小变为 204 字节。
- 文件内容前 42 字节保留原数据，之后被 `medium` 内容覆盖和扩展。
- 文件占用 2 个数据扇区。

说明：从文件中间写入时，如果写入范围超过原 EOF，系统可以正确扩展到新的结束位置。

### (4) 测试 Nachos 文件追加 `-nap`
执行：
```bash
./nachos -f
./nachos -cp test/small small
./nachos -cp test/medium medium
./nachos -nap small medium
./nachos -D
```

预期结果：
```text
medium 新大小 = 162 + 84 = 246
```

观察结果：
- `small` 保持 84 字节。
- `medium` 从 162 字节扩展为 246 字节。
- `medium` 的文件内容末尾追加了 `small` 的完整内容。
- 位示图和文件头输出均与预期一致。

说明：Nachos 文件到 Nachos 文件的追加同样能够触发动态扩展。

## 7. 实验总结
本实验完成了 Nachos 文件系统从静态文件大小到动态扩展写的改造。核心思路是把扩展逻辑放在文件头 `FileHeader` 中，把写越界检测放在 `OpenFile::WriteAt` 中，并通过 `FileSystem` 提供的位示图读写接口维护全局空闲块状态。

通过本实验可以看出，文件追加并不只是把数据写到磁盘末尾这么简单。操作系统至少需要同步维护三部分元数据：空闲块位示图、文件头中的长度字段、文件头中的数据块索引表。如果其中任意一部分没有写回磁盘，就会出现文件长度错误、数据块丢失或扇区重复分配等问题。

本次实现仍然保留 Nachos 原有一级直接索引设计，因此单文件最大大小仍受 `NumDirect` 限制。若继续扩展，可以在后续实验中加入一级或多级间接索引，以及目录树结构，从而支持更大的文件和多级目录管理。

从文件系统操作流程角度看，Nachos 读写文件以及对文件追加数据的过程可以概括为以下几个步骤：
1. 打开文件时，系统先在目录中查找文件名对应的目录项，获得文件头所在扇区号，再将该文件头读入内存，建立 `OpenFile` 对象。
2. 读文件时，系统根据当前读位置或指定偏移量，利用文件头中的 `dataSectors[]` 将逻辑偏移转换为物理扇区号，再把相应磁盘块读入缓冲区并返回给用户。
3. 写文件时，系统先判断写入范围是否落在现有文件长度内；若只是覆盖写，则直接根据块映射定位对应扇区，并在必要时执行部分扇区读改写。
4. 若写入范围超过当前文件末尾，则需要先执行文件扩展：读取空闲块位示图，查找并分配足够的数据块，把新块号写入文件头，同时更新文件长度和扇区数。
5. 文件扩展完成后，再执行实际数据写入，并将修改后的文件头和空闲块位示图写回磁盘，以保证新增空间和新文件大小都被持久化保存。
6. 关闭文件时，内存中的打开文件对象被释放；若实现中有延迟写回策略，则需要在关闭前确保关键控制信息已经落盘。
7. 删除文件时，系统需要同时回收三类资源：目录项、文件头扇区以及文件占用的数据块，并在空闲块位示图中将这些块重新标记为空闲。

因此，无论是普通写入还是尾部追加，操作系统真正操作的都不只是“文件内容”，还包括目录、文件头、空闲块位示图等一整套文件系统控制信息。追加写的本质就是“先扩展元数据，再写入数据，再回写控制信息”，这也是本实验最核心的实现要点。

## 8. 修改的源程序清单
本次实验主要修改及新增的程序文件如下：

1. [code/lab5/filehdr.h](code/lab5/filehdr.h)
2. [code/lab5/filehdr.cc](code/lab5/filehdr.cc)
3. [code/lab5/openfile.h](code/lab5/openfile.h)
4. [code/lab5/openfile.cc](code/lab5/openfile.cc)
5. [code/lab5/filesys.h](code/lab5/filesys.h)
6. [code/lab5/filesys.cc](code/lab5/filesys.cc)
7. [code/lab5/fstest.cc](code/lab5/fstest.cc)

## 9. 实验中遇到的问题及收获

### (1) 实验中遇到的问题
1. **位示图同步问题**：最初只更新了文件头中的 `numBytes` 和 `dataSectors`，忘记将更新后的 `BitMap` 写回磁盘。导致再次运行 Nachos 时，新分配的扇区在位示图中仍显示为空闲，被其他文件占用，造成数据覆盖。
   - **解决**：在 `OpenFile::WriteAt` 中调用 `fileSystem->SetBitMap(freeMap)` 明确写回位示图。

2. **边界扇区读取截断**：在执行非对齐写入时，如果使用 `ReadAt` 读取首尾扇区，`ReadAt` 会根据旧的文件长度进行合法性检查，导致无法读取到刚刚扩展出来的扇区内容。
   - **解决**：在 `WriteAt` 中针对这种特殊情况，直接调用底层磁盘驱动 `synchDisk->ReadSector`，绕过 `ReadAt` 的长度限制。

3. **资源管理异常**：在 `FileSystem::FileSystem` 的格式化分支中，原本部分管理对象（如 `freeMap`/`directory`）的释放在某些逻辑分支下不被执行，可能导致内存泄漏或同步失败。
   - **解决**：重构了构造函数中的删除逻辑，确保所有临时申请的元数据对象在写回磁盘后都能被正确销毁。

### (2) 实验收获
1. **深入理解文件系统元数据**：通过实现动态扩展，深刻认识到文件不仅是“数据的集合”，更是“元数据（i-node）+ 数据块”的复杂映射关系。维护好一致性是文件系统设计的核心。
2. **掌握磁盘分配策略**：理解了位示图（BitMap）作为空闲块管理工具的高效性，以及如何在分配过程中处理“查找、标记、同步”这一完整流水线。
3. **强化持久化意识**：体会到在操作系统开发中，内存状态与磁盘状态同步的重要性。任何元数据的修改如果只停留在内存中而未“落盘”，都会因关机或退出而导致文件系统损坏。
4. **提升系统编程思维**：本次实验需要处理扇区对齐、临界长度判断、以及错误情况下的分配回滚，极大地锻炼了编写健壮性代码的能力。
