# os

## Page 73

67

第 4 章 利用信号量实现线程同步（实验 3）
4.1 目的
（1）进一步理解 Nachos 中如何创建线程；
（2）理解 Nachos 中信号量与P、V 操作是如何实现的
（3）如何创建与使用 Nachos 的信号量
（4）理解 Nachos 中是如何利用信号量实现 producer/consumer problem；
（5）理解 Nachos 中如何测试与调试程序；
（6）理解 Nachos 中轮转法（RR）线程调度的实现；
4.2 任务与要求
该实验在目录../code/lab3 中完成。
完成该实验后，要求你：
（1）生产者-消费者模型；
（2）结合../threads/sysch.cc，理解并掌握Nachos 内核中信号量及 P、V 操作的实
现方法；
（3）结合../threads/thread.cc 和 threadtest.cc，理解并掌握线程的创建与使用；
（4）结合../threads/scheduler.cc，理解并掌握就绪队列的管理及线程的调度；
（5） 结合../monitor/ prodcons++.cc，综合理解线程的创建、 信号量的创建与使用；
（6）结合../threads/ system.cc, Timer.cc，Interrupt.cc 的相关代码，理解Nachos 对
参数-rs 的处理过程，及时间片轮转线程调度的实现；

该实验的工作 目录../code/lab3 中提供了几个文件 ：main.cc, prodcons++.cc,
ring.cc 和 ring.h.
其中，文件 ring.cc 和 ring.h 定义并实现了一个环形缓冲区的类 Ring，供生
产者与消费者访问。这两个文件不需要做任何修改。
main.cc在../threads/main.cc的基础上做了一定的修改，在此直接使用
即可，不需要做任何修改。
../threads/main.cc中在初始化 Nachos 内核后调用了 ThreadT est()函数以
测试 Nachos 内核中线程的创建、上下文切换等功能。code/lab3 目录中的 mian.cc 没
有调用ThreadTest()函数，而是调用了文件 prodcons++.cc 中的 ProdCons()函数。
prodcons++.cc 中给出了一个生产者/消费者进程的同步框架，需要你利用 Nachos
已实现的功能（如创建线程、创建信号量以及 P、V 操作等功能）补充完善代码，以
完成生产者及消费者线程的创建与它们之间的同步。
文件 prodcons++.cc 包含涉及到的数据结构以及函数的接口。 你可以根据文件中

## Page 74

68

给出的详细的注释添加相应的代码，完成设计工作。
在 code/lab3 目录所对应的命令终端中运行 make，可编译生成 Nachos 系统，只
是由于prodcons++.cc 中缺少必要的代码，无法正常运行。
设计步骤与要求：
1．在 code/lab3 目录中，
（a）阅读 main.cc，理解 Nachos 生产者与消费者线程的启动过程；
（b）详细阅读 ring.h 及 ring.cc，深刻理解缓冲池的构造以及 put 与get 函数。
（c）详细阅读 并深刻理解 prodcons++.cc 的程序结构，依据其中的注释 ，在
prodcons++.cc 中添加或修改相应的代码，满足设计要求。
（d）利用 make 编译生成新的Nachos，并测试其功能是否满足设计要求；
2. 分析../threads/threadtest.cc，理解利用 Thread::Fork()创建线程的方法；
分析 Thread::Fork() ，理解内核创建线程的过程；
分析../threads/synch.cc，理解 Nachos 中信号量是如何实现的；
分析../monitor/prodcons++.cc，理解信号量的创建与使用方法；
分析 Thread::Fork() , Thread::Yiled(),  Thread::Sleep(), Thread::Finish() ,, Scheduler::
Scheduler::ReadyToRun(), Scheduler::FindNextToRun(), Scheduler::Run()等相关函数，理
解线程调度及上下文切换的工作过程；
分析 Nachos 对参数-rs 的处理过程，理解时钟中断的实现，以及 RR 调度算法的
实现方法；
3. 在理解上述Nachos 工作机理的基础上， 补充或修改目录lab3 中 prodcons++.cc
中的代码，利用 Nachos 实现的线程与信号量机制完善一个 producer/consumer problem
测试程序。
4. 根据生产者/消费者问题的功能定义，你的实现应该满足如下条件:
（1）生产者线程所产生的所有的消息，都应该被消费者接收并保存到输出文件
中（tem_0，temp_1，…）
（2）每个消息只能被接收一次且在文件保存一次
（3）来自于同一个生产者的消息，以及被同一个消费者接收到的消息，在文件
保存的顺序应该按其序号升序排列；
例如，对于有两个生产者与两个消费者的情况下，如果每个生产者分别生产 4 个
消息，其运行结果应该形如：

