#include "common.h"
#include "fs.h"
#include "memory.h"

#define DEFAULT_ENTRY ((void *)0x8048000)


size_t get_ramdisk_size();
void ramdisk_read(void *buf, off_t offset, size_t len);

// loader 按页加载程序
uintptr_t loader(_Protect *as, const char *filename) {
  // TODO();
  int fd = fs_open(filename, 0, 0);
  size_t size = fs_filesz(fd);

  uintptr_t va = (uintptr_t)DEFAULT_ENTRY & ~0xfff; // 按页对齐
  size_t offset = 0;

  while (offset < size) {
    void *pa = new_page();     // 申请物理页
    memset(pa, 0, PGSIZE);     // 清零

    _map(as, (void *)(va + offset), pa); // 建立页表映射

    fs_lseek(fd, offset, SEEK_SET);

    size_t len = size - offset;
    if (len > PGSIZE) len = PGSIZE;

    fs_read(fd, pa, len);      // 读入物理页

    offset += PGSIZE;
  }

  fs_close(fd);
  return (uintptr_t)DEFAULT_ENTRY;
}
