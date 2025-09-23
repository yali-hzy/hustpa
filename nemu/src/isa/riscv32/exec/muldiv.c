#include "cpu/exec.h"

make_EHelper(mul) {
  compute_template3(mul, mul_lo);
}

make_EHelper(mulh) {
  compute_template3(mulh, imul_hi);
}

make_EHelper(mulhsu) {
    TODO();
//   compute_template3(mulhsu, imul_hi);
}

make_EHelper(mulhu) {
  compute_template3(mulhu, mul_hi);
}

make_EHelper(div) {
    compute_template3(div, idiv_q);
}

make_EHelper(divu) {
  compute_template3(divu, div_q);
}

make_EHelper(rem) {
    compute_template3(rem, idiv_r);
}

make_EHelper(remu) {
  compute_template3(remu, div_r);
}