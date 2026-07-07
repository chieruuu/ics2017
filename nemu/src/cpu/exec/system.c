#include "cpu/exec.h"
#include "memory/memory.h"

void diff_test_skip_qemu();
void diff_test_skip_nemu();

void raise_intr(uint8_t NO, vaddr_t ret_addr);

// ============================================================================
// lidt 指令实现：Load IDT Register
// 功能：将内存中的IDT（中断描述符表）描述符加载到CPU的idtr寄存器中
// IDT描述符格式：[2字节limit][4字节base]，共6字节
// ============================================================================
make_EHelper(lidt) {
  // 1. 获取操作数地址（id_dest->addr是指令中指定的内存地址）
  rtl_li(&t0, id_dest->addr);
  
  // 2. 读取IDT描述符的前2字节作为limit（IDT表的大小-1）
  rtl_li(&cpu.idtr.limit, vaddr_read(t0, 2));
  
  // 3. 读取IDT描述符的后4字节作为base（IDT表的起始地址）
  rtl_li(&cpu.idtr.base, vaddr_read(t0 + 2, 4));
  
  // 4. 16位操作数模式下，base仅使用低24位（兼容16位保护模式）
  if(decoding.is_operand_size_16)
    cpu.idtr.base &= 0x00ffffff;
  
  // 5. 输出汇编指令反汇编结果
  print_asm_template1(lidt);
}

// ============================================================================
// mov_r2cr 指令实现：Move Register to Control Register
// 功能：将通用寄存器的值写入控制寄存器CR0或CR3
// 指令格式：mov crN, reg (N=0,3)
// 
// 控制寄存器说明：
// - CR0：控制处理器的工作模式和特性（如保护模式使能、分页使能等）
// - CR3：页目录基址寄存器（PDBR），存放页目录表的物理基地址，用于分页机制
// ============================================================================
make_EHelper(mov_r2cr) {
  // 根据目标控制寄存器编号进行写入操作
  switch (id_dest->reg) {
    case 0:  // 写入 CR0
      cpu.cr0.val = id_src->val;  // id_src->val 是源寄存器的值
      break;
    case 3:  // 写入 CR3
      cpu.cr3.val = id_src->val;
      break;
    default:  // 不支持的控制寄存器
      panic("unsupported control register cr%d", id_dest->reg);
  }

  // 输出汇编指令反汇编结果：movl %reg, %crN
  print_asm("movl %%%s,%%cr%d", reg_name(id_src->reg, 4), id_dest->reg);
}

// ============================================================================
// mov_cr2r 指令实现：Move Control Register to Register
// 功能：将控制寄存器CR0或CR3的值读取到通用寄存器
// 指令格式：mov reg, crN (N=0,3)
// ============================================================================
make_EHelper(mov_cr2r) {
  // 根据源控制寄存器编号进行读取操作
  switch (id_dest->reg) {  // id_dest->reg 表示要读取的CR寄存器编号
    case 0:  // 读取 CR0
      // 将CR0的值写入目标操作数（通用寄存器）
      operand_write(id_src, &cpu.cr0.val);
      break;
    case 3:  // 读取 CR3
      // 将CR3的值写入目标操作数（通用寄存器）
      operand_write(id_src, &cpu.cr3.val);
      break;
    default:  // 不支持的控制寄存器
      panic("unsupported control register cr%d", id_dest->reg);
  }

  // 输出汇编指令反汇编结果：movl %crN, %reg
  print_asm("movl %%cr%d,%%%s", id_dest->reg, reg_name(id_src->reg, 4));

#ifdef DIFF_TEST
  // 差异测试模式下，跳过QEMU的比较
  // 原因：CR寄存器内容可能因模拟器实现差异而不同
  diff_test_skip_qemu();
#endif
}

