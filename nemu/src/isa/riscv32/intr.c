#include "rtl/rtl.h"
#include "cpu/exec.h"

#define IRQ_TIMER 0x80000005

void raise_intr(uint32_t NO, vaddr_t epc) {
  /* TODO: Trigger an interrupt/exception with ``NO''.
   * That is, use ``NO'' to index the IDT.
   */
  rtl_li(&cpu.sepc, epc);
  rtl_li(&cpu.scause, NO);
  decinfo.jmp_pc = cpu.stvec;
  cpu.sstatus.SPIE = cpu.sstatus.SIE;
  cpu.sstatus.SIE = 0;
  rtl_j(cpu.stvec);
}

bool isa_query_intr(void) {
  if ( cpu.sstatus.SIE && cpu.INTR ) {
    cpu.INTR = false;
    raise_intr(IRQ_TIMER, cpu.pc);
    return true;
  }
  return false;
}
