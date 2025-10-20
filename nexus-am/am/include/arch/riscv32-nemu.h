#ifndef __ARCH_H__
#define __ARCH_H__

struct _Context {
  union {
    struct _AddressSpace *as;
    uintptr_t gpr[32];
  };
  uintptr_t cause, status, epc;
};

#define GPR1 gpr[17]
#define GPR2 gpr[10]
#define GPR3 gpr[11]
#define GPR4 gpr[12]
#define GPRx gpr[10]

#endif
