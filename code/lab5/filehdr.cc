// filehdr.cc 
//	Routines for managing the disk file header (in UNIX, this
//	would be called the i-node).
//
//	The file header is used to locate where on disk the 
//	file's data is stored.  We implement this as a fixed size
//	table of pointers -- each entry in the table points to the 
//	disk sector containing that portion of the file data
//	(in other words, there are no indirect or doubly indirect 
//	blocks). The table size is chosen so that the file header
//	will be just big enough to fit in one disk sector, 
//
//      Unlike in a real system, we do not keep track of file permissions, 
//	ownership, last modification date, etc., in the file header. 
//
//	A file header can be initialized in two ways:
//	   for a new file, by modifying the in-memory data structure
//	     to point to the newly allocated data blocks
//	   for a file already on disk, by reading the file header from disk
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"

#include "system.h"
#include "filehdr.h"

//----------------------------------------------------------------------
// FileHeader::FileHeader
// 	Initialize header fields for a brand new in-memory header.
//----------------------------------------------------------------------

// 实验5：初始化新的内存文件头，明确标记未使用的直接索引项。

FileHeader::FileHeader()
{
    numBytes = 0;
    numSectors = 0;
    for (int i = 0; i < (int)NumDirect; i++) {
        dataSectors[i] = -1;
    }
}

//----------------------------------------------------------------------
// FileHeader::Allocate
// 	Initialize a fresh file header for a newly created file.
//	Allocate data blocks for the file out of the map of free disk blocks.
//	Return FALSE if there are not enough free blocks to accomodate
//	the new file.
//
//	"freeMap" is the bit map of free disk sectors
//	"fileSize" is the bit map of free disk sectors
//----------------------------------------------------------------------

bool
FileHeader::Allocate(BitMap *freeMap, int fileSize)
{ 
    // 实验5：允许创建 0 长度文件，但仍拒绝非法大小。
    if ((fileSize < 0) || (fileSize > (int)MaxFileSize)) {
        return FALSE;
    }

    numBytes = fileSize;
    numSectors  = divRoundUp(fileSize, SectorSize);
    if (numSectors > (int)NumDirect) {
        return FALSE;
    }
    if (freeMap->NumClear() < numSectors)
   	    return FALSE;		// not enough space

    for (int i = 0; i < numSectors; i++) {
	int sector = freeMap->Find();
	if (sector == -1) {
	    return FALSE;
	}
	dataSectors[i] = sector;
    }
    // 实验5：显式标记未使用的索引项，便于调试检查。
    for (int i = numSectors; i < (int)NumDirect; i++) {
	dataSectors[i] = -1;
    }
    return TRUE;
}

//----------------------------------------------------------------------
// FileHeader::Extend
// 	Increase this file to "newFileSize" bytes.
// 	Allocate additional sectors only when required.
//----------------------------------------------------------------------

// 实验5：扩展文件头，只为新增部分分配必要的数据扇区。

bool
FileHeader::Extend(BitMap *freeMap, int newFileSize)
{
    if ((newFileSize < 0) || (newFileSize > (int)MaxFileSize)) {
        return FALSE;
    }

    if (newFileSize <= numBytes) {
        return TRUE;
    }

    int newNumSectors = divRoundUp(newFileSize, SectorSize);
    if (newNumSectors > (int)NumDirect) {
        return FALSE;
    }

    int extraSectors = newNumSectors - numSectors;
    if (freeMap->NumClear() < extraSectors) {
        return FALSE;
    }

    int oldNumSectors = numSectors;
    for (int i = 0; i < extraSectors; i++) {
        int sector = freeMap->Find();
        if (sector == -1) {
            // 回滚已经分配的新扇区，保持位示图一致。
            for (int j = oldNumSectors; j < oldNumSectors + i; j++) {
                freeMap->Clear(dataSectors[j]);
                dataSectors[j] = -1;
            }
            return FALSE;
        }
        dataSectors[oldNumSectors + i] = sector;
    }

    numSectors = newNumSectors;
    numBytes = newFileSize;
    return TRUE;
}

//----------------------------------------------------------------------
// FileHeader::Deallocate
// 	De-allocate all the space allocated for data blocks for this file.
//
//	"freeMap" is the bit map of free disk sectors
//----------------------------------------------------------------------

void 
FileHeader::Deallocate(BitMap *freeMap)
{
    for (int i = 0; i < numSectors; i++) {
	ASSERT(freeMap->Test((int) dataSectors[i]));  // ought to be marked!
	freeMap->Clear((int) dataSectors[i]);
    }
}

//----------------------------------------------------------------------
// FileHeader::FetchFrom
// 	Fetch contents of file header from disk. 
//
//	"sector" is the disk sector containing the file header
//----------------------------------------------------------------------

void
FileHeader::FetchFrom(int sector)
{
    synchDisk->ReadSector(sector, (char *)this);
}

//----------------------------------------------------------------------
// FileHeader::WriteBack
// 	Write the modified contents of the file header back to disk. 
//
//	"sector" is the disk sector to contain the file header
//----------------------------------------------------------------------

void
FileHeader::WriteBack(int sector)
{
    synchDisk->WriteSector(sector, (char *)this); 
}

//----------------------------------------------------------------------
// FileHeader::ByteToSector
// 	Return which disk sector is storing a particular byte within the file.
//      This is essentially a translation from a virtual address (the
//	offset in the file) to a physical address (the sector where the
//	data at the offset is stored).
//
//	"offset" is the location within the file of the byte in question
//----------------------------------------------------------------------

int
FileHeader::ByteToSector(int offset)
{
    return(dataSectors[offset / SectorSize]);
}

//----------------------------------------------------------------------
// FileHeader::FileLength
// 	Return the number of bytes in the file.
//----------------------------------------------------------------------

int
FileHeader::FileLength()
{
    return numBytes;
}

//----------------------------------------------------------------------
// FileHeader::Print
// 	Print the contents of the file header, and the contents of all
//	the data blocks pointed to by the file header.
//----------------------------------------------------------------------

void
FileHeader::Print()
{
    int i, j, k;
    char *data = new char[SectorSize];

    printf("FileHeader contents.  File size: %d.  File blocks:\n", numBytes);
    for (i = 0; i < numSectors; i++)
	printf("%d ", dataSectors[i]);
    printf("\nFile contents:\n");
    for (i = k = 0; i < numSectors; i++) {
	synchDisk->ReadSector(dataSectors[i], data);
        for (j = 0; (j < SectorSize) && (k < numBytes); j++, k++) {
	    if ('\040' <= data[j] && data[j] <= '\176')   // isprint(data[j])
		printf("%c", data[j]);
            else
		printf("\\%x", (unsigned char)data[j]);
	}
        printf("\n"); 
    }
    delete [] data;
}