• the  contents  of  tmp_0:

producer id --> 0; Message number  --> 0;
producer id --> 0; Message number  --> 1;
producer id --> 1; Message number   --> 3;

• the  contents  of  tmp_1:

producer id --> 0; Message number  --> 2;

## Page 75

69

producer id --> 0; Message number  --> 3;
producer id --> 1; Message number  --> 0;
producer id --> 1; Message number  --> 1;
producer id --> 1;  Message number  --> 2;

如果其中一个文件为空，可以按照语法./nachos -rs seed-number运行 Nachos，其
中参数-rs 用于启动Nachos 时创建一个定时器设备，seed-number是随机数种子，Nachos
根据该随机数种子产生一个时间间隔，每隔一段时间产生一次定时器中断，实现按时
间片轮转（RR）线程调度，实现线程的分时，参见../threads/system.cc 中函数 Initilize()
对参数 rs 的处理。分析../machine/interrupt.cc 中的函数 voidInterrupt::OneTick()理解
Nachos 是如何实现 RR 调度算法。 （提示：定时器中断每隔一段时间调用一次
currentThread->Yield()，让当前线程主动释放 CPU，重新调度其它线程运行） ，
如果运行 nachos 不使用-rs 参数，系统不创建定时器设备，也不会实现定时器中
断；

4.3 背景知识
4.3.1 线程的创建
回顾../threads/threadtest.cc 中函数 ThreadTest()如何创建一个线程；

void SimpleThread(_int which)
{
    int num;

    for (num = 0; num < 5; num++) {
 printf("*** thread %d looped %d times\n", (int) which, num);
        currentThread->Yield();
    }
}

void ThreadTest()
{
    DEBUG('t', "Entering SimpleTest");

    Thread *t = new Thread("forked thread");
    t->Fork(SimpleThread, 1);  //线程体是SimpleThread(1)，注意参数1 的传递

    SimpleThread(0);
}

Thread 类的构造方法构造了一个 new 线程；

## Page 76

70

Thread::Thread(char* threadName)
{
    name = threadName;
    stackTop = NULL;
    stack = NULL;
    status = JUST_CREATED;
#ifdef USER_PROGRAM
    space = NULL;    // 用户线程内存标识
#endif
}

4.3.1 信号量

并发进程或线程之间的同步 机制有多种，信号量是最常用的一种 解决方案。
Nachos 在程序../threads/synch.cc 中利用Semaphore 类实现了一种信号量机制及相应的
P、V 操作，这里的实现与教材中介绍的信号量有所不同， 具体可阅读./threads/synch.cc。
（参见1.2.2 信号量）
../monitor/ prodcons++.cc 中函数 ProdCons()也给出了信号量的创建与使用相关实
例。

建立信号量：

Semaphore  *mutex ,*nempty, *nfull;

  mutex = new Semaphore("mutex", 1);
  nempty = new Semaphore("nempty", BUFF_SIZE);
  nfull = new Semaphore("nfull", 0);

其后就可以使用信号量提供的P()、V()操作实现线程的互斥与同步；如：

     nempty->P();  //同步在前
     mutex->P();   // 互斥在后
    mutex ->V();
     nfull->V();

4.3.2 生产者/消费者问题
生产者/消费者问题所描述的模型在操作系统中被广泛采用。生产者与消费者均
可访问共享内存中的一个环形缓冲区（ring buffer）。生产者生产出产品后将其放入环
形缓冲区，而消费者从环形缓冲区中取出产品进行消费。当环形缓冲区满时生产者阻
塞直到环形缓冲区有空时将其唤醒继续执行；同样，当环形缓冲区为空时消费者阻塞

## Page 77

71

