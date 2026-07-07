#include <am.h>
#include <x86.h>

#define RTC_PORT 0x48   // Note that this is not standard
static unsigned long boot_time;

void _ioe_init() {
  boot_time = inl(RTC_PORT);
}

// 返回系统启动以来经过的毫秒数
// 1.通过 inl(RTC_PORT) 从 RTC 端口读取当前时间。
// 2.减去启动时记录的 boot_time。
// 3.返回相对运行时间。
unsigned long _uptime() {
  return inl(RTC_PORT) - boot_time;
}

uint32_t* const fb = (uint32_t *)0x40000;

_Screen _screen = {
  .width  = 400,
  .height = 300,
};

extern void* memcpy(void *, const void *, int);

// 把一个矩形像素块绘制到屏幕指定位置
void _draw_rect(const uint32_t *pixels, int x, int y, int w, int h) {
  for (int i = 0; i < h; i++) {
    for (int j = 0; j < w; j++) {
      fb[(y + i) * _screen.width + (x + j)] = pixels[i * w + j];
    }
  }
}

void _draw_sync() {
  outl(0x104, 1);
}

// 读取键盘按键事件
// 1.从状态端口 0x64 读取状态。
// 2.如果最低位为 1，说明键盘控制器中有可读事件。
// 3.从数据端口 0x60 读取按键扫描码。
// 4.如果没有事件，返回 _KEY_NONE。
int _read_key() {
  #define I8042_DATA_PORT 0x60
  #define I8042_STATUS_PORT 0x64
  if(inb(I8042_STATUS_PORT) & 0x1){
    return inl(I8042_DATA_PORT);
  }
  else return _KEY_NONE;
}
