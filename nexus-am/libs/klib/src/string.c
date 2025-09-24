#include "klib.h"

#if !defined(__ISA_NATIVE__) || defined(__NATIVE_USE_KLIB__)

size_t strlen(const char *s) {
  for (size_t i = 0;; i++) {
    if (s[i] == '\0') return i;
  }
}

char *strcpy(char* dst,const char* src) {
  char* ret = dst;
  while ((*dst++ = *src++) != '\0');
  return ret;
}

char* strncpy(char* dst, const char* src, size_t n) {
  size_t i;
  for (i = 0; i < n && src[i] != '\0'; i++)
    dst[i] = src[i];
  for (; i < n; i++)
    dst[i] = '\0';
  return dst;
}

char* strcat(char* dst, const char* src) {
  char* ret = dst;
  while (*dst) dst++;
  while ((*dst++ = *src++) != '\0');
  return ret;
}

//
// notes from cppreference.com:
// Arithmetic addition and subtraction: 
// If both operands have arithmetic types, then
//   first, usual *arithmetic conversions* are performed
//
// Usual arithmetic conversions
// 5) Otherwise, both operands are integers. Both operands undergo *integer promotions*;
//
// Integer promotions
// Integer promotion is the implicit conversion of a value of any integer type with rank less or equal to 
// rank of int or of a bit-field of type _Bool(until C23) bool(since C23), int, signed int, unsigned int,
// to the value of type int or unsigned int.
//

int strcmp(const char* s1, const char* s2) {
  while (*s1 && *s2 && *s1 == *s2) {
    s1++;
    s2++;
  }
  return (unsigned char)(*s1) - (unsigned char)(*s2);
}

int strncmp(const char* s1, const char* s2, size_t n) {
  for (size_t i = 0; i < n; i++) {
    if (s1[i] != s2[i]) return (unsigned char)(s1[i]) - (unsigned char)(s2[i]);
    if (s1[i] == '\0') return 0;
  }
  return 0;
}

void* memset(void* v,int c,size_t n) {
  unsigned char* p = v;
  for (size_t i = 0; i < n; i++)
    p[i] = (unsigned char)c;
  return v;
}

void* memcpy(void* out, const void* in, size_t n) {
  unsigned char* p = out;
  const unsigned char* q = in;
  for (size_t i = 0; i < n; i++)
    p[i] = q[i];
  return out;
}

int memcmp(const void* s1, const void* s2, size_t n){
  const unsigned char* p = s1;
  const unsigned char* q = s2;
  for (size_t i = 0; i < n; i++)
    if (p[i] != q[i])
      return (unsigned char)(p[i]) - (unsigned char)(q[i]);
  return 0;
}

#endif
