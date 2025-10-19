#include "memory.h"
#include "proc.h"

static void *pf = NULL;

void* new_page(size_t nr_page) {
  void *p = pf;
  pf += PGSIZE * nr_page;
  assert(pf < (void *)_heap.end);
  return p;
}

void free_page(void *p) {
  panic("not implement yet");
}

/* The brk() system call handler. */
int mm_brk(uintptr_t brk, intptr_t increment) {
  uintptr_t addr = brk + increment;
  if (PGROUNDUP(addr) > PGROUNDUP(brk)) {
    size_t size = PGROUNDUP(addr) - PGROUNDUP(brk);
    size_t npages = size / PGSIZE;
    for (size_t i = 0; i < npages; i ++) {
      void *page = new_page(1);
      _map(&current->as, (void *)(PGROUNDUP(brk) + i * PGSIZE), page,
           _PROT_READ | _PROT_WRITE | _PROT_EXEC);
    }
  }
  current->max_brk = addr;
  // if (addr % PGSIZE == 0)
  //   _halt(0);
  return 0;
}

void init_mm() {
  pf = (void *)PGROUNDUP((uintptr_t)_heap.start);
  Log("free physical pages starting from %p", pf);

  _vme_init(new_page, free_page);
}
