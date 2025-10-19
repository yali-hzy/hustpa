#ifndef __RISCV32_REG_H__
#define __RISCV32_REG_H__

#include "common.h"

#define PC_START (0x80000000u + IMAGE_START)

typedef struct {
  struct {
    rtlreg_t _32;
  } gpr[32];

  vaddr_t pc;
  rtlreg_t stvec, sepc, scause;

  union {
    rtlreg_t _32;
    struct {
      rtlreg_t UIE       :  1;
      rtlreg_t SIE       :  1;
      rtlreg_t zero3_2   :  2;
      rtlreg_t UPIE      :  1;
      rtlreg_t SPIE      :  1;
      rtlreg_t zero7_6   :  2;
      rtlreg_t SPP       :  1;
      rtlreg_t zero12_9  :  4;
      rtlreg_t FS        :  2;
      rtlreg_t XS        :  2;
      rtlreg_t zero17    :  1;
      rtlreg_t SUM       :  1;
      rtlreg_t MXR       :  1;
      rtlreg_t zero30_20 : 11;
      rtlreg_t SD        :  1;
    };
  } sstatus;

  rtlreg_t satp;

  bool INTR;

} CPU_state;

extern CPU_state cpu;

static inline int check_reg_index(int index) {
  assert(index >= 0 && index < 32);
  return index;
}

#define reg_l(index) (cpu.gpr[check_reg_index(index)]._32)

static inline rtlreg_t* csr_rtl(int index) {
  switch (index) {
    case 0x105: return &cpu.stvec;
    case 0x141: return &cpu.sepc;
    case 0x142: return &cpu.scause;
    case 0x100: return &cpu.sstatus._32;
    case 0x180: return &cpu.satp;
    default: assert(0);
  }
}

static inline const char* reg_name(int index, int width) {
  extern const char* regsl[];
  assert(index >= 0 && index < 32);
  return regsl[index];
}

static inline const char* csr_name(int index) {
  switch (index) {
    case 0x105: return "stvec";
    case 0x141: return "sepc";
    case 0x142: return "scause";
    case 0x100: return "sstatus";
    case 0x180: return "satp";
    default: assert(0);
  }
}

void isa_reg_display();
uint32_t isa_reg_str2val(const char* s, bool* success);

#endif
