#include <am.h>
#include <riscv32.h>
#include <klib.h>
#include "../../nanos-lite/include/memory.h"

static _Context* (*user_handler)(_Event, _Context*) = NULL;

_Context* __am_irq_handle(_Context *c) {
  _Context *next = c;
  if (user_handler) {
    _Event ev = {0};
    switch (c->cause) {
      case 8:
        if (c->GPR1 == (uintptr_t)-1) { // a7 == -1
          ev.event = _EVENT_YIELD;
        } else {
          ev.event = _EVENT_SYSCALL;
        }
        c->epc += 4;
        break;
      default: ev.event = _EVENT_ERROR; break;
    }

    next = user_handler(ev, c);
    printf("irq handle called! event = %d, next = %p\n", ev.event, next);
    if (next == NULL) {
      next = c;
    }
  }

  return next;
}

extern void __am_asm_trap(void);

int _cte_init(_Context*(*handler)(_Event, _Context*)) {
  // initialize exception entry
  asm volatile("csrw stvec, %0" : : "r"(__am_asm_trap));

  // register event handler
  user_handler = handler;

  return 0;
}

_Context *_kcontext(_Area stack, void (*entry)(void *), void *arg) {
  _Context *ctx = (_Context *)(PGROUNDDOWN((uintptr_t)(stack.end) - sizeof(_Context)));
  ctx->epc = (uintptr_t)entry;
  ctx->gpr[10] = (uintptr_t)arg;
  return ctx;
}

void _yield() {
  asm volatile("li a7, -1; ecall");
}

int _intr_read() {
  return 0;
}

void _intr_write(int enable) {
}
