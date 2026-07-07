#include "cpu/exec.h"

// ============================================================================
// add 指令实现：加法运算
// 指令格式：add dest, src
// 功能：dest = dest + src
// 标志位影响：ZF、SF、CF、OF
// ============================================================================
make_EHelper(add) {
  // 1. 执行加法运算：t2 = dest + src
  rtl_add(&t2, &id_dest->val, &id_src->val);
  
  // 2. 将结果写回目标操作数（可以是寄存器或内存）
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF (Zero Flag) 和 SF (Sign Flag)
  // ZF: 结果为0时置1
  // SF: 结果最高位为1时置1（表示负数）
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. 更新 CF (Carry Flag) - 无符号加法进位标志
  // 原理：无符号数相加，如果结果 < 任一加数，说明发生了进位
  // t0 = (t2 < id_dest->val) ? 1 : 0
  rtl_sltu(&t0, &t2, &id_dest->val); 
  rtl_set_CF(&t0);
  
  // 5. 更新 OF (Overflow Flag) - 有符号加法溢出标志
  // 溢出条件：两个同号数相加，结果符号与操作数相反
  // 公式：OF = ~(src ^ dest) & (dest ^ result) 的最高位
  rtl_xor(&t0, &id_dest->val, &id_src->val);  // t0 = dest ^ src（同号为0，异号为1）
  rtl_not(&t0);                                // t0 = ~(dest ^ src)（同号为全1，异号为0）
  rtl_xor(&t1, &id_dest->val, &t2);           // t1 = dest ^ result
  rtl_and(&t0, &t0, &t1);                     // t0 = ~(dest^src) & (dest^result)
  rtl_msb(&t0, &t0, id_dest->width);          // 取最高位
  rtl_set_OF(&t0);                            // 设置OF标志

  // 输出汇编指令反汇编结果
  print_asm_template2(add);
}

// ============================================================================
// sub 指令实现：减法运算
// 指令格式：sub dest, src
// 功能：dest = dest - src
// 标志位影响：ZF、SF、CF、OF
// ============================================================================
make_EHelper(sub) {
  // 1. 执行减法运算：t2 = dest - src
  rtl_sub(&t2, &id_dest->val, &id_src->val);
  
  // 2. 将结果写回目标操作数（寄存器或内存）
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF (Zero Flag) 和 SF (Sign Flag)
  // ZF: 结果为0时置1
  // SF: 结果最高位为1时置1（表示负数）
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. 更新 CF (Carry Flag) - 无符号减法借位标志
  // 原理：无符号数相减，如果被减数 < 减数，需要借位，CF=1
  // t0 = (dest < src) ? 1 : 0
  rtl_sltu(&t0, &id_dest->val, &id_src->val); 
  rtl_set_CF(&t0);
  
  // 5. 更新 OF (Overflow Flag) - 有符号减法溢出标志
  // 溢出条件：正数减负数得负数，或负数减正数得正数
  // 公式：OF = (dest ^ src) & (dest ^ result) 的最高位
  rtl_xor(&t0, &id_dest->val, &id_src->val);  // t0 = dest ^ src（同号为0，异号为1）
  rtl_xor(&t1, &id_dest->val, &t2);           // t1 = dest ^ result
  rtl_and(&t0, &t0, &t1);                     // t0 = (dest^src) & (dest^result)
  rtl_msb(&t0, &t0, id_dest->width);          // 取最高位作为溢出标志
  rtl_set_OF(&t0);                            // 设置 OF 标志
  
  // 输出汇编指令反汇编结果（如 sub eax, ebx）
  print_asm_template2(sub);
}

// ============================================================================
// cmp 指令实现：比较运算
// 指令格式：cmp dest, src
// 功能：执行 dest - src，但不写回结果，只更新标志位
// 用途：用于条件跳转前的比较，根据标志位判断大小关系
// 标志位影响：ZF、SF、CF、OF
// ============================================================================
make_EHelper(cmp) {
  // 1. 执行减法运算：t2 = dest - src（结果不写回）
  rtl_sub(&t2, &id_dest->val, &id_src->val);
  
  // 2. 更新 ZF 和 SF 标志
  // ZF=1 表示 dest == src，SF=1 表示 dest < src（有符号）
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 3. 更新 CF (Carry Flag) - 无符号比较借位标志
  // 当 dest < src（无符号）时，CF=1
  rtl_sltu(&t0, &id_dest->val, &id_src->val); 
  rtl_set_CF(&t0);
  
  // 4. 更新 OF (Overflow Flag) - 有符号比较溢出标志
  // 溢出条件同sub指令
  rtl_xor(&t0, &id_dest->val, &id_src->val);
  rtl_xor(&t1, &id_dest->val, &t2);
  rtl_and(&t0, &t0, &t1);
  rtl_msb(&t0, &t0, id_dest->width);
  rtl_set_OF(&t0);

  // 输出汇编指令反汇编结果
  print_asm_template2(cmp);
}

