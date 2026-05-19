// progtest.cc 
//	Test routines for demonstrating that Nachos can load
//	a user program and execute it.  
//
//	Also, routines for testing the Console hardware device.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "console.h"
#include "addrspace.h"
#include "synch.h"

static void
RunUserProcess(_int arg)
{
    AddrSpace *space = (AddrSpace *) arg;

    currentThread->space = space;
    currentThread->space->InitRegisters();
    currentThread->space->RestoreState();
    machine->Run();
    ASSERT(FALSE);
}

//----------------------------------------------------------------------
// StartProcess
// 	Run a user program.  Open the executable, load it into
//	memory, and jump to it.
//----------------------------------------------------------------------

void
StartProcess(char *filename)
{
    OpenFile *executable = fileSystem->Open(filename);
    AddrSpace *space;
    ProcessControlBlock *pcb;

    if (executable == NULL) {
	printf("Unable to open file %s\n", filename);
	return;
    }
    pcb = CreateProcess(-1); // 为第一个用户进程启动分配 PID 和 PCB
    if (pcb == NULL) {
	printf("Unable to allocate pid for %s\n", filename);
	delete executable;
	return;
    }

    space = new AddrSpace(executable, pcb->pid);
    if (!space->IsValid()) {
	printf("Unable to load executable %s\n", filename);
	delete space;
	delete executable;
	DestroyProcessRecord(pcb->pid);
	return;
    }

    currentThread->space = space;
    currentThread->processId = pcb->pid; // 将当前内核线程绑定到该 PID
    pcb->thread = currentThread;
    pcb->space = space;
    space->Print(); // 打印该进程初始页表映射

    delete executable;			// close file
    RunUserProcess((_int) space); // 开始运行第一个用户程序
}

// Data structures needed for the console test.  Threads making
// I/O requests wait on a Semaphore to delay until the I/O completes.

static Console *console;
static Semaphore *readAvail;
static Semaphore *writeDone;

//----------------------------------------------------------------------
// ConsoleInterruptHandlers
// 	Wake up the thread that requested the I/O.
//----------------------------------------------------------------------

static void ReadAvail(_int arg) { readAvail->V(); }
static void WriteDone(_int arg) { writeDone->V(); }

//----------------------------------------------------------------------
// ConsoleTest
// 	Test the console by echoing characters typed at the input onto
//	the output.  Stop when the user types a 'q'.
//----------------------------------------------------------------------

void 
ConsoleTest (char *in, char *out)
{
    char ch;

    console = new Console(in, out, ReadAvail, WriteDone, 0);
    readAvail = new Semaphore("read avail", 0);
    writeDone = new Semaphore("write done", 0);
    
    for (;;) {
	readAvail->P();		// wait for character to arrive
	ch = console->GetChar();
	console->PutChar(ch);	// echo it!
	writeDone->P() ;        // wait for write to finish
	if (ch == 'q') return;  // if q, quit
    }
}
