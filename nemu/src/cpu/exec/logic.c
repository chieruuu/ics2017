#include "cpu/exec.h"

// ============================================================================
// 逻辑运算指令模块（Logical Instructions）
// 
// 本文件实现x86架构中的逻辑运算指令，包括：
// - 按位运算：and, or, xor, not, test
// - 移位运算：shl, shr, sar
// - 循环移位：rol
// - 条件设置：setcc
// ============================================================================

// ============================================================================
// test 指令实现：按位与测试（不保存结果）
// 指令格式：test dest, src
// 功能：执行 dest & src，但结果不写入目标，只更新标志位
// 
// 用途：
// - 测试某一位是否为1（与掩码进行and）
// - 判断数值是否为0（test eax, eax）
// - 比较两个数是否相等（不修改操作数）
// 
// 标志位影响：
// - ZF: 结果为0时置1
// - SF: 结果最高位为1时置1
// - CF: 总是清零
// - OF: 总是清零
// ============================================================================
make_EHelper(test) {
  // 1. 执行按位与运算：t2 = dest & src
  //    结果仅用于更新标志位，不写回目标操作数
  rtl_and(&t2, &id_dest->val, &id_src->val);
  
  // 2. 更新 ZF (Zero Flag) 和 SF (Sign Flag)
  //    ZF=1 表示结果为0，SF=1 表示结果为负
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 3. test 指令规定：CF 和 OF 总是清零
  rtl_li(&t0, 0);       // 将临时寄存器 t0 设为 0
  rtl_set_CF(&t0);      // 设置进位标志 CF = 0
  rtl_set_OF(&t0);      // 设置溢出标志 OF = 0

  // 4. 输出汇编指令反汇编结果（如 test eax, ebx）
  print_asm_template2(test);
}

// ============================================================================
// and 指令实现：按位与运算
// 指令格式：and dest, src
// 功能：dest = dest & src
// 
// 按位与规则：对应位都为1时结果为1，否则为0
// 
// 常用场景：
// - 清零某些位（与掩码进行and）
// - 提取某些位
// 
// 标志位影响：
// - ZF: 结果为0时置1
// - SF: 结果最高位为1时置1
// - CF: 总是清零
// - OF: 总是清零
// ============================================================================
make_EHelper(and) {
  // 1. 执行按位与运算：t2 = dest & src
  rtl_and(&t2, &id_dest->val, &id_src->val);
  
  // 2. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. and 指令规定：CF 和 OF 总是清零
  rtl_li(&t0, 0);
  rtl_set_CF(&t0);
  rtl_set_OF(&t0);

  // 5. 输出汇编指令反汇编结果
  print_asm_template2(and);
}

// ============================================================================
// xor 指令实现：按位异或运算
// 指令格式：xor dest, src
// 功能：dest = dest ^ src
// 
// 按位异或规则：对应位不同为1，相同为0
// 
// 常用场景：
// - 翻转某些位（与掩码进行xor）
// - 清零寄存器（xor eax, eax）
// - 交换两个变量（不使用临时变量）
// 
// 标志位影响：
// - ZF: 结果为0时置1
// - SF: 结果最高位为1时置1
// - CF: 总是清零
// - OF: 总是清零
// ============================================================================
make_EHelper(xor) {
  // 1. 执行按位异或运算：t2 = dest ^ src
  rtl_xor(&t2, &id_dest->val, &id_src->val);

  // 2. 将结果写回目标操作数
  operand_write(id_dest, &t2);

  // 3. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);

  // 4. xor 指令规定：CF 和 OF 总是清零
  rtl_set_CF(&tzero);  // CF = 0（使用全局零常量）
  rtl_set_OF(&tzero);  // OF = 0

  // 5. 输出汇编指令反汇编结果（如 xor eax, ebx）
  print_asm_template2(xor);
}