// ============================================================================
// inc 指令实现：自增运算
// 指令格式：inc dest
// 功能：dest = dest + 1
// 标志位影响：ZF、SF、OF（注意：不影响 CF！）
// 
// x86 规定：inc 不影响 CF 标志位，这是为了避免循环计数器自增时
// 破坏之前进位相关运算的结果。
// ============================================================================
make_EHelper(inc) {
  // 1. 执行自增运算：t2 = dest + 1
  rtl_addi(&t2, &id_dest->val, 1);
  
  // 2. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. 更新 OF (Overflow Flag)
  // 溢出条件：原值为当前位宽下的最大正数 (2^(n-1)-1)
  // 此时加1会溢出变成最小负数 (-2^(n-1))
  // 例如：int8_t 最大正数是 0x7F，加1后变成 0x80 (-128)
  rtl_eqi(&t0, &id_dest->val, (1u << (id_dest->width * 8 - 1)) - 1);
  rtl_set_OF(&t0);

  // 输出汇编指令反汇编结果
  print_asm_template1(inc);
}

// ============================================================================
// dec 指令实现：自减运算
// 指令格式：dec dest
// 功能：dest = dest - 1
// 标志位影响：ZF、SF、OF（注意：不影响 CF！）
// 
// x86 规定：dec 不影响 CF 标志位，与 inc 指令类似。
// ============================================================================
make_EHelper(dec) {
  // 1. 执行自减运算：t2 = dest - 1
  rtl_subi(&t2, &id_dest->val, 1);
  
  // 2. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. 更新 OF (Overflow Flag)
  // 溢出条件：原值为当前位宽下的最小负数 (-2^(n-1))
  // 此时减1会溢出变成最大正数 (2^(n-1)-1)
  // 例如：int8_t 最小负数是 0x80，减1后变成 0x7F (127)
  rtl_eqi(&t0, &id_dest->val, 1u << (id_dest->width * 8 - 1));
  rtl_set_OF(&t0);

  // 输出汇编指令反汇编结果
  print_asm_template1(dec);
}

// ============================================================================
// neg 指令实现：取负运算
// 指令格式：neg dest
// 功能：dest = -dest（即 0 - dest）
// 标志位影响：ZF、SF、CF、OF
// ============================================================================
make_EHelper(neg) {
  // 1. 执行取负运算：t2 = 0 - dest
  rtl_li(&t0, 0);
  rtl_sub(&t2, &t0, &id_dest->val);
  
  // 2. 将结果写回目标操作数
  operand_write(id_dest, &t2);
  
  // 3. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);
  
  // 4. 更新 CF (Carry Flag)
  // CF=1 当且仅当原操作数不为0
  // 因为 0 - x（x≠0）总会产生借位
  rtl_neq0(&t0, &id_dest->val); 
  rtl_set_CF(&t0);
  
  // 5. 更新 OF (Overflow Flag)
  // 溢出条件：原操作数是最小负数 (-2^(n-1))
  // 此时取负后仍为自身（无法表示正数形式）
  // 例如：int8_t 最小负数是 0x80，取负后还是 0x80
  rtl_eqi(&t0, &id_dest->val, 1u << (id_dest->width * 8 - 1));
  rtl_set_OF(&t0);

  // 输出汇编指令反汇编结果
  print_asm_template1(neg);
}

