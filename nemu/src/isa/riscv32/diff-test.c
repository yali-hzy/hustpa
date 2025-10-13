#include "nemu.h"
#include "monitor/diff-test.h"

bool isa_difftest_checkregs(CPU_state *ref_r, vaddr_t pc) {
  for (int i = 0; i < 32; i ++)
    if (ref_r->gpr[i]._32 != cpu.gpr[i]._32) {
      printf("Difftest failed at pc = 0x%08x\n", pc);
      printf("reg %s is different, ref = 0x%08x, dut = 0x%08x\n",
             reg_name(i, 4), ref_r->gpr[i]._32, cpu.gpr[i]._32);
      return false;
    }
  if (ref_r->pc != cpu.pc) {
    printf("Difftest failed at pc = 0x%08x\n", pc);
    printf("pc is different, ref = 0x%08x, dut = 0x%08x\n",
           ref_r->pc, cpu.pc);
    return false;
  }
  return true;
}

void isa_difftest_attach(void) {
  ref_difftest_memcpy_from_dut(0x80000000, pmem, PMEM_SIZE);
  ref_difftest_setregs(&cpu);
  // TODO: sync csr
}
