#include "klib.h"

void* memset(void* v, int c, size_t n) {
  char *p = (char *)v;
  while (n--) *p++ = c;
  return v;
}

void* memcpy(void* dst, const void* src, size_t n) {
  char *d = (char *)dst;
  const char *s = (const char *)src;
  while (n--) *d++ = *s++;
  return dst;
}

void* memmove(void* dst, const void* src, size_t n) {
  char *d = (char *)dst;
  const char *s = (const char *)src;
  if (d < s) {
    while (n--) *d++ = *s++;
  } else {
    d += n;
    s += n;
    while (n--) *--d = *--s;
  }
  return dst;
}

int memcmp(const void* s1, const void* s2, size_t n) {
  const char *p1 = (const char *)s1;
  const char *p2 = (const char *)s2;
  while (n--) {
    if (*p1 != *p2) return *p1 - *p2;
    p1++;
    p2++;
  }
  return 0;
}

size_t strlen(const char* s) {
  const char *p = s;
  while (*p) p++;
  return p - s;
}

char* strcat(char* dst, const char* src) {
  char *p = dst;
  while (*p) p++;
  while ((*p++ = *src++));
  return dst;
}

char* strcpy(char* dst, const char* src) {
  char *p = dst;
  while ((*p++ = *src++));
  return dst;
}

char* strncpy(char* dst, const char* src, size_t n) {
  char *p = dst;
  while (n && (*p++ = *src++)) n--;
  while (n--) *p++ = '\0';
  return dst;
}

int strcmp(const char* s1, const char* s2) {
  while (*s1 && *s1 == *s2) {
    s1++;
    s2++;
  }
  return *(unsigned char *)s1 - *(unsigned char *)s2;
}

int strncmp(const char* s1, const char* s2, size_t n) {
  while (n && *s1 && *s1 == *s2) {
    s1++;
    s2++;
    n--;
  }
  if (n == 0) return 0;
  return *(unsigned char *)s1 - *(unsigned char *)s2;
}

char* strtok(char* s, const char* delim) {
  static char *last = NULL;
  if (s) last = s;
  if (!last) return NULL;

  // Skip leading delimiters
  while (*last) {
    const char *d = delim;
    int found = 0;
    while (*d) {
      if (*last == *d) { found = 1; break; }
      d++;
    }
    if (!found) break;
    last++;
  }

  if (!*last) { last = NULL; return NULL; }

  char *start = last;
  while (*last) {
    const char *d = delim;
    while (*d) {
      if (*last == *d) {
        *last = '\0';
        last++;
        return start;
      }
      d++;
    }
    last++;
  }
  last = NULL;
  return start;
}

char* strstr(const char *haystack, const char *needle) {
  if (!*needle) return (char *)haystack;
  while (*haystack) {
    const char *h = haystack;
    const char *n = needle;
    while (*h && *n && *h == *n) { h++; n++; }
    if (!*n) return (char *)haystack;
    haystack++;
  }
  return NULL;
}

const char* strchr(const char *s, int c) {
  while (*s) {
    if (*s == c) return s;
    s++;
  }
  return (c == '\0') ? s : NULL;
}
