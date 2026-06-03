#include "common.h"
#include "fs.h"
#include "memory.h"

#define DEFAULT_ENTRY ((void *)0x8048000)


size_t get_ramdisk_size();
void ramdisk_read(void *buf, off_t offset, size_t len);

// loader 按页加载程序
#define PGSIZE 4096

uintptr_t loader(_Protect *as, const char *filename) {
  int fd = fs_open(filename, 0, 0);
  int size = fs_filesz(fd);
  
  // 使用 uintptr_t 进行安全的地址加法计算
  uintptr_t va = (uintptr_t)DEFAULT_ENTRY; 
  
  while (size > 0) {
    // 1. 申请一页物理页
    void *pa = new_page();
    
    // 2. 映射时，将 uintptr_t 强转回 void * 以匹配 _map 的参数要求
    _map(as, (void *)va, pa);
    
    // 3. 计算并读取数据到物理页 pa
    int read_len = (size >= 4096) ? 4096 : size;
    fs_read(fd, pa, read_len);
    
    // 4. 推进地址和大小
    va += 4096;
    size -= read_len;
  }
  
  fs_close(fd);
  
  // 返回时，必须强转为 uintptr_t 匹配函数签名，消除你的编译报错！
  return (uintptr_t)DEFAULT_ENTRY; 
}
