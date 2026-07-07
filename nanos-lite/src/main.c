#include "common.h"

// 打开 Nanos-lite 中异常/中断处理模块的编译和初始化逻辑。定义该宏后，main() 会调用 init_irq()，进一步调用 AM 的 _asye_init() 设置 IDT 和事件处理函数。
#define HAS_ASYE
#define HAS_PTE

void init_mm(void);
void init_ramdisk(void);
void init_device(void);
void init_irq(void);
void init_fs(void);

void load_prog(const char *filename);

int main() {
#ifdef HAS_PTE
  init_mm();
#endif

  Log("'Hello World!' from Nanos-lite");
  Log("Build time: %s, %s", __TIME__, __DATE__);

  init_ramdisk();

  init_device();

#ifdef HAS_ASYE
  Log("Initializing interrupt/exception handler...");
  init_irq();
#endif

  init_fs();

  // 不同 test 之间的切换不是靠操作系统调度，而是由测试框架根据启动参数选择运行哪个测试函数。
  load_prog("/bin/pal");
  load_prog("/bin/hello");
  // load_prog("/bin/videotest");
  _trap();

  panic("Should not reach here");
}
