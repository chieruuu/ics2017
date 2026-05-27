#include "common.h"

_RegSet* do_syscall(_RegSet *r);

// 识别并分发系统调用
static _RegSet* do_event(_Event e, _RegSet* r) {
  switch (e.event) {
    case _EVENT_SYSCALL: 
      // 把 r 传给 do_syscall，并且直接把它的返回值 return 回去
      return do_syscall(r); 
      
    default: panic("Unhandled event ID = %d", e.event);
  }
  
  // 确保函数有返回值，解决 control reaches end 报错
  return r;
}

void init_irq(void) {
  _asye_init(do_event);
}
