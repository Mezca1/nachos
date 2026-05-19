// exception.cc 
//	Entry point into the Nachos kernel from user programs.
//	There are two kinds of things that can cause control to
//	transfer back to here from user code:
//
//	syscall -- The user code explicitly requests to call a procedure
//	in the Nachos kernel.  Right now, the only function we support is
//	"Halt".
//
//	exceptions -- The user code does something that the CPU can't handle.
//	For instance, accessing memory that doesn't exist, arithmetic errors,
//	etc.  
//
//	Interrupts (which can also cause control to transfer from user
//	code into the Nachos kernel) are handled elsewhere.
//
// For now, this only handles the Halt() system call.
// Everything else core dumps.
//
// Copyright (c) 1992-1993 The Regents of the University of California.
// All rights reserved.  See copyright.h for copyright notice and limitation 
// of liability and disclaimer of warranty provisions.

#include "copyright.h"
#include "system.h"
#include "syscall.h"
#include "addrspace.h"
#include "bitmap.h"
#include "synch.h"

static void
AdvanceProgramCounter() // 更新 PC 指针，使其指向下一条指令，防止 syscall 重复执行
{
    machine->WriteRegister(PrevPCReg, machine->ReadRegister(PCReg));
    machine->WriteRegister(PCReg, machine->ReadRegister(NextPCReg));
    machine->WriteRegister(NextPCReg, machine->ReadRegister(PCReg) + 4);
}

static char *
CopyUserString(int userAddr) // 从用户地址空间拷贝字符串到内核
{
    const int maxStringLength = 256;
    char *buffer = new char[maxStringLength];
    int value = 0;
    int i = 0;

    for (; i < maxStringLength - 1; i++) {
	if (!machine->ReadMem(userAddr + i, 1, &value)) {
	    break;
	}
	buffer[i] = (char) value;
	if (buffer[i] == '\0') {
	    return buffer;
	}
    }
    buffer[i] = '\0';
    return buffer;
}

static int
CopyFromUser(int userAddr, char *buffer, int size) // 从用户空间拷贝数据块到内核缓冲区
{
    int value = 0;

    for (int i = 0; i < size; i++) {
	if (!machine->ReadMem(userAddr + i, 1, &value)) {
	    return i;
	}
	buffer[i] = (char) value;
    }
    return size;
}

static int
CopyToUser(int userAddr, const char *buffer, int size) // 将内核缓冲区数据拷贝到用户空间
{
    for (int i = 0; i < size; i++) {
	if (!machine->WriteMem(userAddr + i, 1, (int) ((unsigned char) buffer[i]))) {
	    return i;
	}
    }
    return size;
}

static void
RunForkedUserProcess(_int arg)
{
    AddrSpace *space = (AddrSpace *) arg;

    currentThread->space = space;
    currentThread->space->InitRegisters();
    currentThread->space->RestoreState();
    machine->Run();
    ASSERT(FALSE);
}

static SpaceId
ExecSystemCall(int fileNameAddr) // Exec 系统调用实现：创建新进程并运行
{
    char *fileName = CopyUserString(fileNameAddr);
    OpenFile *executable = fileSystem->Open(fileName);
    if (executable == NULL) {
	delete [] fileName;
	return -1;
    }

    ProcessControlBlock *pcb = CreateProcess(currentThread->processId); // 为新进程分配 PCB 和 PID
    if (pcb == NULL) {
	delete executable;
	delete [] fileName;
	return -1;
    }

    AddrSpace *space = new AddrSpace(executable, pcb->pid);
    delete executable;

    if (!space->IsValid()) {
	delete space;
	DestroyProcessRecord(pcb->pid);
	delete [] fileName;
	return -1;
    }

    Thread *thread = new Thread(fileName);
    thread->space = space;
    thread->processId = pcb->pid;
    pcb->thread = thread;
    pcb->space = space;
    space->Print();
    thread->Fork(RunForkedUserProcess, (_int) space); // 创建新线程并在其中运行用户程序
    return pcb->pid;
}

static int
JoinSystemCall(SpaceId pid) // Join 系统调用实现：等待子进程结束
{
    if (pid < 0 || pid >= MaxProcesses || pid == currentThread->processId) {
	return -1;
    }

    processTableLock->Acquire();
    ProcessControlBlock *pcb = GetProcess(pid);
    if (pcb == NULL || pcb->parentPid != currentThread->processId ||
	pcb->joinConsumed) {
	processTableLock->Release();
	return -1;
    }

    pcb->joinConsumed = TRUE;
    bool alreadyExited = pcb->exited;
    processTableLock->Release();

    if (!alreadyExited) {
	pcb->joinSemaphore->P(); // 阻塞当前进程直到子进程退出
    }

    int status = pcb->exitStatus;
    DestroyProcessRecord(pid);
    return status;
}

