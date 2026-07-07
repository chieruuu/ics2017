#ifndef __ARCH_H__
#define __ARCH_H__

#include <am.h>

#define PMEM_SIZE (128 * 1024 * 1024)
#define PGSIZE    4096    // Bytes mapped by a page

// 修改 RegSet,结合硬件压栈和 pusha 指令的 x86 规范（栈向下生长，先压入的高地址位于结构体尾部）：
struct _RegSet {
  // 保存通用寄存器
  uintptr_t edi, esi, ebp, esp, ebx, edx, ecx, eax;
  // 标识事件类型/中断号，例如系统调用中断号
  int       irq;
  // error_code 与异常错误码位置对齐
  // eip, cs, eflags 供 iret 返回时恢复
  uintptr_t error_code, eip, cs, eflags;
};

// 从 _RegSet 保存的寄存器现场中取出系统调用号和参数
#define SYSCALL_ARG1(r) ((r)->eax)
#define SYSCALL_ARG2(r) ((r)->ebx)
#define SYSCALL_ARG3(r) ((r)->ecx)
#define SYSCALL_ARG4(r) ((r)->edx)

#ifdef __cplusplus
extern "C" {
#endif

#ifdef __cplusplus
}
#endif
#endif