直到环形缓冲区非空时将其唤醒继续执行。因此，生产者与消费者需要一种同步机制
对它们之间的操作加以控制。
4.3.3 参考代码
可参考../monitor/ prodcons++.cc 中对生产者-消费者模型的部分实现；
在../lab3/prodcons++.cc 的函数 void ProdCons()中，根据生产者-消费者模型的思
想，创建一个互斥信号量 mutex 与两个同步信号量 nempty 与 nfull，初值分别是 1、
BUFF_SIZE 和0。（参见../threads/ synch.cc 及 synch.h 对信号量及 P、V 的定义）。
然后创建了几个生产者线程与消费者线程，在这些线程中利用 Nachos 提供的信
号量类实现生产者与消费者互斥访问缓冲池 Ring。

//----------------------------------------------------------------------
// ProdCons
//  Set up semaphores for shared round buffer and
// create and fork producers and consumer threads
//----------------------------------------------------------------------
void  ProdCons()
{
int i;
DEBUG('t', "Entering ProdCons");
// Put the code to construct all the semaphores here.
// ....
mutex = new Semaphore("mutex", 1);
nfull = new Semaphore("nfull", 0);
nempty = new Semaphore("nempty", BUFF_SIZE);

// Put the code to construct a ring buffer object with size BUFF_SIZE here.
//利用 Nachos 提供的 Ring 类创建一个缓冲池对象 ring（参见../lab3/ring.cc）
ring = new Ring(BUFF_SIZE);

//利用../threads/thread.cc 中void Thread::Fork(V oidFunctionPtr func, _int arg)
//创建N_PROD 个生产者线程，让其执行代码Producer(_int which)，如：
// create and fork N_PROD of producer threads
for (i=0; i < N_PROD; i++)
{
      // this statemet is to form a string to be used as the name for produder i.
      sprintf(prod_names[i], "producer_%d", i);

      // Put the code to create and fork a new producer thread using
      //     the name in prod_names[i] and
      //     integer i as the argument of function "Producer"
      //  ...

     //关于线程的创建，可参阅../threads/threadtest.cc 中线程创建与使用的示例

## Page 78

72

      //线程名为"producer_1"，"producer_2"等

      produces[i] = new Thread(prod_names[i]);

      //该线程执行producer 函数，并将参数i 的值传给producer 函数，
//即执行 producer(i)
      //调用Fork()后，该线程处于就绪状态，并放到就绪队列尾部
      //参见Thread::Fork(V oidFunctionPtr func, _int arg)及
//Scheduler::ReadyToRun (Thread *thread)

produces[i] -> Fork(producer,i);
 };
//再参照该上述方法创建几个消费者线程
// create and fork N_CONS of consumer threads
    for (i=0; i < N_CONS; i++)
    {
      // this statemet is to form a string to be used as the name for
      // consumer i.
      sprintf(cons_names[i], "consumer_%d", i);
      // Put the code to create and fork a new consumer thread using
      //     the name in cons_names[i] and
      //     integer i as the argument of function "Consumer"
      //  ...
      consumers[i] = new Thread(cons_names[i]);
      consumers[i]->Fork(Consumer, i);

    };

}

对于生产者线程的执行的代码void Producer(_int which)，主要工作是将产品放入
缓冲池，但放入操作需要利用定义的信号量进行同步；

//----------------------------------------------------------------------
// Producer
//  Loop N_MESSG times and produce a message and put it in the
//      shared ring buffer each time.
// "which" is simply a number identifying the producer thread.
//
//----------------------------------------------------------------------
void Producer(_int which)
{
    int num;

## Page 79

73

    slot *message = new slot(0,0);  //参见ring.cc 中的slot 类

//  This loop is to generate N_MESSG messages to put into to ring buffer
//   by calling  ring ->Put(message). Each message carries a message id
//   which is represened by integer "num". This message id should be put
//   into "value" field of the slot. It should also carry the id
//   of the producer thread to be stored in "thr ead_id" field so that
//   consumer threads can know which producer generates the message later
//   on. You need to put synchronization code
//   before and after the call ring ->Put(message). See the algorithms in
//   page 182 of the textbook.

    for (num = 0; num < N_MESSG ; num++) {
      // Put the code to prepare the message here.
      // ...
      message->value = num;
message-> thread_id = which;

      // Put the code for synchronization before  ring ->Put(message) here.
      // ...
      nempty->P();  //同步在前
      mutex->P();   //互斥在后

      ring->Put(message);

      // Put the code for synchronization after  ring ->Put(message) here.
      // ...
mutex ->V();
nfull ->V();
    }
}