// ============================================================================
// or 指令实现：按位或运算
// 指令格式：or dest, src
// 功能：dest = dest | src
// 
// 按位或规则：对应位有一个为1时结果为1，否则为0
// 
// 常用场景：
// - 设置某些位（与掩码进行or）
// - 合并两个数的某些位
// 
// 标志位影响：
// - ZF: 结果为0时置1
// - SF: 结果最高位为1时置1
// - CF: 总是清零
// - OF: 总是清零
// ============================================================================
make_EHelper(or) {
  // 1. 执行按位或运算：t2 = dest | src
  rtl_or(&t2, &id_dest->val, &id_src->val);
  
  // 2. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. or 指令规定：CF 和 OF 总是清零
  rtl_li(&t0, 0);
  rtl_set_CF(&t0);
  rtl_set_OF(&t0);

  // 5. 输出汇编指令反汇编结果
  print_asm_template2(or);
}

// ============================================================================
// sar 指令实现：算术右移（Shift Arithmetic Right）
// 指令格式：sar dest, src（或 sar dest, imm8）
// 功能：将 dest 右移 src 位，高位补符号位
// 
// 算术右移特点：
// - 高位补符号位（保持数值的正负性）
// - 对于有符号数，相当于除以 2^shift（向下取整）
// 
// 示例：
// - sar eax, 1：EAX = -4（0xFFFFFFFC）→ EAX = -2（0xFFFFFFFE）
// - sar eax, 1：EAX = 4（0x00000004）→ EAX = 2（0x00000002）
// 
// x86 规定：移位次数超过31位时，只取低5位（mod 32）
// ============================================================================
make_EHelper(sar) {
  // 1. 限制移位次数在0-31范围内：t1 = src & 0x1F
  //    x86规定移位次数超过31位时无效，只取低5位
  rtl_andi(&t1, &id_src->val, 0x1f);
  
  // 2. 符号扩展源操作数（确保正确处理有符号数）
  rtl_sext(&t0, &id_dest->val, id_dest->width);
  
  // 3. 执行算术右移：t2 = t0 >> t1（高位补符号位）
  rtl_sar(&t2, &t0, &t1);
  
  // 4. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 5. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);

  // 6. 输出汇编指令反汇编结果
  print_asm_template2(sar);
}

// ============================================================================
// shl 指令实现：逻辑左移（Shift Logical Left）/ 算术左移（Shift Arithmetic Left）
// 指令格式：shl dest, src（或 shl dest, imm8）
// 功能：将 dest 左移 src 位，低位补0
// 
// 注意：shl 和 sal 在 x86 中完全相同
// 
// 逻辑左移特点：
// - 低位补0
// - 对于无符号数和正数，相当于乘以 2^shift
// 
// 示例：
// - shl eax, 1：EAX = 2（0x00000002）→ EAX = 4（0x00000004）
// - shl eax, 2：EAX = 1（0x00000001）→ EAX = 4（0x00000004）
// 
// x86 规定：移位次数超过31位时，只取低5位（mod 32）
// ============================================================================
make_EHelper(shl) {
  // 1. 限制移位次数在0-31范围内
  rtl_andi(&t1, &id_src->val, 0x1f);
  
  // 2. 执行逻辑左移：t2 = dest << t1（低位补0）
  rtl_shl(&t2, &id_dest->val, &t1);
  
  // 3. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 4. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);

  // 5. 输出汇编指令反汇编结果
  print_asm_template2(shl);
}

// ============================================================================
// shr 指令实现：逻辑右移（Shift Logical Right）
// 指令格式：shr dest, src（或 shr dest, imm8）
// 功能：将 dest 右移 src 位，高位补0
// 
// 逻辑右移特点：
// - 高位补0（不保持符号位）
// - 对于无符号数，相当于除以 2^shift（向下取整）
// - 对于有符号负数，移位后可能变成正数
// 
// 示例：
// - shr eax, 1：EAX = 4（0x00000004）→ EAX = 2（0x00000002）
// - shr eax, 1：EAX = -4（0xFFFFFFFC）→ EAX = 0x7FFFFFFE（大正数）
// 
// x86 规定：移位次数超过31位时，只取低5位（mod 32）
// ============================================================================
make_EHelper(shr) {
  // 1. 限制移位次数在0-31范围内
  rtl_andi(&t1, &id_src->val, 0x1f);
  
  // 2. 执行逻辑右移：t2 = dest >> t1（高位补0）
  rtl_shr(&t2, &id_dest->val, &t1);
  
  // 3. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 4. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);

  // 5. 输出汇编指令反汇编结果
  print_asm_template2(shr);
}

