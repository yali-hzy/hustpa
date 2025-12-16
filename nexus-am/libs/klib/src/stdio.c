#include <stdarg.h>

#include "klib.h"

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

void putc(char ch, char **out, int *cnt, size_t n, int need_count) {
  if (need_count && cnt && (size_t)(*cnt) >= n)
    return;
  if (*out) {
    **out = ch;
    (*out)++;
  } else
    _putc(ch);
  if (cnt)
    (*cnt)++;
}

// #define uint2str(num, base, upper, buf, len) { \
//     do { \
//       int digit = (num) % (base); \
//       if (digit < 10) \
//         buf[len++] = digit + '0'; \
//       else \
//         buf[len++] = digit - 10 + (upper ? 'A' : 'a'); \
//       num /= (base); \
//     } while (num); \
//     for (int i = 0; i < len / 2; i++) { \
//       char tmp = buf[i]; \
//       buf[i] = buf[len - 1 - i]; \
//       buf[len - 1 - i] = tmp; \
//     } \
//   }

void uint2str(unsigned int num, int base, char upper, char *buf, int *len) {
  do {
    int digit = (num) % (base);
    if (digit < 10)
      buf[(*len)++] = digit + '0';
    else
      buf[(*len)++] = digit - 10 + (upper ? 'A' : 'a');
    num /= (base);
  } while (num);
  // reverse the string
  for (int i = 0; i < (*len) / 2; i++) {
    char tmp = buf[i];
    buf[i] = buf[(*len) - 1 - i];
    buf[(*len) - 1 - i] = tmp;
  }
}

// #define handle_negative(num, intmax, plus_sign, space_sign, buf, len) { \
//     if ((num) > (intmax)) { \
//       buf[len++] = '-'; \
//       (num) = -(num); \
//     } else { \
//       if (plus_sign) \
//         buf[len++] = '+'; \
//       if (space_sign) \
//         buf[len++] = ' '; \
//     } \
//   }

void handle_negative(unsigned int *num, unsigned int intmax, char plus_sign,
                     char space_sign, char *buf, int *len) {
  if (*num > intmax) {
    buf[(*len)++] = '-';
    *num = -(int)(*num);
  } else {
    if (plus_sign)
      buf[(*len)++] = '+';
    if (space_sign)
      buf[(*len)++] = ' ';
  }
}

// #define handle_width(buf, len, width, zero_pad, left_align, count, out) { \
//     if (len < width) { \
//       if (left_align) { \
//         for (int i = 0; i < len; i++) \
//           putc(buf[i], &out, &count); \
//         for (int i = len; i < width; i++) \
//           putc(' ', &out, &count); \
//       } else { \
//         char pad_char = zero_pad ? '0' : ' '; \
//         for (int i = len; i < width; i++) \
//           putc(pad_char, &out, &count); \
//         for (int i = 0; i < len; i++) \
//           putc(buf[i], &out, &count); \
//       } \
//     } else { \
//       for (int i = 0; i < len; i++) \
//         putc(buf[i], &out, &count); \
//     } \
//   }

void handle_width(const char *buf, int len, int width, char zero_pad, char left_align,
                  int *count, char **out, size_t n, int need_count) {
  if (len < width) {
    if (left_align) {
      for (int i = 0; i < len; i++)
        putc(buf[i], out, count, n, need_count);
      for (int i = len; i < width; i++)
        putc(' ', out, count, n, need_count);
    } else {
      char pad_char = zero_pad ? '0' : ' ';
      for (int i = len; i < width; i++)
        putc(pad_char, out, count, n, need_count);
      for (int i = 0; i < len; i++)
        putc(buf[i], out, count, n, need_count);
    }
  } else {
    for (int i = 0; i < len; i++)
      putc(buf[i], out, count, n, need_count);
  }
}

#define get_int(num, intmax, length_modifier, sign)                            \
  {                                                                            \
    switch (length_modifier) {                                                 \
    case 1:                                                                    \
      num = (sign char)va_arg(ap, sign int);                                   \
      intmax = ((unsigned char)-1) >> 1;                                       \
      break;                                                                   \
    case 2:                                                                    \
      num = (sign short)va_arg(ap, sign int);                                  \
      intmax = ((unsigned short)-1) >> 1;                                      \
      break;                                                                   \
    /* case 3:                                                                 \
      num = va_arg(ap, sign long);                                             \
      intmax = ((unsigned long)-1) >> 1;                                       \
      break;                                                                   \
    case 4:                                                                    \
      num = va_arg(ap, sign long long);                                        \
      intmax = ((unsigned long long)-1) >> 1;                                  \
      break; */                                                                \
    default:                                                                   \
      num = va_arg(ap, sign int);                                              \
      intmax = ((unsigned int)-1) >> 1;                                        \
      break;                                                                   \
    }                                                                          \
  }

// #define int_out(num, base, sign, upper, intmax, buf, len, plus_sign,
// space_sign, width, zero_pad, left_align, count, out) { \
//     if (sign) \
//       handle_negative(num, intmax, plus_sign, space_sign, buf, len); \
//     char *num_buf = buf + len; \
//     int num_len = 0; \
//     uint2str(num, base, upper, num_buf, num_len); \
//     len += num_len; \
//     handle_width(buf, len, width, zero_pad, left_align, count, out); \
//   }