static void
ExitSystemCall(int status) // Exit 系统调用实现：结束当前进程并释放资源
{
    int pid = currentThread->processId;
    bool destroyNow = FALSE;
    ProcessControlBlock *pcb = NULL;

    processTableLock->Acquire();
    pcb = GetProcess(pid);
    if (pcb != NULL) {
	pcb->exited = TRUE;
	pcb->exitStatus = status;
	pcb->thread = NULL;
	pcb->space = NULL;
	destroyNow = (pcb->parentPid < 0);
    }
    processTableLock->Release();

    printf("Process %d exited with status %d\n", pid, status);

    machine->pageTable = NULL;
    machine->pageTableSize = 0;
    delete currentThread->space;
    currentThread->space = NULL;

    if (pcb != NULL) {
	pcb->joinSemaphore->V(); // 唤醒正在 Join 自己的父进程
	if (destroyNow) {
	    DestroyProcessRecord(pid);
	}
    }

    currentThread->Finish();
}

static int
ReadSystemCall(int bufferAddr, int size, OpenFileId id) // Read 系统调用实现：支持控制台输入
{
    if (size < 0) {
	return -1;
    }

    char *buffer = new char[size];
    int bytesRead = 0;

    if (id == ConsoleInput) {
	for (; bytesRead < size; bytesRead++) {
	    int ch = getchar();
	    if (ch == EOF) {
		break;
	    }
	    buffer[bytesRead] = (char) ch;
	    if (buffer[bytesRead] == '\n') {
		bytesRead++;
		break;
	    }
	}
	if (bytesRead > 0) {
	    bytesRead = CopyToUser(bufferAddr, buffer, bytesRead);
	}
    } else {
	bytesRead = -1;
    }

    delete [] buffer;
    return bytesRead;
}

static void
WriteSystemCall(int bufferAddr, int size, OpenFileId id) // Write 系统调用实现：支持控制台输出
{
    if (size <= 0) {
	return;
    }

    char *buffer = new char[size];
    int bytesToWrite = CopyFromUser(bufferAddr, buffer, size);

    if (id == ConsoleOutput) {
	for (int i = 0; i < bytesToWrite; i++) {
	    putchar(buffer[i]);
	}
	fflush(stdout);
    }

    delete [] buffer;
}

//----------------------------------------------------------------------
// ExceptionHandler
// 	Entry point into the Nachos kernel.  Called when a user program
//	is executing, and either does a syscall, or generates an addressing
//	or arithmetic exception.
//
// 	For system calls, the following is the calling convention:
//
// 	system call code -- r2
//		arg1 -- r4
//		arg2 -- r5
//		arg3 -- r6
//		arg4 -- r7
//
//	The result of the system call, if any, must be put back into r2. 
//
// And don't forget to increment the pc before returning. (Or else you'll
// loop making the same system call forever!
//
//	"which" is the kind of exception.  The list of possible exceptions 
//	are in machine.h.
//----------------------------------------------------------------------

void
ExceptionHandler(ExceptionType which)
{
    int type = machine->ReadRegister(2);

    if (which != SyscallException) {
	printf("Unexpected user mode exception %d %d\n", which, type);
	ASSERT(FALSE);
    }

    switch (type) {
      case SC_Halt:
	DEBUG('a', "Shutdown, initiated by user program.\n");
	interrupt->Halt();
	break;

      case SC_Exec:
	machine->WriteRegister(2, ExecSystemCall(machine->ReadRegister(4)));
	AdvanceProgramCounter();
	break;

      case SC_Join:
	machine->WriteRegister(2, JoinSystemCall(machine->ReadRegister(4)));
	AdvanceProgramCounter();
	break;

      case SC_Exit:
	ExitSystemCall(machine->ReadRegister(4));
	break;

      case SC_Read:
	machine->WriteRegister(2,
		ReadSystemCall(machine->ReadRegister(4),
			       machine->ReadRegister(5),
			       machine->ReadRegister(6)));
	AdvanceProgramCounter();
	break;

      case SC_Write:
	WriteSystemCall(machine->ReadRegister(4),
			machine->ReadRegister(5),
			machine->ReadRegister(6));
	AdvanceProgramCounter();
	break;

      default:
	printf("Unexpected system call %d\n", type);
	ASSERT(FALSE);
    }
}
