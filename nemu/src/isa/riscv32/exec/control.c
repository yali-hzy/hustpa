#include "cpu/exec.h"

make_EHelper(jal) {
  rtl_li(&ir, *pc);
  rtl_sr(id_dest->reg, &ir, 4);

  vaddr_t target = *pc - 4 + id_src->imm;
  rtl_j(target);

  print_asm_template2(jal);
}

make_EHelper(jalr) {
  rtl_li(&ir, *pc);
  rtl_sr(id_dest->reg, &ir, 4);

  vaddr_t target = (id_src->val + id_src2->imm) & ~1;
  rtl_j(target);

  print_asm_template2(jalr);
}

make_EHelper(branch) {
  uint32_t relop;
  switch (decinfo.isa.instr.funct3) {
    case 0x0: relop = RELOP_EQ; break;
    case 0x1: relop = RELOP_NE; break;
    case 0x4: relop = RELOP_LT; break;
    case 0x5: relop = RELOP_GE; break;
    case 0x6: relop = RELOP_LTU; break;
    case 0x7: relop = RELOP_GEU; break;
    default: assert(0);
  }
  rtl_jrelop(relop, &id_src->val, &id_src2->val, *pc - 4 + id_dest->imm);

  print_asm_template3(branch);
}