// ============================================================================
// int 指令实现：Software Interrupt
// 功能：软件触发中断/异常
// 指令格式：int imm8 （imm8为中断向量号，范围0-255）
// 
// 中断处理流程：
// 1. 保存标志寄存器EFLAGS
// 2. 清除IF和TF标志位
// 3. 保存当前CS和EIP
// 4. 根据中断向量号查找IDT，跳转到中断处理程序
// ============================================================================
make_EHelper(int) {
  // 调用中断处理函数
  // 参数1：id_dest->val = 中断向量号（0-255）
  // 参数2：decoding.seq_eip = 当前指令地址（中断返回时要回到这里）
  raise_intr(id_dest->val, decoding.seq_eip);
  
  // 输出汇编指令反汇编结果：int imm8
  print_asm("int %s", id_dest->str);

#ifdef DIFF_TEST
  // 差异测试模式下，跳过NEMU的比较
  // 原因：中断处理涉及复杂的CPU状态变化，难以精确同步
  diff_test_skip_nemu();
#endif
}

// ============================================================================
// iret 指令实现：Interrupt Return
// 功能：从中断/异常处理程序返回被中断的程序
// 
// 返回流程（与int指令的压栈顺序相反）：
// 1. 从栈中弹出EIP（返回地址）
// 2. 从栈中弹出CS（代码段选择子）
// 3. 从栈中弹出EFLAGS（标志寄存器）
// ============================================================================
make_EHelper(iret) {
  // 1. 从栈中弹出返回地址到decoding.jmp_eip
  //    这将覆盖当前的指令指针，实现跳转
  rtl_pop(&decoding.jmp_eip);
  
  // 2. 设置跳转标志，告知CPU这是一个跳转指令
  decoding.is_jmp = 1;
  
  // 3. 从栈中弹出代码段选择子到CS寄存器
  rtl_pop(&cpu.cs);
  
  // 4. 从栈中弹出标志寄存器的值
  rtl_pop(&cpu.eflags.val);

  // 输出汇编指令反汇编结果：iret
  print_asm("iret");
}

uint32_t pio_read(ioaddr_t, int);
void pio_write(ioaddr_t, int, uint32_t);


// ============================================================================
// in 指令实现：Input from Port
// 功能：从I/O端口读取数据到累加器类寄存器（AL/AX/EAX）
// 指令格式：in acc, port 或 in acc, dx
// 
// 参数说明：
// - id_src->val：端口号（可以是立即数或DX寄存器的值）
// - id_dest->width：读取宽度（1=字节, 2=字, 4=双字）
// - id_dest：目标累加器寄存器（AL/AX/EAX）
// ============================================================================
make_EHelper(in) {
  // 1. 调用PIO（可编程I/O）读取函数从指定端口读取数据
  //    pio_read(端口号, 读取宽度) -> 返回读取到的数据
  rtl_li(&t0, pio_read(id_src->val, id_dest->width));
  
  // 2. 将读取到的数据写入目标操作数（累加器寄存器）
  operand_write(id_dest, &t0);

  // 3. 输出汇编指令反汇编结果
  print_asm_template2(in);

#ifdef DIFF_TEST
  // 差异测试模式下，跳过QEMU的比较
  // 原因：I/O操作涉及外部设备状态，难以精确同步
  diff_test_skip_qemu();
#endif
}

// ============================================================================
// out 指令实现：Output to Port
// 功能：将累加器类寄存器（AL/AX/EAX）的数据写入I/O端口
// 指令格式：out port, acc 或 out dx, acc
// 
// 参数说明：
// - id_dest->val：端口号（可以是立即数或DX寄存器的值）
// - id_src->val：要输出的数据（来自累加器寄存器）
// - id_src->width：输出宽度（1=字节, 2=字, 4=双字）
// ============================================================================
make_EHelper(out) {
  // 调用PIO（可编程I/O）写入函数将数据写入指定端口
  // 参数：端口号, 数据宽度, 要写入的数据
  pio_write(id_dest->val, id_src->width, id_src->val);
  
  // 输出汇编指令反汇编结果
  print_asm_template2(out);

#ifdef DIFF_TEST
  // 差异测试模式下，跳过QEMU的比较
  // 原因：I/O操作涉及外部设备状态，难以精确同步
  diff_test_skip_qemu();
#endif
}