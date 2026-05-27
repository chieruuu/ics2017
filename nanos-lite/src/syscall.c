#include "common.h"
#include "syscall.h"

_RegSet* do_syscall(_RegSet *r) {
  uintptr_t a[4];
  
  // a[0] 是系统调用号 (存放在 %eax)
  a[0] = SYSCALL_ARG1(r);
  
  // a[1] 是系统调用的第一个参数，对于 exit 来说就是退出状态码 (存放在 %ebx)
  a[1] = SYSCALL_ARG2(r); 

  switch (a[0]) {
    case SYS_none:
      // 约定 SYS_none 始终返回 1
      SYSCALL_ARG1(r) = 1; 
      break;
      
    case SYS_exit:
      // 调用底层 halt 结束程序，传入退出状态码
      _halt(a[1]); 
      break;
      
    default: 
      panic("Unhandled syscall ID = %d", a[0]);
  }


  return r; 
}