// ============================================================================
// adc 指令实现：带进位加法
// 指令格式：adc dest, src
// 功能：dest = dest + src + CF（CF是之前运算产生的进位）
// 用途：用于多精度加法，处理高位进位
// 标志位影响：ZF、SF、CF、OF
// ============================================================================
make_EHelper(adc) {
  // 1. 第一步加法：t2 = dest + src
  rtl_add(&t2, &id_dest->val, &id_src->val);
  
  // 2. 记录第一步加法是否产生进位：t3 = (t2 < dest) ? 1 : 0
  rtl_sltu(&t3, &t2, &id_dest->val);
  
  // 3. 获取当前 CF 标志（之前运算的进位）
  rtl_get_CF(&t1);
  
  // 4. 第二步加法：加上进位标志
  rtl_add(&t2, &t2, &t1);
  
  // 5. 将最终结果写回目标操作数
  operand_write(id_dest, &t2);

  // 6. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);

  // 7. 更新 CF (Carry Flag)
  // CF=1 如果第一步或第二步加法产生了进位
  rtl_sltu(&t0, &t2, &id_dest->val);  // 第二步是否有进位
  rtl_or(&t0, &t3, &t0);              // 两步只要有一步进位，CF=1
  rtl_set_CF(&t0);

  // 8. 更新 OF (Overflow Flag)
  // 同add指令的溢出判断逻辑
  rtl_xor(&t0, &id_dest->val, &id_src->val);
  rtl_not(&t0);
  rtl_xor(&t1, &id_dest->val, &t2);
  rtl_and(&t0, &t0, &t1);
  rtl_msb(&t0, &t0, id_dest->width);
  rtl_set_OF(&t0);

  // 输出汇编指令反汇编结果
  print_asm_template2(adc);
}

// ============================================================================
// sbb 指令实现：带借位减法
// 指令格式：sbb dest, src
// 功能：dest = dest - src - CF（CF是之前运算产生的借位）
// 用途：用于多精度减法，处理高位借位
// 标志位影响：ZF、SF、CF、OF
// ============================================================================
make_EHelper(sbb) {
  // 1. 第一步减法：t2 = dest - src
  rtl_sub(&t2, &id_dest->val, &id_src->val);
  
  // 2. 记录第一步减法是否产生借位：t3 = (dest < src) ? 1 : 0
  rtl_sltu(&t3, &id_dest->val, &id_src->val);
  
  // 3. 获取当前 CF 标志（之前运算的借位）
  rtl_get_CF(&t1);
  
  // 4. 第二步减法：减去借位标志
  rtl_sub(&t2, &t2, &t1);
  
  // 5. 将最终结果写回目标操作数
  operand_write(id_dest, &t2);

  // 6. 更新 ZF 和 SF 标志
  rtl_update_ZFSF(&t2, id_dest->width);

  // 7. 更新 CF (Carry Flag)
  // CF=1 如果第一步或第二步减法产生了借位
  rtl_sltu(&t0, &id_dest->val, &t2);  // 第二步是否有借位
  rtl_or(&t0, &t3, &t0);              // 两步只要有一步借位，CF=1
  rtl_set_CF(&t0);

  // 8. 更新 OF (Overflow Flag)
  // 同sub指令的溢出判断逻辑
  rtl_xor(&t0, &id_dest->val, &id_src->val);
  rtl_xor(&t1, &id_dest->val, &t2);
  rtl_and(&t0, &t0, &t1);
  rtl_msb(&t0, &t0, id_dest->width);
  rtl_set_OF(&t0);

  // 输出汇编指令反汇编结果
  print_asm_template2(sbb);
}

// ============================================================================
// mul 指令实现：无符号乘法
// 指令格式：mul src
// 功能：将EAX（或AX/AL）与src相乘，结果存放在EDX:EAX（或DX:AX/AH:AL）
// 
// 操作数大小与寄存器对应关系：
// - 字节乘法 (width=1): AL * src -> AX
// - 字乘法 (width=2): AX * src -> DX:AX
// - 双字乘法 (width=4): EAX * src -> EDX:EAX
// ============================================================================
make_EHelper(mul) {
  // 1. 从EAX读取被乘数（根据位宽决定实际使用的寄存器部分）
  rtl_lr(&t0, R_EAX, id_dest->width);
  
  // 2. 执行无符号乘法
  // rtl_mul(高32位结果, 低32位结果, 乘数, 被乘数)
  rtl_mul(&t0, &t1, &id_dest->val, &t0);

  // 3. 根据操作数位宽，将结果写入对应的寄存器对
  switch (id_dest->width) {
    case 1:  // 字节乘法：结果存入AX
      rtl_sr_w(R_AX, &t1);
      break;
    case 2:  // 字乘法：结果存入DX:AX
      rtl_sr_w(R_AX, &t1);           // 低16位 -> AX
      rtl_shri(&t1, &t1, 16);        // 高16位移到低16位
      rtl_sr_w(R_DX, &t1);           // 高16位 -> DX
      break;
    case 4:  // 双字乘法：结果存入EDX:EAX
      rtl_sr_l(R_EDX, &t0);          // 高32位 -> EDX
      rtl_sr_l(R_EAX, &t1);          // 低32位 -> EAX
      break;
    default: assert(0);
  }

  // 输出汇编指令反汇编结果
  print_asm_template1(mul);
}

