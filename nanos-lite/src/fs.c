#include "fs.h"


extern void ramdisk_read(void *buf, off_t offset, size_t len);
extern void ramdisk_write(const void *buf, off_t offset, size_t len);

extern void dispinfo_read(void *buf, off_t offset, size_t len);
extern void fb_write(const void *buf, off_t offset, size_t len);
extern size_t events_read(void *buf, size_t len);

// 用一个结构体描述文件系统中每个文件的信息，包括文件名、大小、在磁盘中的偏移量、当前读写指针
typedef struct {
  char *name;
  size_t size;
  off_t disk_offset;
  off_t open_offset;
} Finfo;

enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB, FD_EVENTS, FD_DISPINFO, FD_NORMAL};

/* This is the information about all files in disk. */
// file_table 是文件目录总表，用来记录系统里所有能打开的东西（文件 + 设备）
// 把 文件名 / 设备 统一翻译成一个编号 fd，让上层只用 fd 操作一切资源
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


extern int _screen_width;  // 或者直接使用 AM 暴露的屏幕宽高方法
extern int _screen_height;

// 初始化文件系统，并设置特殊文件的动态大小
void init_fs() {
  // TODO: initialize the size of /dev/fb
  // 遍历 file_table，找到 /dev/fb 并初始化其大小
  for (int i = 0; i < NR_FILES; i++) {
    if (strcmp(file_table[i].name, "/dev/fb") == 0) {
      // 屏幕大小 = 宽 * 高 * 每个像素占用的字节(4)
      file_table[i].size = _screen.width * _screen.height * 4; 
      break;
    }
  }
}


// 按文件名查找 file_table，找到后返回文件描述符 (fd)。
// 如果没有找到，触发异常终止程序。
// 如果没有找到，返回 -1。
// 如果找到，将文件描述符的 open_offset 重置为 0。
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

// 统一处理普通文件和可读设备文件
// fs_read() 的思路是先识别特殊文件。/dev/events 是无限事件流，所以直接读设备；/proc/dispinfo 是有限字符串，所以要和普通文件一样做边界检查，读完后返回 0 表示 EOF。
ssize_t fs_read(int fd, void *buf, size_t len) {
  // 1. 无限流文件：直接拦截，不受文件大小限制
  if (strcmp(file_table[fd].name, "/dev/events") == 0) {
    return events_read(buf, len); 
  }

  // 2. 统一的安全边界检查 (防止越界，并正确返回 EOF)
  size_t file_size = file_table[fd].size;
  off_t open_offset = file_table[fd].open_offset;
  
  if (open_offset >= file_size) return 0; // 读到文件末尾，返回 0

  size_t max_read = file_size - open_offset;
  size_t real_read = len > max_read ? max_read : len;
  if (real_read == 0) return 0;

  // 3. 带有固定大小的特殊文件
  if (strcmp(file_table[fd].name, "/proc/dispinfo") == 0) {
    dispinfo_read(buf, open_offset, real_read);
    file_table[fd].open_offset += real_read;
    return real_read;
  }

  // 4. 普通文件 (ramdisk)
  off_t disk_offset = file_table[fd].disk_offset;
  ramdisk_read(buf, disk_offset + open_offset, real_read);
  file_table[fd].open_offset += real_read;

  return real_read;
}

// 统一处理标准输出、显存设备文件和普通文件写入
// fs_write() 把不同输出目标统一成一个接口。对用户程序来说都是 write(fd, buf, len)，但内核会根据 fd 对应的文件类型决定是输出到串口、写 ramdisk，还是画到屏幕。
ssize_t fs_write(int fd, const void *buf, size_t len) {
  // 1. 无限流文件：标准输出
  if (fd == FD_STDOUT || fd == FD_STDERR) {
    for (size_t i = 0; i < len; i++) {
      _putc(((char *)buf)[i]);
    }
    return len;
  }

  // 2. 统一的安全边界检查
  size_t file_size = file_table[fd].size;
  off_t open_offset = file_table[fd].open_offset;

  if (open_offset >= file_size) return 0; // 写到文件末尾，防溢出

  size_t max_write = file_size - open_offset;
  size_t real_write = len > max_write ? max_write : len;
  if (real_write == 0) return 0;

  // 3. 拦截显存 (它在 init_fs 中已被正确赋予了大小)
  if (strcmp(file_table[fd].name, "/dev/fb") == 0) {
    fb_write(buf, open_offset, real_write);
    file_table[fd].open_offset += real_write;
    return real_write;
  }

  // 4. 普通文件
  off_t disk_offset = file_table[fd].disk_offset;
  ramdisk_write(buf, disk_offset + open_offset, real_write);
  file_table[fd].open_offset += real_write;

  return real_write;
}

// fs_lseek 是在文件里移动当前位置，决定下一次读/写从哪里开始。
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

// 关闭文件
int fs_close(int fd) {
  return 0; // fs_close()可以直接返回0 
}

// 返回文件描述符对应文件的大小，主要给 loader 使用
size_t fs_filesz(int fd) {
  return file_table[fd].size; // 辅助函数返回文件描述符fd所描述的文件的大小
}
