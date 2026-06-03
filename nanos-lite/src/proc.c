#include "proc.h"

#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC];
static int nr_proc = 0;
PCB *current = NULL;

uintptr_t loader(_Protect *as, const char *filename);

void load_prog(const char *filename) {
  int i = nr_proc ++;
  _protect(&pcb[i].as);

  // TODO: remove the following three lines after you have implemented _umake()

  // 第一阶段：不切换页表，不跳转用户程序
  current = &pcb[i];                     // 可以设置 current PCB，方便 mm_brk 等操作

  // 只保留这一处定义和调用
  uintptr_t entry = loader(&pcb[i].as, filename);

  // 切换到刚才为用户程序创建的地址空间，并直接跳转（PA4.1 阶段专属操作）
  _switch(&pcb[i].as);       
  ((void(*)())entry)();
}
_RegSet* schedule(_RegSet *prev) {
  return NULL;
}
