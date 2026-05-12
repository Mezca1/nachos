# 实验报告 3：利用信号量实现线程同步（生产者-消费者）

## 1. 实验目标
本实验在 Nachos 线程环境中实现经典生产者-消费者模型，目标如下：
- 使用环形缓冲区作为共享数据结构。
- 使用信号量实现线程同步，避免竞争条件。
- 通过 P/V 操作实现“有空位才能生产、有产品才能消费”。
- 在 FCFS 与 RR 两种调度条件下观察并发行为差异。

## 2. 关键常量与共享对象
在 `prodcons++.cc` 中，本实验使用了如下参数：

```cpp
#define BUFF_SIZE 3
#define N_PROD    2
#define N_CONS    2
#define N_MESSG   4
```

含义：
- `BUFF_SIZE=3`：环形缓冲区最多容纳 3 条消息。
- `N_PROD=2`：创建 2 个生产者线程。
- `N_CONS=2`：创建 2 个消费者线程。
- `N_MESSG=4`：每个生产者固定生产 4 条消息。

全局共享对象：

```cpp
Semaphore *nempty, *nfull;
Semaphore *mutex;
Ring *ring;
```

作用说明：
- `nempty`：记录空槽数量，初值为 `BUFF_SIZE`。
- `nfull`：记录满槽数量，初值为 0。
- `mutex`：互斥访问环形缓冲区，初值为 1。
- `ring`：共享缓冲区对象，支持 `Put`/`Get`。

## 3. 同步设计与不变量
### 3.1 信号量语义
- `P()`：若资源不可用则阻塞；可用则占用一个资源。
- `V()`：释放一个资源并唤醒可能等待的线程。

### 3.2 需要保持的关键不变量
- `nempty + nfull = BUFF_SIZE`
- 任意时刻只有一个线程可在临界区操作 `ring`（由 `mutex` 保证）

### 3.3 操作顺序（必须严格一致）
- 生产者：`P(nempty) -> P(mutex) -> Put -> V(mutex) -> V(nfull)`
- 消费者：`P(nfull) -> P(mutex) -> Get -> V(mutex) -> V(nempty)`

顺序原因：
- 先 `P(nempty)` 或 `P(nfull)` 是为了先确认资源条件成立，再进入临界区。
- `mutex` 只负责“互斥”，不负责“资源数量”。
- 出临界区后再 `V(...)`，避免计数已变化但数据尚未落入/取出导致逻辑不一致。

## 4. 具体代码实现
本节给出本实验中最核心的三段实现代码。

### 4.1 Producer 生产者实现

```cpp
for (num = 0; num < N_MESSG ; num++) {
  message->thread_id = which;
  message->value = num;

  nempty->P();
  mutex->P();

  ring->Put(message);

  mutex->V();
  nfull->V();

  printf("%s put: thread_id %d, value %d\n",
         prod_names[which], message->thread_id, message->value);
}
```

实现要点：
- `message->thread_id = which`：标记消息来源生产者。
- `message->value = num`：标记消息序号。
- `nempty->P()`：无空位时阻塞生产者，避免缓冲区上溢。
- `mutex->P()` 与 `mutex->V()`：保证 `Put` 操作临界区互斥。
- `nfull->V()`：通知消费者“可消费产品 +1”。

### 4.2 Consumer 消费者实现

```cpp
for (;;) {
  nfull->P();
  mutex->P();

  ring->Get(message);

  mutex->V();
  nempty->V();

  printf("%s get: thread_id %d, value %d\n",
         cons_names[which], message->thread_id, message->value);

  sprintf(str,"producer id --> %d; Message number --> %d;\n",
          message->thread_id, message->value);
  write(fd, str, strlen(str));
}
```

实现要点：
- `nfull->P()`：无产品时阻塞消费者，避免空取。
- `ring->Get(message)`：从共享缓冲区取出消息。
- `nempty->V()`：通知生产者“空位 +1”。
- 每个消费者都写自己的 `tmp_i` 文件，便于验证并发行为。

### 4.3 ProdCons 初始化与线程创建

```cpp
nempty = new Semaphore("nempty", BUFF_SIZE);
nfull = new Semaphore("nfull", 0);
mutex = new Semaphore("mutex", 1);

ring = new Ring(BUFF_SIZE);

for (i = 0; i < N_PROD; i++) {
  sprintf(prod_names[i], "producer_%d", i);
  producers[i] = new Thread(prod_names[i]);
  producers[i]->Fork(Producer, i);
}

for (i = 0; i < N_CONS; i++) {
  sprintf(cons_names[i], "consumer_%d", i);
  consumers[i] = new Thread(cons_names[i]);
  consumers[i]->Fork(Consumer, i);
}
```

实现要点：
- 三个信号量的初始值必须正确，否则容易死锁或逻辑错误。
- `Fork(Producer, i)` / `Fork(Consumer, i)` 传入线程编号，用于区分日志与消息来源。

## 5. 执行过程示例（单次交互）
以一次“生产后消费”为例：
1. 生产者 P0 生成消息 `(thread_id=0, value=2)`。
2. `P(nempty)` 成功，说明有空槽。
3. `P(mutex)` 进入临界区，执行 `ring->Put(...)`。
4. `V(mutex)` 离开临界区，`V(nfull)` 表示新增一个可消费消息。
5. 消费者 C1 执行 `P(nfull)` 成功，再 `P(mutex)` 进入临界区。
6. 执行 `ring->Get(...)` 后 `V(mutex)`，再 `V(nempty)` 返还一个空槽。
7. C1 将该消息写入 `tmp_1`。

