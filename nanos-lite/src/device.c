#include "common.h"

#define NAME(key) \
  [_KEY_##key] = #key,

static char dispinfo[128] __attribute__((used));

static const char *keyname[256] __attribute__((used)) = {
  [_KEY_NONE] = "NONE",
  _KEYS(NAME)
};

// F12 键切换游戏标志
int current_game = 0;
extern off_t fs_lseek(int fd, off_t offset, int whence);

size_t events_read(void *buf, size_t len) {
  int key = _read_key();
  bool down = false;

  if (key & 0x8000) {
    key ^= 0x8000;
    down = true;
  }

  if (key == _KEY_NONE) {
    // 没有按键事件，返回定时器时间
    unsigned long t = _uptime();
    sprintf(buf, "t %d\n", t);
  }
  else {
    // 有按键事件，返回按键状态
    sprintf(buf, "%s %s\n", down ? "kd" : "ku", keyname[key]);

    // F12 键按下时切换游戏
    if(key == 13 && down) {  // F12 DOWN
      current_game = (current_game == 0 ? 1 : 0);
      // 将 /proc/dispinfo 文件的偏移量归零，否则会报错
      fs_lseek(5, 0, 0);
    }
    Log("Get key: %d %s %s\n", key, keyname[key], down ? "down" : "up");
  }
  return strlen(buf);
}

void dispinfo_read(void *buf, off_t offset, size_t len) {
  // 直接拷贝即可，外层的 fs_read 会负责处理越界和长度问题
  strncpy(buf, dispinfo + offset, len);
}

void fb_write(const void *buf, off_t offset, size_t len) {
  // 偏移量除以 4 得到像素的线性索引
  int pixel_offset = offset / 4; 
  int x = pixel_offset % _screen.width;
  int y = pixel_offset / _screen.width;

  // 传入像素数据、x坐标、y坐标、宽(像素数)、高(1行)
  // 通常用户程序是一行一行或者一块一块刷新的
  _draw_rect((uint32_t *)buf, x, y, len / 4, 1);
  _draw_sync();
}



void init_device() {
  _ioe_init();

  // TODO: print the string to array `dispinfo` with the format
  // described in the Navy-apps convention

  // 获取屏幕大小并格式化写入 dispinfo 缓冲区
  sprintf(dispinfo, "WIDTH:%d\nHEIGHT:%d\n", _screen.width, _screen.height);
  Log("dispinfo: \n%s", dispinfo);
}


