#include "nemu.h"
#include "../../nexus-am/am/include/riscv32.h"

#define STAP_MODE_SV32 0x80000000

static paddr_t page_translate(vaddr_t addr) {
  if ((cpu.satp & STAP_MODE_SV32) == 0)
    return addr;

  uint32_t pdir_idx = PDX(addr);
  uint32_t ptab_idx = PTX(addr);
  uint32_t offset    = OFF(addr);

  paddr_t kpdir = (cpu.satp & 0x003fffff) << 12;
  printf("kpdir = 0x%08x\n", kpdir);
  PDE pde = paddr_read(kpdir + pdir_idx * sizeof(PDE), sizeof(PDE));
  Assert(pde & PTE_V, "Invalid PDE (0x%08x) for vaddr 0x%08x at pc = 0x%08x", pde, addr, cpu.pc);

  PTE pte = paddr_read(PTE_ADDR(pde) + ptab_idx * sizeof(PTE), sizeof(PTE));
  Assert(pte & PTE_V, "Invalid PTE (0x%08x) for vaddr 0x%08x at pc = 0x%08x", pte, addr, cpu.pc);

  paddr_t paddr = PTE_ADDR(pte) | offset;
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
