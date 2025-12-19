#include "proc.h"

#define MAX_NR_PROC 4

static PCB pcb[MAX_NR_PROC] __attribute__((used)) = {};
static PCB pcb_boot = {};
PCB *current = NULL;
static PCB *fg_pcb = NULL;

void switch_boot_pcb() { current = &pcb_boot; }

void switch_fg_pcb(int idx) {
  assert(idx >= 1 && idx < MAX_NR_PROC);
  fg_pcb = &pcb[idx];
}

void hello_fun(void *arg) {
  int j = 1;
  while (1) {
    Log("Hello World from Nanos-lite for the %dth time!", j);
    j++;
    _yield();
  }
}

void init_proc() {
  context_kload(&pcb[0], (void *)hello_fun);
  // context_uload(&pcb[0], "/bin/hello");
  switch_boot_pcb();
  context_uload(&pcb[1], "/bin/init");
  context_uload(&pcb[2], "/bin/init");
  context_uload(&pcb[3], "/bin/init");
  fg_pcb = &pcb[1];
}

_Context *schedule(_Context *prev) {
  static unsigned int times = 0;
  current->cp = prev;
  if (times % 100 == 0)
    current = &pcb[0];
  else
    current = fg_pcb;
  times++;
  return current->cp;
}
