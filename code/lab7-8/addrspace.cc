// addrspace.cc 
//	Routines to manage address spaces (executing user programs).
//
//	In order to run a user program, you must:
//
//	1. link with the -N -T 0 option 
//	2. run coff2noff to convert the object file to Nachos format
//		(Nachos object code format is essentially just a simpler
//		version of the UNIX executable object code format)
//	3. load the NOFF file into the Nachos file system
//		(if you haven't implemented the file system yet, you
//		don't need to do this last step)
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "addrspace.h"
#include "bitmap.h"
#include "noff.h"
#include "synch.h"

//----------------------------------------------------------------------
// SwapHeader
// 	Do little endian to big endian conversion on the bytes in the 
//	object file header, in case the file was generated on a little
//	endian machine, and we're now running on a big endian machine.
//----------------------------------------------------------------------

static void 
SwapHeader (NoffHeader *noffH)
{
	noffH->noffMagic = WordToHost(noffH->noffMagic);
	noffH->code.size = WordToHost(noffH->code.size);
	noffH->code.virtualAddr = WordToHost(noffH->code.virtualAddr);
	noffH->code.inFileAddr = WordToHost(noffH->code.inFileAddr);
	noffH->initData.size = WordToHost(noffH->initData.size);
	noffH->initData.virtualAddr = WordToHost(noffH->initData.virtualAddr);
	noffH->initData.inFileAddr = WordToHost(noffH->initData.inFileAddr);
	noffH->uninitData.size = WordToHost(noffH->uninitData.size);
	noffH->uninitData.virtualAddr = WordToHost(noffH->uninitData.virtualAddr);
	noffH->uninitData.inFileAddr = WordToHost(noffH->uninitData.inFileAddr);
}

//----------------------------------------------------------------------
// AddrSpace::AddrSpace
// 	Create an address space to run a user program.
//	Load the program from a file "executable", and set everything
//	up so that we can start executing user instructions.
//
//	Assumes that the object code file is in NOFF format.
//
//	First, set up the translation from program memory to physical 
//	memory.  For now, this is really simple (1:1), since we are
//	only uniprogramming, and we have a single unsegmented page table
//
//	"executable" is the file containing the object code to load into memory
//----------------------------------------------------------------------

AddrSpace::AddrSpace(OpenFile *executable, int processId)
{
    NoffHeader noffH;
    unsigned int i, size;
    int allocatedPages = 0;

    pageTable = NULL;
    numPages = 0;
    valid = FALSE;
    pid = processId;

    executable->ReadAt((char *)&noffH, sizeof(noffH), 0);
    if ((noffH.noffMagic != NOFFMAGIC) && 
		(WordToHost(noffH.noffMagic) == NOFFMAGIC))
    	SwapHeader(&noffH);
    if (noffH.noffMagic != NOFFMAGIC)
	return;

// how big is address space?
    size = noffH.code.size + noffH.initData.size + noffH.uninitData.size 
			+ UserStackSize;	// we need to increase the size
						// to leave room for the stack
    numPages = divRoundUp(size, PageSize);
    size = numPages * PageSize;

    if (numPages > NumPhysPages)
	return;

    DEBUG('a', "Initializing address space, num pages %d, size %d\n", 
					numPages, size);
// first, set up the translation 
    pageTable = new TranslationEntry[numPages];
    processTableLock->Acquire();
    if ((int) numPages > frameMap->NumClear()) {
	processTableLock->Release();
	delete [] pageTable;
	pageTable = NULL;
	numPages = 0;
	return;
    }

    for (i = 0; i < numPages; i++) {
	pageTable[i].virtualPage = i;	// for now, virtual page # = phys page #
	pageTable[i].physicalPage = frameMap->Find(); // 从全局 frameMap 中寻找一个空闲物理帧
	if (pageTable[i].physicalPage == -1) {
	    break;
	}
	pageTable[i].valid = TRUE; // 该页表项设置为有效
	pageTable[i].use = FALSE;
	pageTable[i].dirty = FALSE;
	pageTable[i].readOnly = FALSE;  // if the code segment was entirely on 
					// a separate page, we could set its 
					// pages to be read-only
	bzero(&(machine->mainMemory[pageTable[i].physicalPage * PageSize]), // 将分配到的物理页先在内存中清零
	      PageSize);
	allocatedPages++;
    }
    if (allocatedPages != (int) numPages) {
	for (i = 0; i < (unsigned int) allocatedPages; i++) {
	    frameMap->Clear(pageTable[i].physicalPage); // 释放当前虚页占用的物理帧，使其在 frameMap 中重新可用
	}
	processTableLock->Release();
	delete [] pageTable;
	pageTable = NULL;
	numPages = 0;
	return;
    }
    processTableLock->Release();

// then, copy in the code and data segments into memory
    if (noffH.code.size > 0) {
        DEBUG('a', "Initializing code segment, at 0x%x, size %d\n", 
			noffH.code.virtualAddr, noffH.code.size);
        if (!LoadSegment(executable, noffH.code.virtualAddr,
			 noffH.code.size, noffH.code.inFileAddr)) {
	    return;
	}
    }
    if (noffH.initData.size > 0) {
        DEBUG('a', "Initializing data segment, at 0x%x, size %d\n", 
			noffH.initData.virtualAddr, noffH.initData.size);
        if (!LoadSegment(executable, noffH.initData.virtualAddr,
			 noffH.initData.size, noffH.initData.inFileAddr)) {
	    return;
	}
    }
    valid = TRUE; // 设置有效标志位表示装载成功
}

