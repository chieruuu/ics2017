#include "cpu/exec.h"

void diff_test_skip_qemu();
void diff_test_skip_nemu();

void raise_intr(uint8_t NO, vaddr_t ret_addr);

make_EHelper(lidt) {
  // TODO();

  // id_dest->addr 在译码阶段已经被赋值为目标内存地址
  // 先读 2 字节 limit
  cpu.idtr.limit = vaddr_read(id_dest->addr, 2);
  
  // 再读 4 字节 base (基于之前的地址偏移 2 个字节)
  cpu.idtr.base = vaddr_read(id_dest->addr + 2, 4);

  print_asm_template1(lidt);
}

make_EHelper(mov_r2cr) {
  // TODO();

  // 0f 22 /r: mov r32 -> cr
  // ModR/M.reg 表示控制寄存器编号，ModR/M.r/m 表示通用寄存器编号
  // 译码后：
  //   id_dest->reg 是 CR 编号
  //   id_src->val 是通用寄存器的值

  switch (id_dest->reg) {
    case 0:
      cpu.cr0 = id_src->val;
      break;
    case 3:
      cpu.cr3 = id_src->val;
      break;
    default:
      panic("unsupported control register cr%d", id_dest->reg);
  }


  print_asm("movl %%%s,%%cr%d", reg_name(id_src->reg, 4), id_dest->reg);
}

make_EHelper(mov_cr2r) {
  // TODO();

  // 0f 20 /r: mov cr -> r32
  // ModR/M.reg 表示控制寄存器编号，ModR/M.r/m 表示通用寄存器编号
  // 译码后：
  //   id_src->reg 是 CR 编号
  //   id_dest 是目标通用寄存器

  switch (id_src->reg) {
    case 0:
      t0 = cpu.cr0;
      break;
    case 3:
      t0 = cpu.cr3;
      break;
    default:
      panic("unsupported control register cr%d", id_src->reg);
  }

  operand_write(id_dest, &t0);

  print_asm("movl %%cr%d,%%%s", id_src->reg, reg_name(id_dest->reg, 4));

#ifdef DIFF_TEST
  diff_test_skip_qemu();
#endif
}

make_EHelper(int) {
  // TODO();

  // id_dest->val 存放了译码阶段解析出来的 8 位中断号立即数
  uint8_t NO = id_dest->val & 0xff;
  
  // 调用你之前实现的 raise_intr，传入中断号和返回地址 (下一条指令的EIP)
  raise_intr(NO, decoding.seq_eip);
  

  print_asm("int %s", id_dest->str);

#ifdef DIFF_TEST
  diff_test_skip_nemu();
#endif
}

make_EHelper(iret) {
  rtl_pop(&decoding.jmp_eip);
  decoding.is_jmp = 1; 
  
  rtl_pop(&t0);
  
  rtl_pop(&cpu.eflags.val);
  
  print_asm("iret");
}

uint32_t pio_read(ioaddr_t, int);
void pio_write(ioaddr_t, int, uint32_t);

make_EHelper(in) {
  rtl_li(&t0, pio_read(id_src->val, id_dest->width));
  operand_write(id_dest, &t0);

  print_asm_template2(in);

#ifdef DIFF_TEST
  diff_test_skip_qemu();
#endif
}

make_EHelper(out) {
  pio_write(id_dest->val, id_src->width, id_src->val);
  print_asm_template2(out);

#ifdef DIFF_TEST
  diff_test_skip_qemu();
#endif
}
