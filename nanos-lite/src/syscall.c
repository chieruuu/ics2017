#include "common.h"
#include "syscall.h"
#include "fs.h"

extern int mm_brk(uint32_t new_brk);

_RegSet* do_syscall(_RegSet *r) {
  uintptr_t a[4];
  a[0] = SYSCALL_ARG1(r); // 系统调用号
  a[1] = SYSCALL_ARG2(r); // fd
  a[2] = SYSCALL_ARG3(r); // buf
  a[3] = SYSCALL_ARG4(r); // len

  switch (a[0]) {
    case SYS_none:
      SYSCALL_ARG1(r) = 1;
      break;

    case SYS_exit:
      _halt(a[1]);
      break;

    case SYS_brk:
      // a[1] 通常存放的是系统调用的第一个参数（即新的 brk 地址）
      // 将 mm_brk 分配物理页的结果返回给寄存器
      r->eax = mm_brk(a[1]); 
      break;

    // 文件系统相关的系统调用
    case SYS_open:
      SYSCALL_ARG1(r) = fs_open((const char *)a[1], a[2], a[3]);
      break;

    case SYS_read:
      SYSCALL_ARG1(r) = fs_read(a[1], (void *)a[2], a[3]);
      break;

    case SYS_write:
      SYSCALL_ARG1(r) = fs_write(a[1], (const void *)a[2], a[3]);
      break;

    case SYS_lseek:
      SYSCALL_ARG1(r) = fs_lseek(a[1], a[2], a[3]);
      break;

    case SYS_close:
      SYSCALL_ARG1(r) = fs_close(a[1]);
      break;

    default: 
      panic("Unhandled syscall ID = %d", a[0]);
  }
  return NULL; 
}
