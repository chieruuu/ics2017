// 寄存器结构体
#ifndef __REG_H__
#define __REG_H__

#include "common.h"
#include "memory/mmu.h"

enum { R_EAX, R_ECX, R_EDX, R_EBX, R_ESP, R_EBP, R_ESI, R_EDI };
enum { R_AX, R_CX, R_DX, R_BX, R_SP, R_BP, R_SI, R_DI };
enum { R_AL, R_CL, R_DL, R_BL, R_AH, R_CH, R_DH, R_BH };

/* TODO: Re-organize the `CPU_state' structure to match the register
 * encoding scheme in i386 instruction format. For example, if we
 * access cpu.gpr[3]._16, we will get the `bx' register; if we access
 * cpu.gpr[1]._8[1], we will get the 'ch' register. Hint: Use `union'.
 * For more details about the register encoding scheme, see i386 manual.
 */

typedef struct {
  // x86 寄存器存在物理共享关系，需要使用 union 来表示
  union {
    union {
      uint32_t _32;
      uint16_t _16;
      uint8_t _8[2];
    } gpr[8];

    /* Do NOT change the order of the GPRs' definitions. */
    
    struct{
      /* In NEMU, rtlreg_t is exactly uint32_t. This makes RTL instructions
       * in PA2 able to directly access these registers.
       */
      rtlreg_t eax, ecx, edx, ebx, esp, ebp, esi, edi;
    };
  };
  vaddr_t eip;

  union {
    struct {
      uint32_t CF:    1;
      uint32_t :      1;
      uint32_t PF:    1;
      uint32_t :      1;
      uint32_t AF:    1;
      uint32_t :      1;
      uint32_t ZF:    1;
      uint32_t SF:    1;
      uint32_t TF:    1;
      uint32_t IF:    1;
      uint32_t DF:    1;
      uint32_t OF:    1;
      uint32_t IOPL:  2;
      uint32_t NT:    1;
      uint32_t :      1;
      uint32_t RF:    1;
      uint32_t VM:    1;
      uint32_t :      17;
    };
    uint32_t val;
  } eflags;

  // CS 是代码段寄存器，用于保存当前执行的代码段的段地址。
  uint32_t cs;

  // IDTR 是中断描述符表寄存器，用于保存 IDT 的基地址和限长。
  // IDT 是中断处理函数的地址表
  // IDTR 是中断描述符表寄存器，用于保存 IDT 的基地址和限长。CPU 执行 int 或发生异常时，会通过 IDTR.base + NO * 8 找到对应的门描述符。
  struct {
    uint32_t base;
    uint32_t limit;
  } idtr;

  // 控制 CPU 工作模式，其中 bit0 是 PE，表示保护模式；bit31 是 PG，表示分页是否开启
  // cr0 是控制 CPU 运行状态的控制寄存器，主要用于决定当前是否处于保护模式以及是否开启分页机制。在 PA4 中，只有当 cr0 中的保护模式位和分页位都开启后，NEMU 才会把程序访问的地址当作虚拟地址，并通过页表翻译成真正的物理地址。因此，cr0 相当于分页机制的总开关。
  CR0 cr0;
  // 保存当前页目录的物理基地址，分页地址翻译必须从 CR3 指向的页目录开始
  // cr3 保存当前正在使用的页目录的物理基地址，是分页地址翻译的起点。CPU 进行虚拟地址翻译时，会先根据 cr3 找到页目录，再通过页目录项和页表项找到最终的物理页。在多道程序中，不同进程拥有不同的页目录，调度器切换进程时本质上也需要切换 cr3，从而让 CPU 使用新进程的地址空间。
  CR3 cr3;
  // 模拟 CPU 外部中断引脚，定时器中断到来时置为 true
  // INTR 用来模拟 CPU 的外部中断请求信号。当定时器中断到来时，设备层会把 INTR 置为 true，表示当前有中断等待 CPU 响应。CPU 在每条指令执行结束后检查 INTR 和 eflags.IF，如果中断请求存在且中断允许位打开，就会进入中断处理流程。PA4 中正是依靠这个机制触发时钟中断，从而实现进程的抢占和调度。
  bool INTR;
} CPU_state;

extern CPU_state cpu;

static inline int check_reg_index(int index) {
  assert(index >= 0 && index < 8);
  return index;
}

#define reg_l(index) (cpu.gpr[check_reg_index(index)]._32)
#define reg_w(index) (cpu.gpr[check_reg_index(index)]._16)
#define reg_b(index) (cpu.gpr[check_reg_index(index) & 0x3]._8[index >> 2])

extern const char* regsl[];
extern const char* regsw[];
extern const char* regsb[];

static inline const char* reg_name(int index, int width) {
  assert(index >= 0 && index < 8);
  switch (width) {
    case 4: return regsl[index];
    case 1: return regsb[index];
    case 2: return regsw[index];
    default: assert(0);
  }
}

#endif
