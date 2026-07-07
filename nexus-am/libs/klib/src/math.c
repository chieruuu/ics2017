#include "klib.h"

float sqrtf(float x) {
  if (x < 0) return 0;
  if (x == 0) return 0;

  float guess = x / 2.0f;
  for (int i = 0; i < 20; i++) {
    guess = (guess + x / guess) / 2.0f;
  }
  return guess;
}

float fabsf(float x) {
  return x < 0 ? -x : x;
}

float floorf(float x) {
  int i = (int)x;
  return (x < 0 && x != i) ? i - 1.0f : i;
}

float ceilf(float x) {
  int i = (int)x;
  return (x > 0 && x != i) ? i + 1.0f : i;
}

static const float PI = 3.14159265358979323846f;

float sinf(float x) {
  // Reduce to [-pi, pi]
  while (x > PI) x -= 2 * PI;
  while (x < -PI) x += 2 * PI;

  float x2 = x * x;
  float result = x;
  float term = x;

  for (int i = 1; i <= 10; i++) {
    term *= -x2 / ((2 * i) * (2 * i + 1));
    result += term;
  }
  return result;
}

float cosf(float x) {
  return sinf(x + PI / 2);
}

float powf(float base, float exp) {
  if (exp == 0) return 1;
  if (exp < 0) return 1.0f / powf(base, -exp);

  float result = 1;
  int n = (int)exp;
  float frac = exp - n;

  // Integer part
  for (int i = 0; i < n; i++) {
    result *= base;
  }

  // Fractional part (simple approximation)
  if (frac > 0) {
    float sq = sqrtf(base);
    if (frac >= 0.5f) {
      result *= sq;
      frac -= 0.5f;
    }
    if (frac > 0) {
      sq = sqrtf(sq);
      if (frac >= 0.25f) {
        result *= sq;
      }
    }
  }

  return result;
}

float fmodf(float x, float y) {
  if (y == 0) return x;
  return x - (int)(x / y) * y;
}
