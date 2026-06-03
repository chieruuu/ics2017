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

  uintptr_t va = (uintptr_t)DEFAULT_ENTRY;
  size_t offset = 0;

  while (offset < size) {
    void *pa = new_page();

    // 清零新物理页
    uint8_t *p = (uint8_t *)pa;
    for (int i = 0; i < PGSIZE; i++) {
      p[i] = 0;
    }

    // 建立用户虚拟地址到物理页的映射
    _map(as, (void *)(va + offset), pa);

    fs_lseek(fd, offset, SEEK_SET);

    size_t len = size - offset;
    if (len > PGSIZE) {
      len = PGSIZE;
    }

    // 注意：读入物理页 pa，不是读入 va
    fs_read(fd, pa, len);

    offset += PGSIZE;
  }

  fs_close(fd);
  return (uintptr_t)DEFAULT_ENTRY;
}