## 6. 正确性分析
### 6.1 互斥性
`ring->Put` 和 `ring->Get` 都在 `mutex` 保护下执行，不会并发修改缓冲区内部状态。

### 6.2 同步性
- `nempty` 保证“缓冲区不满时才允许生产”。
- `nfull` 保证“缓冲区非空时才允许消费”。

### 6.3 无忙等
等待资源时线程阻塞在 `P()`，不进行循环轮询，CPU 利用率更合理。

### 6.4 死锁风险控制
所有线程都遵守相同获取顺序（先资源计数信号量，再 `mutex`），且每次进入临界区后都能按路径释放，降低死锁风险。

## 7. 测试过程与结果验证
### 7.1 编译
在 `code/lab3` 目录执行：

```bash
make clean
make
```

### 7.2 运行与对比
默认 FCFS：

```bash
./nachos
```

RR 抢占式调度：

```bash
./nachos -rs 123
```

其中 `123` 为随机种子，用于触发时间片相关行为。

### 7.3 结果检查

```bash
cat tmp_0
cat tmp_1
```

重点检查：
- 文件中出现多条 `producer id --> x; Message number --> y;` 记录。
- 两个消费者文件都可能出现记录（RR 下更容易观察到交替消费）。
- 消息编号与生产者编号匹配，不出现非法值。

## 8. 遇到的问题与解决
- 现象：默认运行时，可能观察到“并发感不强”，常见为某个线程连续运行较久。
- 原因：Nachos 默认调度偏向非抢占行为，线程若不主动阻塞/让出，切换不频繁。
- 处理：加入 `-rs` 启动定时器中断后，线程切换更明显，更容易观察生产与消费交错执行。

## 9. 个人 AI 使用说明
- 用 AI 对照 `lab3.md` 和 `prodcons++.cc`，定位必须补充的同步点。
- 用 AI 验证 P/V 调用顺序与初值配置是否符合经典模型。
- 用 AI 辅助整理“实现代码 + 正确性分析 + 测试验证”三部分报告结构。

## 10. 问题与收获
问题：
- 默认 FCFS 条件下线程切换不够频繁，并发交错现象不够直观。
- 在实验观察层面，需要通过 `-rs` 触发定时中断，才能更清晰地对比调度差异。

收获：
- 信号量在并发同步中的两个核心用途：资源计数与临界区互斥。
- 生产者-消费者问题中“顺序正确”比“调用了信号量”更关键。
- 调度策略（FCFS/RR）会显著影响并发现象的可观测性。

## 11. 相关程序列表
### 11.1 实验核心程序（`code/lab3`）

| 文件名 | 作用说明 |
| --- | --- |
| `main.cc` | 程序入口。初始化 Nachos 后在 `THREADS` 模式下调用 `ProdCons()` 启动本实验。 |
| `prodcons++.cc` | 本实验核心实现。定义生产者/消费者线程函数、信号量同步逻辑、线程创建与启动。 |
| `ring.h` | 环形缓冲区接口与数据结构定义，包含 `slot` 与 `Ring` 类声明。 |
| `ring.cc` | 环形缓冲区实现文件，提供 `Ring::Put()` 与 `Ring::Get()`。 |
| `Makefile` | 工程总构建入口，包含本目录局部构建配置与公共构建规则。 |
| `Makefile.local` | 本实验线程配置，声明 `CCFILES`，将 `prodcons++.cc` 与 `ring.cc` 纳入编译。 |

### 11.2 构建时关联的公共模块

这些文件不是本实验新写文件，但会被 `Makefile.local` 一并编译链接：

| 路径 | 作用说明 |
| --- | --- |
| `code/threads/list.cc` | 线程相关链表结构实现，供调度与同步组件使用。 |
| `code/threads/scheduler.cc` | 线程调度器实现。 |
| `code/threads/synch.cc` | 同步原语实现（含信号量），本实验 `P/V` 操作依赖该模块。 |
| `code/threads/synchlist.cc` | 线程安全链表实现。 |
| `code/threads/system.cc` | 系统级全局对象初始化与管理。 |
| `code/threads/thread.cc` | 线程对象与上下文切换相关实现。 |
| `code/machine/interrupt.cc` | 中断机制实现，和随机让出/调度行为有关。 |
| `code/machine/timer.cc` | 定时器实现，`-rs` 参数触发抢占行为时会用到。 |
| `code/machine/stats.cc` | 统计信息记录模块。 |
| `code/machine/sysdep.cc` | 平台相关系统调用封装。 |

### 11.3 文档与运行输出文件

| 文件名 | 作用说明 |
| --- | --- |
| `lab3.md` | 实验要求说明文档。 |
| `theory.md` | 理论分析与辅助说明文档。 |
| `report.md` | 本实验报告。 |
| `nachos` | 编译生成的可执行程序。 |
| `tmp_0`、`tmp_1` | 消费者线程运行时写出的结果文件，用于验证消费记录。 |