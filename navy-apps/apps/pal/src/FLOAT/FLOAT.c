#include "FLOAT.h"
#include <stdint.h>
#include <assert.h>

// 计算两个定点数的乘法，返回的结果仍然是定点数
FLOAT F_mul_F(FLOAT a, FLOAT b) {
  // 计算 (a * b) >> 16
  // imull结果在edx:eax中，右移16位 = (edx<<16) | (eax>>16)
  int result;
  __asm__ volatile(
    "imull %2\n\t"           // edx:eax = a * b
    "shrl $16, %%eax\n\t"   // eax = eax >> 16 (取高16位)
    "shll $16, %%edx\n\t"   // edx = edx << 16
    "orl %%edx, %%eax\n\t"  // eax = (edx<<16) | (eax>>16)
    : "=a"(result)
    : "r"(b), "a"(a)
    : "edx", "cc"
  );
  return (FLOAT)result;
}

// 计算两个定点数的除法，返回的结果仍然是定点数
FLOAT F_div_F(FLOAT a, FLOAT b) {
  assert(b != 0);
  // 计算 (a << 16) / b
  // 先将a扩展为64位，再左移16位，最后64位除法
  int result;
  __asm__ volatile(
    "cltd\n\t"                 // 符号扩展eax到edx:eax
    "movl %%eax, %%ecx\n\t"    // ecx保存原始a值
    "shll $16, %%eax\n\t"      // eax = a << 16 (低32位)
    "shrl $16, %%ecx\n\t"      // ecx = a >> 16 (无符号，取高位)
    "shll $16, %%edx\n\t"      // edx = 符号位 << 16
    "orl %%ecx, %%edx\n\t"     // edx = (符号<<16) | (a>>16) (高32位)
    "idivl %2\n\t"             // edx:eax / b，商在eax
    : "=a"(result)
    : "a"(a), "r"(b)
    : "edx", "ecx", "cc"
  );
  return (FLOAT)result;
}

// 把 C 语言中的 float 常量转换为 FLOAT 定点数
FLOAT f2F(float a) {
  /* 从float的位模式提取信息，转换为FLOAT定点数
   * float格式: 1位符号 + 8位指数 + 23位尾数
   * 不能使用浮点运算，需要位操作 */
  uint32_t bits = *(uint32_t*)&a;

  // 提取符号位
  int sign = (bits >> 31) ? -1 : 1;

  // 提取指数（移码表示，偏移127）
  int exponent = ((bits >> 23) & 0xFF) - 127;

  // 提取尾数（隐含前导1）
  uint32_t mantissa = (bits & 0x7FFFFF) | 0x800000;

  // 根据指数调整定点数位置
  // mantissa是24位定点数（23位小数 + 隐含的1）
  // 需要转换为16位小数的定点数
  FLOAT result;
  if (exponent >= 0) {
    // 左移 (exponent - 7) 位来调整
    // 因为 mantissa 有24位，指数为0时值为 1.xxx
    // 转换为定点数需要左移16位，所以总左移 (exponent + 16 - 23) = exponent - 7
    if (exponent - 7 >= 0) {
      result = (FLOAT)(mantissa << (exponent - 7));
    } else {
      result = (FLOAT)(mantissa >> (7 - exponent));
    }
  } else {
    // 负指数，需要右移
    result = (FLOAT)(mantissa >> (7 - exponent));
  }

  return sign * result;
}

// 返回定点数的绝对值
FLOAT Fabs(FLOAT a) {
  return a < 0 ? -a : a;
}

/* Functions below are already implemented */

// 计算定点数平方根
FLOAT Fsqrt(FLOAT x) {
  FLOAT dt, t = int2F(2);

  do {
    dt = F_div_int((F_div_F(x, t) - t), 2);
    t += dt;
  } while(Fabs(dt) > f2F(1e-4));

  return t;
}

// Fpow 实际用于计算立方根，也就是近似计算
FLOAT Fpow(FLOAT x, FLOAT y) {
  /* we only compute x^0.333 */
  FLOAT t2, dt, t = int2F(2);

  do {
    t2 = F_mul_F(t, t);
    dt = (F_div_F(x, t2) - t) / 3;
    t += dt;
  } while(Fabs(dt) > f2F(1e-4));

  return t;
}