// ============================================================================
// imul1 指令实现：单操作数有符号乘法
// 指令格式：imul src
// 功能：将EAX（或AX/AL）与src（有符号数）相乘，结果存放在EDX:EAX
// 
// 操作数大小与寄存器对应关系（同mul）：
// - 字节乘法: AL * src -> AX
// - 字乘法: AX * src -> DX:AX  
// - 双字乘法: EAX * src -> EDX:EAX
// ============================================================================
make_EHelper(imul1) {
  // 1. 从EAX读取被乘数（根据位宽决定实际使用的寄存器部分）
  rtl_lr(&t0, R_EAX, id_dest->width);
  
  // 2. 执行有符号乘法
  // rtl_imul(高32位结果, 低32位结果, 乘数, 被乘数)
  rtl_imul(&t0, &t1, &id_dest->val, &t0);

  // 3. 根据操作数位宽，将结果写入对应的寄存器对
  switch (id_dest->width) {
    case 1:  // 字节乘法：结果存入AX
      rtl_sr_w(R_AX, &t1);
      break;
    case 2:  // 字乘法：结果存入DX:AX
      rtl_sr_w(R_AX, &t1);           // 低16位 -> AX
      rtl_shri(&t1, &t1, 16);        // 高16位移到低16位
      rtl_sr_w(R_DX, &t1);           // 高16位 -> DX
      break;
    case 4:  // 双字乘法：结果存入EDX:EAX
      rtl_sr_l(R_EDX, &t0);          // 高32位 -> EDX
      rtl_sr_l(R_EAX, &t1);          // 低32位 -> EAX
      break;
    default: assert(0);
  }

  // 输出汇编指令反汇编结果
  print_asm_template1(imul);
}

// ============================================================================
// imul2 指令实现：双操作数有符号乘法
// 指令格式：imul dest, src
// 功能：dest = dest * src（有符号乘法）
// 
// 与单操作数imul不同：
// - 结果只存放在dest中，不扩展到双倍宽度
// - 如果结果溢出，高位被截断，OF标志置1
// ============================================================================
make_EHelper(imul2) {
  // 1. 将src操作数符号扩展为32位
  rtl_sext(&t0, &id_src->val, id_src->width);
  
  // 2. 将dest操作数符号扩展为32位
  rtl_sext(&t1, &id_dest->val, id_dest->width);

  // 3. 执行有符号乘法（直接使用C语言的int32_t运算）
  t2 = (int32_t)t1 * (int32_t)t0;

  // 4. 将结果写回目标操作数
  operand_write(id_dest, &t2);

  // 输出汇编指令反汇编结果
  print_asm_template2(imul);
}

// ============================================================================
// imul3 指令实现：三操作数有符号乘法
// 指令格式：imul dest, src1, src2
// 功能：dest = src1 * src2（有符号乘法）
// 
// 这是x86的扩展指令，允许直接指定两个源操作数和一个目标操作数
// ============================================================================
make_EHelper(imul3) {
  // 1. 将第一个源操作数符号扩展为32位
  rtl_sext(&id_src->val, &id_src->val, id_src->width);
  
  // 2. 将第二个源操作数符号扩展为32位
  rtl_sext(&id_src2->val, &id_src2->val, id_src->width);
  
  // 3. 将目标操作数符号扩展为32位（用于符号一致性检查）
  rtl_sext(&id_dest->val, &id_dest->val, id_dest->width);

  // 4. 执行有符号乘法：src1 * src2
  rtl_imul(&t0, &t1, &id_src2->val, &id_src->val);
  
  // 5. 将结果写回目标操作数
  operand_write(id_dest, &t1);

  // 输出汇编指令反汇编结果
  print_asm_template3(imul);
}

