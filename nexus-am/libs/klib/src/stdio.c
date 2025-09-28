#include "klib.h"
#include <stdarg.h>

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

void putc(char ch, char **out, int *cnt) {
  if (*out) {
    **out = ch;
    (*out)++;
  } else
    _putc(ch);
  if (cnt)
    (*cnt)++;
}

int printf_core(char *out, size_t n, const char *fmt, va_list ap, char need_count) {
  int count = 0;
  for (const char *p = fmt; *p != '\0'; p++) {
    if (*p != '%') {
      putc(*p, &out, &count);
      continue;
    }
    p++;
    switch (*p)
    {
    case 'd': {
      int num = va_arg(ap, int);
      if (num < 0) {
        putc('-', &out, &count);
        num = -num;
      }
      char buf[16];
      int i = 0;
      do {
        buf[i++] = (num % 10) + '0';
        num /= 10;
      } while (num);
      while (i--) {
        putc(buf[i], &out, &count);
      }
      break;
    }
    case 's': {
      const char *str = va_arg(ap, const char *);
      while (*str) {
        putc(*str++, &out, &count);
      }
      break;
    }
    case 'c': {
      char ch = (char)va_arg(ap, int);
      putc(ch, &out, &count);
      break;
    }
    case '%': {
      putc('%', &out, &count);
      break;
    }
    default: {
      printf("Unknown format specifier: %%%c\n", *p);
      break;
    }
    }
    if (need_count && count >= n)
      break;
  }
  if (!need_count || count < n)
    putc('\0', &out, NULL);
  return count;
}

int printf(const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = printf_core(NULL, -1, fmt, ap, 0);
  va_end(ap);
  return ret;
}

int vsprintf(char *out, const char *fmt, va_list ap) {
  return printf_core(out, -1, fmt, ap, 0);
}

int sprintf(char *out, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = vsprintf(out, fmt, ap);
  va_end(ap);
  return ret;
}

int snprintf(char *out, size_t n, const char *fmt, ...) {
  va_list ap;
  va_start(ap, fmt);
  int ret = printf_core(out, n, fmt, ap, 1);
  va_end(ap);
  return ret;
}

#endif
