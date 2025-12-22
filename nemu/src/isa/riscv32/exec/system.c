#include "cpu/exec.h"

make_EHelper(env) {
  if (decinfo.isa.instr.csr == 0x000) { // ecall
    raise_intr(8, *pc - 4);
  } else if (decinfo.isa.instr.csr == 0x102) { // sret
    decinfo.jmp_pc = cpu.sepc;
    cpu.sstatus.SIE = cpu.sstatus.SPIE;
    cpu.sstatus.SPIE = 1;
    rtl_j(cpu.sepc);
  } else {
    assert(0);
  }
}

#define print_csrop(csrop) \
  if (id_src->type == OP_TYPE_IMM) \
    print_asm_template3(concat(csrop, i)); \
  else \
    print_asm_template3(csrop);

make_EHelper(csrrw) {
  rtl_mv(&s0, csr_rtl(decinfo.isa.instr.csr));
  rtl_mv(csr_rtl(decinfo.isa.instr.csr), &id_src->val);
  rtl_sr(id_dest->reg, &s0, 4);
  print_csrop(csrrw);
}

make_EHelper(csrrs) {
  rtl_mv(&s0, csr_rtl(decinfo.isa.instr.csr));
  rtl_or(csr_rtl(decinfo.isa.instr.csr), &s0, &id_src->val);
  rtl_sr(id_dest->reg, &s0, 4);
  print_csrop(csrrs);
}

make_EHelper(csrrc) {
  rtl_mv(&s0, csr_rtl(decinfo.isa.instr.csr));
  rtl_not(&s1, &id_src->val);
  rtl_and(csr_rtl(decinfo.isa.instr.csr), &s0, &s1);
  rtl_sr(id_dest->reg, &s0, 4);
  print_csrop(csrrc);
}