利用类似的方法完善下述消费者线程代码。

//----------------------------------------------------------------------
// Consumer
//  endless loop to fetch messages from the ring buffer and
//      record these message in the corresponding file.
//
//----------------------------------------------------------------------
void
Consumer(_int which)
{
    char str[MAXLEN];
    char fname[LINELEN];
    int fd;

    slot *message = new slot(0,0);

## Page 80

74

    // to form a output file name for this consumer thread.
    // all the messages received by this consumer will be recorded in
    // this file.
    sprintf(fname, "tmp_%d", which);

    // create a file. Note that this is a UNIX system call.
    if ( (fd = creat(fname, 0600) ) == -1)
    {
 perror("creat: file create failed");
 exit(1);
    }

    for (; ; ) {

      // Put the code for synchronization before ring->Get(message) here.
      // ...

      ring->Get(message);

      // Put the code for synchronization after ring->Get(message) here.
      // ...

      // form a string to record the message
      sprintf(str,"producer id --> %d; Message number --> %d;\n",
  message->thread_id,
  message->value);
      // write this string into the output file of this consumer.
      // note that this is another UNIX system call.
      if ( write(fd, str, strlen(str)) == -1 ) {
     perror("write: write failed");
     exit(1);
   }
    }
}

4.3.4 测试
假设有 3 个生产者，2 个消费者。每个生产者向缓冲池中写入 5 个消息。
运行./nachos，文件 tmp_1 可能是一个空文件，tmp0 中的内容可能是：

producer id --> 0; Message number --> 0;
producer id --> 0; Message number --> 1;
producer id --> 0; Message number --> 2;
producer id --> 0; Message number --> 3;
producer id --> 0; Message number --> 4;
producer id --> 1; Message number --> 0;

## Page 81

75

producer id --> 1; Message number --> 1;
producer id --> 1; Message number --> 2;
producer id --> 1; Message number --> 3;
producer id --> 1; Message number --> 4;
producer id --> 2; Message number --> 0;
producer id --> 2; Message number --> 1;
producer id --> 2; Message number --> 2;
producer id --> 2; Message number --> 3;
producer id --> 2; Message number --> 4;

上述运行结果可以看出，ProdCons()中创建的三个生产者与四个消费者会依次顺
序执行。当第 0 号生产者将自己的 5 个消息放入缓冲池后，第 1、2 号生产者再依次
放入各自的5 个消息。然后 2 个消费者依次取出三个生产者放入的消息。。
出现上述结果的原因是 Nachos 默认采用 FCFS 调度算法。要想出现下图所示的
效果，需要修改 Nachos 的调度算法，让这些生产者与消费者分时并发。
可在运行 Nachos 时利用参数-rs 创建一个定时器设备（Timer） ，如nachos -rs 5 ，
以实现抢先式的时间片轮转线程调度算法（RR），实现生产者线程与消费者线程之间
的分时操作；
运行结果将会形如：
文件 tmp_0：
producer id --> 1; Message number --> 0;
producer id --> 1; Message number --> 1;
producer id --> 0; Message number --> 0;
producer id --> 2; Message number --> 1;

文件 tmp_1：
producer id --> 1; Message number --> 2;
producer id --> 1; Message number --> 3;
producer id --> 1; Message number --> 4;
producer id --> 2; Message number --> 0;
producer id --> 2; Message number --> 2;
producer id --> 0; Message number --> 1;
producer id --> 2; Message number --> 3;
producer id --> 0; Message number --> 2;
producer id --> 0; Message number --> 3;
producer id --> 0; Message number --> 4;
producer id --> 2; Message number --> 4;

## Page 82

76

上述结果两个文件 tmp_0 与 tmp_1 都不为空，且取出的消息编号也不连续，说明
两个消费者分时执行，会各自取出消息并写入自己的文件中。同时，三个生产者也会
分时执行。说明 Nachos 采用了抢先式线程调度算法（RR）。
思考：如何将 FCFS 修改成 RR？
