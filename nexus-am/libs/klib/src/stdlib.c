#include "klib.h"

int atoi(const char* nptr) {
  int n = 0;
  int sign = 1;

  while (*nptr == ' ' || *nptr == '\t' || *nptr == '\n') nptr++;

  if (*nptr == '-') { sign = -1; nptr++; }
  else if (*nptr == '+') nptr++;

  while (*nptr >= '0' && *nptr <= '9') {
    n = n * 10 + (*nptr - '0');
    nptr++;
  }

  return sign * n;
}

int abs(int x) {
  return x < 0 ? -x : x;
}

static unsigned long _seed = 1;

void srand(unsigned int seed) {
  _seed = seed;
}

int rand() {
  _seed = _seed * 1103515245 + 12345;
  return (_seed >> 16) & 0x7fff;
}

void qsort(void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *)) {
  // Simple bubble sort implementation
  char *arr = (char *)base;
  for (size_t i = 0; i < nmemb - 1; i++) {
    for (size_t j = 0; j < nmemb - 1 - i; j++) {
      char *a = arr + j * size;
      char *b = arr + (j + 1) * size;
      if (compar(a, b) > 0) {
        // Swap
        for (size_t k = 0; k < size; k++) {
          char tmp = a[k];
          a[k] = b[k];
          b[k] = tmp;
        }
      }
    }
  }
}
