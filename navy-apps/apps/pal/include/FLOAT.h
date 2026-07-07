#ifndef __FLOAT_H__
#define __FLOAT_H__

#include "assert.h"

// FLOAT 其实就是 int，只是我们人为规定它低 16 位表示小数。这样做的好处是所有计算都可以使用整数指令完成，不需要 NEMU 支持 x87 浮点指令。
typedef int FLOAT;

// 这个宏表示定点数中小数部分占 16 位
#define FLOAT_FRACTION_BITS 16
// FLOAT_ONE 表示定点数中的 1.0
#define FLOAT_ONE (1 << FLOAT_FRACTION_BITS)

// 将一个 FLOAT 定点数转换为普通整数
static inline int F2int(FLOAT a) {
  return a >> FLOAT_FRACTION_BITS;
}

// 将普通整数转换为 FLOAT 定点数
static inline FLOAT int2F(int a) {
  return a << FLOAT_FRACTION_BITS;
}

// 计算一个定点数和普通整数的乘法
static inline FLOAT F_mul_int(FLOAT a, int b) {
  return a * b;
}

// 计算一个定点数除以普通整数
static inline FLOAT F_div_int(FLOAT a, int b) {
  return a / b;
}

FLOAT f2F(float);
FLOAT F_mul_F(FLOAT, FLOAT);
FLOAT F_div_F(FLOAT, FLOAT);
FLOAT Fabs(FLOAT);
FLOAT Fsqrt(FLOAT);
FLOAT Fpow(FLOAT, FLOAT);

#endif
