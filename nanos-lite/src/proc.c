#include "proc.h"

#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC];
static int nr_proc = 0;
PCB *current = NULL;

uintptr_t loader(_Protect *as, const char *filename);

void load_prog(const char *filename) {
  int i = nr_proc ++;
  _protect(&pcb[i].as);

  uintptr_t entry = loader(&pcb[i].as, filename);

  _Area stack;
  stack.start = pcb[i].stack;
  stack.end = stack.start + sizeof(pcb[i].stack);

  pcb[i].tf = _umake(&pcb[i].as, stack, stack, (void *)entry, NULL, NULL);
}

// 进程调度
_RegSet* schedule(_RegSet *prev) {
  if(current != NULL) {
    current->tf = prev;  // 保存当前进程的上下文
  }
  else {
    current = &pcb[0];   // 初始进程为 0 号进程
  }

  static int num = 0;
  static const int freq = 1000;

  if(num == freq) {
    // 每 1000 次中断，切换到 hello 让它输出
    current = &pcb[1];
    num = 0;
  }
  else {
    // 平时运行 pal
    current = &pcb[0];
    num++;
  }

  _switch(&current->as);  // 切换虚拟地址空间
  return current->tf;
}
