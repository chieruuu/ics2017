#include "common.h"

#define DEFAULT_ENTRY ((void *)0x4000000)


size_t get_ramdisk_size();
void ramdisk_read(void *buf, off_t offset, size_t len);


uintptr_t loader(_Protect *as, const char *filename) {
  // TODO();

  size_t ramdisk_size = get_ramdisk_size();
  // 将整个 ramdisk 的内容从偏移量 0 开始，读到 DEFAULT_ENTRY 处
  ramdisk_read((void *)DEFAULT_ENTRY, 0, ramdisk_size);


  return (uintptr_t)DEFAULT_ENTRY;
}
