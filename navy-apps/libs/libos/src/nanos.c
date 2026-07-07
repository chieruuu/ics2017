#include <unistd.h>
#include <stdint.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <assert.h>
#include <time.h>
#include "syscall.h"

// TODO: discuss with syscall interface
#ifndef __ISA_NATIVE__

// FIXME: this is temporary

// _syscall_() 是用户程序访问 Nanos-lite 系统调用服务的统一入口。它本身不实现具体的 read、write、open 等功能，而是负责按照约定把系统调用号和参数放入指定寄存器，然后执行 int $0x80，主动触发一次系统调用异常，使控制流进入 Nanos-lite 的系统调用处理流程。
int _syscall_(int type, uintptr_t a0, uintptr_t a1, uintptr_t a2){
  int ret = -1;
  asm volatile("int $0x80": "=a"(ret): "a"(type), "b"(a0), "c"(a1), "d"(a2));
  return ret;
}

// 用户程序退出时触发 SYS_exit 系统调用
void _exit(int status) {
  _syscall_(SYS_exit, status, 0, 0);
}

// 用户层打开文件，封装 SYS_open
int _open(const char *path, int flags, mode_t mode) {
  return _syscall_(SYS_open, (uintptr_t)path, flags, mode);
}

// _write() 是用户态对 write 系统调用的封装函数，它把文件描述符、缓冲区地址和长度传递给 _syscall_()，最终通过 int $0x80 进入内核，由 Nanos-lite 完成实际的写操作。
int _write(int fd, void *buf, size_t count){
  // _exit(SYS_write);
  return _syscall_(SYS_write, fd, (uintptr_t)buf, count);
}



extern char _end; // program break一开始的位置位于_end
static intptr_t program_break = (intptr_t)&_end;


// 用户程序 malloc()
//   ↓
// 库函数 _sbrk()
//   ↓
// _syscall_(SYS_brk, new_brk)
//   ↓
// int $0x80
//   ↓
// Nanos-lite do_syscall()
//   ↓
// mm_brk(new_brk)
//   ↓
// 分配物理页并建立页表映射
// 给用户程序的 malloc() 提供堆区增长能力，让 malloc 可以动态扩大程序可用内存
void *_sbrk(intptr_t increment){
  intptr_t old_break = program_break;
  intptr_t new_break = old_break + increment;
  
  // 通过SYS_brk系统调用来让操作系统设置新program break
  if (_syscall_(SYS_brk, new_break, 0, 0) == 0) {
    program_break = new_break;
    return (void *)old_break; // 将旧program break的位置作为_sbrk()的返回值返回
  }
  return (void *)-1;
}

// 用户层 read 的底层实现，封装 SYS_read
int _read(int fd, void *buf, size_t count) {
  return _syscall_(SYS_read, fd, (uintptr_t)buf, count);
}

// 用户层关闭文件，封装 SYS_close
int _close(int fd) {
  return _syscall_(SYS_close, fd, 0, 0);
}

// 移动文件读写指针，即改变当前读到文件的位置，封装 SYS_lseek
off_t _lseek(int fd, off_t offset, int whence) {
  return _syscall_(SYS_lseek, fd, offset, whence);
}

// The code below is not used by Nanos-lite.
// But to pass linking, they are defined as dummy functions

// not implement but used
int _fstat(int fd, struct stat *buf) {
  return 0;
}

int execve(const char *fname, char * const argv[], char *const envp[]) {
  assert(0);
  return -1;
}

int _execve(const char *fname, char * const argv[], char *const envp[]) {
  return execve(fname, argv, envp);
}

int _kill(int pid, int sig) {
  _exit(-SYS_kill);
  return -1;
}

pid_t _getpid() {
  _exit(-SYS_getpid);
  return 1;
}

char **environ;

time_t time(time_t *tloc) {
  assert(0);
  return 0;
}

int signal(int num, void *handler) {
  assert(0);
  return -1;
}

pid_t _fork() {
  assert(0);
  return -1;
}

int _link(const char *d, const char *n) {
  assert(0);
  return -1;
}

int _unlink(const char *n) {
  assert(0);
  return -1;
}

pid_t _wait(int *status) {
  assert(0);
  return -1;
}

clock_t _times(void *buf) {
  assert(0);
  return 0;
}

int _gettimeofday(struct timeval *tv) {
  assert(0);
  tv->tv_sec = 0;
  tv->tv_usec = 0;
  return 0;
}

int _fcntl(int fd, int cmd, ... ) {
  assert(0);
  return 0;
}

int pipe(int pipefd[2]) {
  assert(0);
  return 0;
}

int dup(int oldfd) {
  assert(0);
  return 0;
}

int dup2(int oldfd, int newfd) {
  assert(0);
  return 0;
}

pid_t vfork(void) {
  assert(0);
  return 0;
}

#endif
