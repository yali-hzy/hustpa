#include "nemu.h"
#include "../../nexus-am/am/include/riscv32.h"

#define STAP_MODE_SV32 0x80000000

static paddr_t page_translate(vaddr_t addr) {
  if ((cpu.satp & STAP_MODE_SV32) == 0)
    return addr;

  uint32_t pdir_idx = PDX(addr);
  uint32_t ptab_idx = PTX(addr);
  uint32_t offset    = OFF(addr);

  printf("page_translate va = 0x%x\n", addr);
  printf("  pdir_idx = %d, ptab_idx = %d, offset = %d\n", pdir_idx, ptab_idx, offset);

  printf("satp = 0x%x\n", cpu.satp);
  intptr_t kpdir = (intptr_t)(cpu.satp & 0x003fffff) << 12;
  printf("kpdir = %p\n", (void *)kpdir);
  PDE pde = ((PDE *)kpdir)[pdir_idx];
  assert(pde & PTE_V);
  printf("  pde = 0x%x\n", pde);
  PTE *ptab = (PTE *)(intptr_t)PTE_ADDR(pde);

  PTE pte = ptab[ptab_idx];
  assert(pte & PTE_V);
  paddr_t paddr = PTE_ADDR(pte) | offset;

  printf("page_translate va = 0x%x to pa = 0x%x\n", addr, paddr);
  printf("  pde = 0x%x, pte = 0x%x\n", pde, pte);

  return paddr;
}

uint32_t isa_vaddr_read(vaddr_t addr, int len) {
  paddr_t paddr = page_translate(addr);
  return paddr_read(paddr, len);
}

void isa_vaddr_write(vaddr_t addr, uint32_t data, int len) {
  paddr_t paddr = page_translate(addr);
  paddr_write(paddr, data, len);
}
