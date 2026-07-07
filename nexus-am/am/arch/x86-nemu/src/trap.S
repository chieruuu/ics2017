# 为不同中断向量提供入口，并统一保存现场、调用 C 层处理函数、恢复现场。

#----|-------entry-------|-errorcode-|---irq id---|---handler---|
.globl vecsys;    vecsys:  pushl $0;  pushl $0x80; jmp asm_trap
.globl vecnull;  vecnull:  pushl $0;  pushl   $-1; jmp asm_trap
.globl vectrap;  vectrap:  pushl $0;  pushl $0x81; jmp asm_trap
.globl vectimer; vectimer: pushl $0; pushl $0x20; jmp asm_trap
asm_trap:
  pushal

  pushl %esp
  call irq_handle

  #addl $4, %esp
  movl %eax, %esp

  popal
  addl $8, %esp

  iret
