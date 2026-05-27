#include "common.h"
#include "fs.h"

#define DEFAULT_ENTRY ((void *)0x4000000)


size_t get_ramdisk_size();
void ramdisk_read(void *buf, off_t offset, size_t len);


uintptr_t loader(_Protect *as, const char *filename) {
  // TODO();

  // 使用文件名来指定加载的程序了
  int fd = fs_open(filename, 0, 0); 
  size_t size = fs_filesz(fd);      
  fs_read(fd, DEFAULT_ENTRY, size); 
  fs_close(fd);                     
  
  return (uintptr_t)DEFAULT_ENTRY;
}
