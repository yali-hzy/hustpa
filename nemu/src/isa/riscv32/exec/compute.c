#include "cpu/exec.h"

make_EHelper(lui) {
  rtl_sr(id_dest->reg, &id_src->val, 4);

  print_asm_template2(lui);
}

make_EHelper(auipc) {
  rtl_addi(&s0, &id_src->val, *pc - 4);
  rtl_sr(id_dest->reg, &s0, 4);

  print_asm_template2(auipc);
}

// concat(rtl_, rtlname) will fail, i don't know why, use rtl_ ## rtlname instead
#define compute_template3(opname, rtlname) \
  rtl_ ## rtlname(&s0, &id_src->val, &id_src2->val); \
  rtl_sr(id_dest->reg, &s0, 4); \
  if (id_src2->type == OP_TYPE_IMM) \
    print_asm_template3(concat(opname, i)); \
  else \
    print_asm_template3(opname);

#define relop_template3(opname, relop) \
  rtl_setrelop(relop, &s0, &id_src->val, &id_src2->val); \
  rtl_sr(id_dest->reg, &s0, 4); \
  if (id_src2->type == OP_TYPE_IMM) \
    print_asm_template3(concat(opname, i)); \
  else \
    print_asm_template3(opname);

make_EHelper(add) {
  if (id_src2->type == OP_TYPE_REG && decinfo.isa.instr.funct7 == 0x20) {
    rtl_sub(&s0, &id_src->val, &id_src2->val);
    print_asm_template3(sub);
  }
  else {
    rtl_add(&s0, &id_src->val, &id_src2->val);
    if (id_src2->type == OP_TYPE_IMM)
      print_asm_template3(addi);
    else
      print_asm_template3(add);
  }
  rtl_sr(id_dest->reg, &s0, 4);
}

make_EHelper(sll) {
  compute_template3(sll, shl);
}

make_EHelper(slt) {
  relop_template3(slt, RELOP_LT);
}

make_EHelper(sltu) {
  relop_template3(sltu, RELOP_LTU);
}

make_EHelper(xor) {
  compute_template3(xor, xor);
}

make_EHelper(sr) {
  if (decinfo.isa.instr.funct7 == 0) { // keep the {} format due to macro expansion
    compute_template3(srl, shr);
  }
  else if (decinfo.isa.instr.funct7 == 0x20) {
    compute_template3(sra, sar);
  }
  else
    assert(0);
}

make_EHelper(or) {
  compute_template3(or, or);
}

make_EHelper(and) {
  compute_template3(and, and);
}

#undef compute_template3