// ============================================================================
// div 指令实现：无符号除法
// 指令格式：div src
// 功能：将EDX:EAX（或DX:AX/AH:AL）除以src，商存入EAX，余数存入EDX
// 
// 操作数大小与寄存器对应关系：
// - 字节除法 (width=1): AX / src -> AL(商), AH(余数)
// - 字除法 (width=2): DX:AX / src -> AX(商), DX(余数)
// - 双字除法 (width=4): EDX:EAX / src -> EAX(商), EDX(余数)
// ============================================================================
make_EHelper(div) {
  // 1. 根据操作数位宽，准备被除数（高位部分存入t1，低位部分存入t0）
  switch (id_dest->width) {
    case 1:  // 字节除法：被除数是AX
      rtl_li(&t1, 0);           // 高位AH清0
      rtl_lr_w(&t0, R_AX);      // 低位是AX（实际只使用AL）
      break;
    case 2:  // 字除法：被除数是DX:AX
      rtl_lr_w(&t0, R_AX);      // 低位是AX
      rtl_lr_w(&t1, R_DX);      // 高位是DX
      rtl_shli(&t1, &t1, 16);   // 将DX移到高16位
      rtl_or(&t0, &t0, &t1);    // 合并成32位被除数
      rtl_li(&t1, 0);           // 扩展为64位时高位清0
      break;
    case 4:  // 双字除法：被除数是EDX:EAX
      rtl_lr_l(&t0, R_EAX);     // 低位是EAX
      rtl_lr_l(&t1, R_EDX);     // 高位是EDX
      break;
    default: assert(0);
  }

  // 2. 执行无符号除法
  // rtl_div(商, 余数, 被除数高位, 被除数低位, 除数)
  rtl_div(&t2, &t3, &t1, &t0, &id_dest->val);

  // 3. 将结果写入对应的寄存器
  rtl_sr(R_EAX, id_dest->width, &t2);  // 商存入EAX（或AX/AL）
  if (id_dest->width == 1) {
    rtl_sr_b(R_AH, &t3);               // 字节除法：余数存入AH
  } else {
    rtl_sr(R_EDX, id_dest->width, &t3); // 字/双字除法：余数存入EDX（或DX）
  }

  // 输出汇编指令反汇编结果
  print_asm_template1(div);
}

// ============================================================================
// idiv 指令实现：有符号除法
// 指令格式：idiv src
// 功能：将EDX:EAX（或DX:AX/AH:AL）除以src（有符号数）
//       商存入EAX，余数存入EDX
// 
// 操作数大小与寄存器对应关系（同div）：
// - 字节除法: AX / src -> AL(商), AH(余数)
// - 字除法: DX:AX / src -> AX(商), DX(余数)
// - 双字除法: EDX:EAX / src -> EAX(商), EDX(余数)
// 
// 有符号除法规则：
// - 商的符号：同号得正，异号得负
// - 余数的符号：与被除数相同
// ============================================================================
make_EHelper(idiv) {
  // 1. 将除数符号扩展为32位
  rtl_sext(&id_dest->val, &id_dest->val, id_dest->width);

  // 2. 根据操作数位宽，准备被除数（高位部分存入t1，低位部分存入t0）
  switch (id_dest->width) {
    case 1:  // 字节除法：被除数是AX（AL是被除数，AH需要符号扩展）
      rtl_lr_w(&t0, R_AX);         // 读取AX
      rtl_sext(&t0, &t0, 2);       // 符号扩展为32位
      rtl_msb(&t1, &t0, 4);        // 获取符号位
      rtl_sub(&t1, &tzero, &t1);   // 如果为负，高位补全1
      break;
    case 2:  // 字除法：被除数是DX:AX
      rtl_lr_w(&t0, R_AX);         // 低位是AX
      rtl_lr_w(&t1, R_DX);         // 高位是DX
      rtl_shli(&t1, &t1, 16);      // 将DX移到高16位
      rtl_or(&t0, &t0, &t1);       // 合并成32位被除数
      rtl_msb(&t1, &t0, 4);        // 获取符号位
      rtl_sub(&t1, &tzero, &t1);   // 如果为负，高位补全1
      break;
    case 4:  // 双字除法：被除数是EDX:EAX
      rtl_lr_l(&t0, R_EAX);        // 低位是EAX
      rtl_lr_l(&t1, R_EDX);        // 高位是EDX
      break;
    default: assert(0);
  }

  // 3. 执行有符号除法
  // rtl_idiv(商, 余数, 被除数高位, 被除数低位, 除数)
  rtl_idiv(&t2, &t3, &t1, &t0, &id_dest->val);

  // 4. 将结果写入对应的寄存器
  rtl_sr(R_EAX, id_dest->width, &t2);  // 商存入EAX（或AX/AL）
  if (id_dest->width == 1) {
    rtl_sr_b(R_AH, &t3);               // 字节除法：余数存入AH
  } else {
    rtl_sr(R_EDX, id_dest->width, &t3); // 字/双字除法：余数存入EDX（或DX）
  }

  // 输出汇编指令反汇编结果
  print_asm_template1(idiv);
}