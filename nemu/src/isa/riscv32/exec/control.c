#include "cpu/exec.h"

make_EHelper(jal) {
  rtl_li(&ir, *pc);
  rtl_sr(id_dest->reg, &ir, 4);

  decinfo.jmp_pc = *pc - 4 + id_src->simm;
  rtl_j(decinfo.jmp_pc);

  print_asm_template2(jal);
}

make_EHelper(jalr) {
  rtl_li(&ir, *pc);
  rtl_sr(id_dest->reg, &ir, 4);

  decinfo.jmp_pc = (id_src->val + id_src2->simm) & ~1;
  rtl_j(decinfo.jmp_pc);

  print_asm_template2(jalr);

  difftest_skip_dut(1, 2);
}

make_EHelper(branch) {
  uint32_t relop;
  switch (decinfo.isa.instr.funct3) {
    case 0x0: relop = RELOP_EQ; print_asm_template3(beq); break;
    case 0x1: relop = RELOP_NE; print_asm_template3(bne); break;
    case 0x4: relop = RELOP_LT; print_asm_template3(blt); break;
    case 0x5: relop = RELOP_GE; print_asm_template3(bge); break;
    case 0x6: relop = RELOP_LTU; print_asm_template3(bltu); break;
    case 0x7: relop = RELOP_GEU; print_asm_template3(bgeu); break;
    default: assert(0);
  }
  decinfo.jmp_pc = *pc - 4 + id_dest->simm;
  rtl_jrelop(relop, &id_src->val, &id_src2->val, decinfo.jmp_pc);
}