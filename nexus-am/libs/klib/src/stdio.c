#include "klib.h"

static int _vsnprintf(char *out, size_t n, const char *fmt, va_list ap) {
  char *start = out;
  char *end = out + n - 1;

  while (*fmt) {
    if (*fmt != '%') {
      if (out < end) *out = *fmt;
      out++;
      fmt++;
      continue;
    }

    fmt++; // skip '%'

    // Parse flags
    int pad_zero = 0;
    int left_align = 0;
    int width = 0;
    int long_flag = 0;

    if (*fmt == '-') { left_align = 1; fmt++; }
    if (*fmt == '0') { pad_zero = 1; fmt++; }

    // Parse width
    while (*fmt >= '0' && *fmt <= '9') {
      width = width * 10 + (*fmt - '0');
      fmt++;
    }

    // Parse length modifier
    if (*fmt == 'l') { long_flag = 1; fmt++; }

    char buf[32];
    char *str = buf;
    int len = 0;
    int base = 10;
    int is_negative = 0;
    unsigned long num;

    switch (*fmt) {
      case 'd':
      case 'i': {
        long val = long_flag ? va_arg(ap, long) : va_arg(ap, int);
        if (val < 0) {
          is_negative = 1;
          num = -val;
        } else {
          num = val;
        }
        // Convert to string
        do {
          buf[len++] = '0' + (num % base);
          num /= base;
        } while (num);
        if (is_negative) buf[len++] = '-';
        // Reverse
        for (int i = 0; i < len / 2; i++) {
          char tmp = buf[i];
          buf[i] = buf[len - 1 - i];
          buf[len - 1 - i] = tmp;
        }
        buf[len] = '\0';
        break;
      }
      case 'u': {
        num = long_flag ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
        do {
          buf[len++] = '0' + (num % base);
          num /= base;
        } while (num);
        // Reverse
        for (int i = 0; i < len / 2; i++) {
          char tmp = buf[i];
          buf[i] = buf[len - 1 - i];
          buf[len - 1 - i] = tmp;
        }
        buf[len] = '\0';
        break;
      }
      case 'x':
      case 'X': {
        num = long_flag ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
        base = 16;
        do {
          int digit = num % base;
          buf[len++] = digit < 10 ? '0' + digit : (*fmt == 'x' ? 'a' : 'A') + digit - 10;
          num /= base;
        } while (num);
        // Reverse
        for (int i = 0; i < len / 2; i++) {
          char tmp = buf[i];
          buf[i] = buf[len - 1 - i];
          buf[len - 1 - i] = tmp;
        }
        buf[len] = '\0';
        break;
      }
      case 'c': {
        char c = (char)va_arg(ap, int);
        buf[0] = c;
        buf[1] = '\0';
        len = 1;
        break;
      }
      case 's': {
        str = va_arg(ap, char *);
        if (!str) str = "(null)";
        len = strlen(str);
        break;
      }
      case 'p': {
        num = (unsigned long)va_arg(ap, void *);
        base = 16;
        do {
          int digit = num % base;
          buf[len++] = digit < 10 ? '0' + digit : 'a' + digit - 10;
          num /= base;
        } while (num);
        buf[len++] = 'x';
        buf[len++] = '0';
        // Reverse
        for (int i = 0; i < len / 2; i++) {
          char tmp = buf[i];
          buf[i] = buf[len - 1 - i];
          buf[len - 1 - i] = tmp;
        }
        buf[len] = '\0';
        break;
      }
      case '%': {
        buf[0] = '%';
        buf[1] = '\0';
        len = 1;
        break;
      }
      default:
        buf[0] = '%';
        buf[1] = *fmt;
        buf[2] = '\0';
        len = 2;
        break;
    }

    // Padding
    int pad_len = width > len ? width - len : 0;
    char pad_char = pad_zero ? '0' : ' ';

    if (!left_align) {
      while (pad_len-- > 0) {
        if (out < end) *out = pad_char;
        out++;
      }
    }

    for (int i = 0; i < len; i++) {
      if (out < end) *out = str[i];
      out++;
    }

    if (left_align) {
      while (pad_len-- > 0) {
        if (out < end) *out = ' ';
        out++;
      }
    }

    fmt++;
  }

  if (out < end) *out = '\0';
  else if (n > 0) *(end) = '\0';

  return out - start;
}

int printf(const char* fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  char buf[256];
  int ret = _vsnprintf(buf, sizeof(buf), fmt, ap);
  va_end(ap);

  for (int i = 0; buf[i]; i++) {
    _putc(buf[i]);
  }
  return ret;
}

int sprintf(char* out, const char* format, ...) {
  va_list ap;
  va_start(ap, format);
  int ret = _vsnprintf(out, 65536, format, ap);
  va_end(ap);
  return ret;
}

int snprintf(char* s, size_t n, const char* format, ...) {
  va_list ap;
  va_start(ap, format);
  int ret = _vsnprintf(s, n, format, ap);
  va_end(ap);
  return ret;
}

int vsprintf(char *str, const char *format, va_list ap) {
  return _vsnprintf(str, 65536, format, ap);
}

int vsnprintf(char *str, size_t size, const char *format, va_list ap) {
  return _vsnprintf(str, size, format, ap);
}

int sscanf(const char *str, const char *format, ...) {
  // Simple implementation
  va_list ap;
  va_start(ap, format);
  int count = 0;

  while (*format) {
    if (*format == '%') {
      format++;
      if (*format == 'd') {
        int *val = va_arg(ap, int *);
        // Skip whitespace
        while (*str == ' ' || *str == '\t') str++;
        int neg = 0;
        if (*str == '-') { neg = 1; str++; }
        int num = 0;
        while (*str >= '0' && *str <= '9') {
          num = num * 10 + (*str - '0');
          str++;
        }
        *val = neg ? -num : num;
        count++;
      } else if (*format == 's') {
        char *val = va_arg(ap, char *);
        // Skip whitespace
        while (*str == ' ' || *str == '\t') str++;
        while (*str && *str != ' ' && *str != '\t') {
          *val++ = *str++;
        }
        *val = '\0';
        count++;
      } else if (*format == 'x') {
        int *val = va_arg(ap, int *);
        // Skip whitespace
        while (*str == ' ' || *str == '\t') str++;
        int num = 0;
        while ((*str >= '0' && *str <= '9') || (*str >= 'a' && *str <= 'f') || (*str >= 'A' && *str <= 'F')) {
          char c = *str;
          if (c >= '0' && c <= '9') num = num * 16 + (c - '0');
          else if (c >= 'a' && c <= 'f') num = num * 16 + (c - 'a' + 10);
          else num = num * 16 + (c - 'A' + 10);
          str++;
        }
        *val = num;
        count++;
      }
      format++;
    } else {
      // Match literal character
      if (*str != *format) break;
      str++;
      format++;
    }
  }

  va_end(ap);
  return count;
}