// ============================================================================
// setcc 指令实现：条件设置（Set Condition Code）
// 指令格式：setcc dest
// 功能：根据条件码判断结果设置目标操作数为0或1
// 
// 条件码类型（由操作码低4位决定）：
// - sete/setz: 等于/零标志（ZF=1）
// - setne/setnz: 不等于/非零（ZF=0）
// - setb/setc: 低于/进位（CF=1）
// - setnb/setnc: 不低于/无进位（CF=0）
// - setl: 小于（SF != OF）
// - setge: 大于等于（SF == OF）
// - setle: 小于等于（(SF != OF) || ZF=1）
// - setg: 大于（(SF == OF) && ZF=0）
// 
// 用途：将条件判断结果保存为0或1，用于高级语言中的布尔值
// ============================================================================
make_EHelper(setcc) {
  // 1. 提取条件码子类型：操作码低4位
  uint8_t subcode = decoding.opcode & 0xf;
  
  // 2. 调用rtl_setcc判断条件是否成立
  //    t2 = 1 表示条件成立，t2 = 0 表示条件不成立
  rtl_setcc(&t2, subcode);
  
  // 3. 将结果（0或1）写入目标操作数
  operand_write(id_dest, &t2);

  // 4. 输出汇编指令反汇编结果（如 setz al）
  print_asm("set%s %s", get_cc_name(subcode), id_dest->str);
}

// ============================================================================
// not 指令实现：按位取反（One's Complement）
// 指令格式：not dest
// 功能：dest = ~dest（每个位取反）
// 
// 按位取反规则：0变1，1变0
// 
// 示例：
// - not eax：EAX = 0x0000000F → EAX = 0xFFFFFFF0
// - not eax：EAX = 0xFFFFFFFF → EAX = 0x00000000
// 
// 注意：not 指令不影响任何标志位！
// ============================================================================
make_EHelper(not) {
  // 1. 执行按位取反：id_dest->val = ~id_dest->val
  rtl_not(&id_dest->val);
  
  // 2. 将结果写回目标操作数
  operand_write(id_dest, &id_dest->val);

  // 3. 输出汇编指令反汇编结果
  print_asm_template1(not);
}

// ============================================================================
// rol 指令实现：循环左移（Rotate Left）
// 指令格式：rol dest, src（或 rol dest, imm8）
// 功能：将 dest 循环左移 src 位，移出的高位绕回低位
// 
// 循环左移特点：
// - 移出的高位不是丢弃，而是绕回到低位
// - 不改变数据的位数量，只是位置循环移动
// 
// 实现原理：
// 结果 = (dest << shift) | (dest >> (width*8 - shift))
// 
// 示例（4位示例）：
// - rol al, 1：AL = 0b1010 → AL = 0b0101（高位1绕回低位）
// - rol al, 2：AL = 0b1010 → AL = 0b1010（循环回到原位）
// ============================================================================
make_EHelper(rol){
  // 1. 计算右移量：width*8 - shift（需要绕回的位数）
  //    例如：8位操作数，左移1位，需要右移7位来获取移出的高位
  rtl_shri(&t2, &id_dest->val, id_dest->width * 8 - id_src->val);
  
  // 2. 执行左移：t3 = dest << shift
  rtl_shl(&t3, &id_dest->val, &id_src->val);
  
  // 3. 合并两部分：t1 = t2 | t3（绕回的高位 | 左移后的低位）
  rtl_or(&t1, &t2, &t3);
  
  // 4. 将结果写回目标操作数
  operand_write(id_dest, &t1);

  // 5. 输出汇编指令反汇编结果
  print_asm_template2(rol);
}