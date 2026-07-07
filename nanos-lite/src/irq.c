#include "common.h"
extern _RegSet* do_syscall(_RegSet *r);
extern _RegSet* schedule(_RegSet *prev);

// Nanos-lite 的事件分发函数，根据 AM 传入的事件类型决定后续处理方式
static _RegSet* do_event(_Event e, _RegSet* r) {
  switch (e.event) {
    case _EVENT_SYSCALL:
      do_syscall(r);
      return schedule(r);
    case(_EVENT_TRAP):
      return schedule(r);
    case(_EVENT_IRQ_TIME):
      return schedule(r);
    default: panic("Unhandled event ID = %d", e.event);
  }
  return NULL;
}

// 初始化 Nanos-lite 的中断处理机制，向 AM 注册事件处理函数
void init_irq(void) {
  _asye_init(do_event);
}