//----------------------------------------------------------------------
// AddrSpace::~AddrSpace
// 	Dealloate an address space.  Nothing for now!
//----------------------------------------------------------------------

AddrSpace::~AddrSpace()
{
   if (pageTable != NULL) {
       processTableLock->Acquire();
       for (unsigned int i = 0; i < numPages; i++) {
	   if (pageTable[i].valid) {
	       frameMap->Clear(pageTable[i].physicalPage); // 释放当前虚页占用的物理帧，使其在 frameMap 中重新可用
	   }
       }
       processTableLock->Release();
       delete [] pageTable;
   }
}

//----------------------------------------------------------------------
// AddrSpace::InitRegisters
// 	Set the initial values for the user-level register set.
//
// 	We write these directly into the "machine" registers, so
//	that we can immediately jump to user code.  Note that these
//	will be saved/restored into the currentThread->userRegisters
//	when this thread is context switched out.
//----------------------------------------------------------------------

void
AddrSpace::InitRegisters()
{
    int i;

    for (i = 0; i < NumTotalRegs; i++)
	machine->WriteRegister(i, 0);

    // Initial program counter -- must be location of "Start"
    machine->WriteRegister(PCReg, 0);	

    // Need to also tell MIPS where next instruction is, because
    // of branch delay possibility
    machine->WriteRegister(NextPCReg, 4);

   // Set the stack register to the end of the address space, where we
   // allocated the stack; but subtract off a bit, to make sure we don't
   // accidentally reference off the end!
    machine->WriteRegister(StackReg, numPages * PageSize - 16);
    DEBUG('a', "Initializing stack register to %d\n", numPages * PageSize - 16);
}

//----------------------------------------------------------------------
// AddrSpace::SaveState
// 	On a context switch, save any machine state, specific
//	to this address space, that needs saving.
//
//	For now, nothing!
//----------------------------------------------------------------------

void AddrSpace::SaveState() 
{}

//----------------------------------------------------------------------
// AddrSpace::RestoreState
// 	On a context switch, restore the machine state so that
//	this address space can run.
//
//      For now, tell the machine where to find the page table.
//----------------------------------------------------------------------

void AddrSpace::RestoreState() 
{
    machine->pageTable = pageTable;
    machine->pageTableSize = numPages;
}

bool
AddrSpace::LoadSegment(OpenFile *executable, int virtualAddr,
		       int segmentSize, int inFileAddr)
{
    char *buffer = new char[segmentSize];
    int bytesRead = executable->ReadAt(buffer, segmentSize, inFileAddr);
    if (bytesRead != segmentSize) {
	delete [] buffer;
	return FALSE;
    }

    for (int i = 0; i < segmentSize; i++) {
	int addr = virtualAddr + i;
	unsigned int vpn = (unsigned int) addr / PageSize;
	unsigned int offset = (unsigned int) addr % PageSize;
	int physAddr = pageTable[vpn].physicalPage * PageSize + offset;
	machine->mainMemory[physAddr] = buffer[i];
    }

    delete [] buffer;
    return TRUE;
}

void
AddrSpace::Print()
{
    printf("Process %d page table:\n", pid); // 打印当前进程 ID
    printf("vpn\tppn\tvalid\tuse\tdirty\treadonly\n"); // 打印表头
    for (unsigned int i = 0; i < numPages; i++) {
	printf("%d\t%d\t%d\t%d\t%d\t%d\n",
	       pageTable[i].virtualPage,    // 虚拟页号
	       pageTable[i].physicalPage,   // 物理页号
	       pageTable[i].valid,          // 有效位
	       pageTable[i].use,            // 引用位
	       pageTable[i].dirty,          // 脏位
	       pageTable[i].readOnly);      // 只读位
    }
}