void int_out(unsigned int num, int base, char sign, char upper,
             unsigned int intmax, char *buf, int len, char plus_sign,
             char space_sign, int width, char zero_pad, char left_align,
             int *count, char **out, size_t n, int need_count) {
  if (sign)
    handle_negative(&num, intmax, plus_sign, space_sign, buf, &len);
  char *num_buf = buf + len;
  int num_len = 0;
  uint2str(num, base, upper, num_buf, &num_len);
  len += num_len;
  handle_width(buf, len, width, zero_pad, left_align, count, out, n,
               need_count);
}

int printf_core(char *out, size_t n, const char *fmt, va_list ap,
                char need_count) {
  int count = 0;
  for (const char *p = fmt; *p != '\0'; p++) {
    if (*p != '%') {
      putc(*p, &out, &count, n, need_count);
      continue;
    }
    p++;

    // parse flags
    char sharp = 0;
    char zero_pad = 0;
    char left_align = 0;
    char space_sign = 0;
    char plus_sign = 0;
    while (1) {
      char flag_completed = 0;
      switch (*p) {
      case '#':
        sharp = 1;
        p++;
        break;
      case '0':
        zero_pad = 1;
        p++;
        break;
      case '-':
        left_align = 1;
        p++;
        break;
      case ' ':
        space_sign = 1;
        p++;
        break;
      case '+':
        plus_sign = 1;
        p++;
        break;
      default:
        flag_completed = 1;
        break;
      }
      if (flag_completed)
        break;
    }
    if (left_align)
      zero_pad = 0;
    if (plus_sign)
      space_sign = 0;

    // parse width
    int width = 0;
    while (*p >= '0' && *p <= '9') {
      width = width * 10 + (*p - '0');
      p++;
    }
    if (*p == '.') {
      printf("Warning: Precision is not supported.\n");
      p++;
      while (*p >= '0' && *p <= '9')
        p++;
    }
    char length_modifier = 0;
    char integer_type = 0;
    switch (*p) {
    case 'h':
      integer_type = 1;
      length_modifier = 2;
      if (*(p + 1) == 'h') {
        length_modifier = 1;
        p++;
      }
      p++;
      break;
    case 'l':
      printf("Warning: Length modifier '%c' is not supported.\n", *p);
      integer_type = 1;
      length_modifier = 3;
      if (*(p + 1) == 'l') {
        length_modifier = 4;
        p++;
      }
      p++;
      break;
    case 'L':
    case 'j':
    case 'z':
    case 't':
      printf("Warning: Length modifier '%c' is not supported.\n", *p);
      p++;
      break;
    default:
      break;
    }

    // parse specifier
    char buf[70];
    int len = 0;
    unsigned int num;
    unsigned int intmax;
    switch (*p) {
    case 'd':
    case 'i': {
      if (!integer_type && length_modifier)
        printf("Warning: Wrong length modifier\n");
      get_int(num, intmax, length_modifier, signed);
      int_out(num, 10, 1, 0, intmax, buf, len, plus_sign, space_sign, width,
              zero_pad, left_align, &count, &out, n, need_count);
      break;
    }
    case 'o': {
      if (!integer_type && length_modifier)
        printf("Warning: Wrong length modifier\n");
      get_int(num, intmax, length_modifier, unsigned);
      if (sharp && num) {
        buf[len++] = '0';
      }
      int_out(num, 8, 0, 0, intmax, buf, len, plus_sign, space_sign, width,
              zero_pad, left_align, &count, &out, n, need_count);
      break;
    }
    case 'u': {
      if (!integer_type && length_modifier)
        printf("Warning: Wrong length modifier\n");
      get_int(num, intmax, length_modifier, unsigned);
      int_out(num, 10, 0, 0, intmax, buf, len, plus_sign, space_sign, width,
              zero_pad, left_align, &count, &out, n, need_count);
      break;
    }
    case 'p':
      sharp = 1;
    case 'x': {
      if (!integer_type && length_modifier)
        printf("Warning: Wrong length modifier\n");
      get_int(num, intmax, length_modifier, unsigned);
      if (sharp && num) {
        buf[len++] = '0';
        buf[len++] = 'x';
      }
      int_out(num, 16, 0, 0, intmax, buf, len, plus_sign, space_sign, width,
              zero_pad, left_align, &count, &out, n, need_count);
      break;
    }
    case 'X': {
      if (!integer_type && length_modifier)
        printf("Warning: Wrong length modifier\n");
      get_int(num, intmax, length_modifier, unsigned);
      if (sharp && num) {
        buf[len++] = '0';
        buf[len++] = 'X';
      }
      int_out(num, 16, 0, 1, intmax, buf, len, plus_sign, space_sign, width,
              zero_pad, left_align, &count, &out, n, need_count);
      break;
    }
    case 's': {
      const char *str = va_arg(ap, const char *);
      len = strlen(str);
      handle_width(str, len, width, 0, left_align, &count, &out, n, need_count);
      break;
    }
    case 'c': {
      unsigned char ch = (unsigned char)va_arg(ap, int);
      unsigned char *ch_buf = &ch;
      len = 1;
      handle_width((const char *)ch_buf, len, width, 0, left_align, &count, &out, n,
                   need_count);
      break;
    }
    case '%': {
      putc('%', &out, &count, n, need_count);
      break;
    }
    case 'e':
    case 'E':
    case 'f':
    case 'F':
    case 'g':
    case 'G':
    case 'a':
    case 'A':
    case 'C':
    case 'S':
    case 'n':
    case 'm': {
      printf("Warning: Format specifier '%%%c' is not supported.\n", *p);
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
    putc('\0', &out, NULL, n, need_count);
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
