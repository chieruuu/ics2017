#include "fs.h"


extern void ramdisk_read(void *buf, off_t offset, size_t len);
extern void ramdisk_write(const void *buf, off_t offset, size_t len);


typedef struct {
  char *name;
  size_t size;
  off_t disk_offset;
  off_t open_offset;
} Finfo;

enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB, FD_EVENTS, FD_DISPINFO, FD_NORMAL};

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
  {"stdin (note that this is not the actual stdin)", 0, 0},
  {"stdout (note that this is not the actual stdout)", 0, 0},
  {"stderr (note that this is not the actual stderr)", 0, 0},
  [FD_FB] = {"/dev/fb", 0, 0},
  [FD_EVENTS] = {"/dev/events", 0, 0},
  [FD_DISPINFO] = {"/proc/dispinfo", 128, 0},
#include "files.h"
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))

void init_fs() {
  // TODO: initialize the size of /dev/fb
}



int fs_open(const char *pathname, int flags, int mode) {
  for (int i = 0; i < NR_FILES; i++) {
    // 遍历文件记录表，比对文件名
    if (strcmp(file_table[i].name, pathname) == 0) {
      file_table[i].open_offset = 0; // 每次打开文件时，将读写指针重置为 0
      return i;                      // 返回文件记录表的下标作为文件描述符 (fd)
    }
  }
  // 如果遍历完还没有找到文件，触发异常终止程序
  assert(0); 
  
  return -1; 
}

ssize_t fs_read(int fd, void *buf, size_t len) {
  size_t file_size = file_table[fd].size;
  off_t offset = file_table[fd].open_offset;
  
  if (offset >= file_size) return 0;
  size_t read_len = (offset + len > file_size) ? (file_size - offset) : len; // 注意偏移量不要越过文件的边界 
  
  ramdisk_read(buf, file_table[fd].disk_offset + offset, read_len);
  file_table[fd].open_offset += read_len;
  return read_len;
}

ssize_t fs_write(int fd, const void *buf, size_t len) {
  // 除了写入stdout和stderr之外(用_putc输出到串口) 
  if (fd == 1 || fd == 2) {
    for (size_t i = 0; i < len; i++) {
      _putc(((char*)buf)[i]);
    }
    return len;
  }
  
  size_t file_size = file_table[fd].size;
  off_t offset = file_table[fd].open_offset;
  
  if (offset >= file_size) return 0;
  size_t write_len = (offset + len > file_size) ? (file_size - offset) : len; // 写文件时不允许超过原有文件大小 
  
  ramdisk_write(buf, file_table[fd].disk_offset + offset, write_len);
  file_table[fd].open_offset += write_len;
  return write_len;
}

off_t fs_lseek(int fd, off_t offset, int whence) {
  switch (whence) {
    case SEEK_SET:
      file_table[fd].open_offset = offset;
      break;
    case SEEK_CUR:
      file_table[fd].open_offset += offset;
      break;
    case SEEK_END:
      file_table[fd].open_offset = file_table[fd].size + offset;
      break;
    default:
      assert(0);
  }
  return file_table[fd].open_offset;
}

int fs_close(int fd) {
  return 0; // fs_close()可以直接返回0 
}


size_t fs_filesz(int fd) {
  return file_table[fd].size; // 辅助函数返回文件描述符fd所描述的文件的大小
}
