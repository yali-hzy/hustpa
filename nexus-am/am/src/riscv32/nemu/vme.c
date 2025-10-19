#include <am.h>
#include <riscv32.h>
#include <nemu.h>
#include "../../nanos-lite/include/memory.h"

#define PG_ALIGN __attribute((aligned(PGSIZE)))

static PDE kpdirs[NR_PDE] PG_ALIGN = {};
static PTE kptabs[(PMEM_SIZE + MMIO_SIZE) / PGSIZE] PG_ALIGN = {};
static void* (*pgalloc_usr)(size_t) = NULL;
static void (*pgfree_usr)(void*) = NULL;
static int vme_enable = 0;

static _Area segments[] = {      // Kernel memory mappings
  {.start = (void*)0x80000000u, .end = (void*)(0x80000000u + PMEM_SIZE)},
  {.start = (void*)MMIO_BASE,   .end = (void*)(MMIO_BASE + MMIO_SIZE)}
};

#define NR_KSEG_MAP (sizeof(segments) / sizeof(segments[0]))

static inline void set_satp(void *pdir) {
  asm volatile("csrw satp, %0" : : "r"(0x80000000 | ((uintptr_t)pdir >> 12)));
}

int _vme_init(void* (*pgalloc_f)(size_t), void (*pgfree_f)(void*)) {
  pgalloc_usr = pgalloc_f;
  pgfree_usr = pgfree_f;

  // make all PDEs invalid
  int i;
  for (i = 0; i < NR_PDE; i ++) {
    kpdirs[i] = 0;
  }

  PTE *ptab = kptabs;
  for (i = 0; i < NR_KSEG_MAP; i ++) {
    uint32_t pdir_idx = (uintptr_t)segments[i].start / (PGSIZE * NR_PTE);
    uint32_t pdir_idx_end = (uintptr_t)segments[i].end / (PGSIZE * NR_PTE);
    for (; pdir_idx < pdir_idx_end; pdir_idx ++) {
      // fill PDE
      kpdirs[pdir_idx] = ((uintptr_t)ptab >> PGSHFT << 10) | PTE_V;

      // fill PTE
      PTE pte = (PGADDR(pdir_idx, 0, 0) >> PGSHFT << 10) | PTE_V | PTE_R | PTE_W | PTE_X;
      PTE pte_end = (PGADDR(pdir_idx + 1, 0, 0) >> PGSHFT << 10) | PTE_V | PTE_R | PTE_W | PTE_X;
      for (; pte < pte_end; pte += (1 << 10)) {
        *ptab = pte;
        ptab ++;
      }
    }
  }

  set_satp(kpdirs);
  vme_enable = 1;

  return 0;
}

int _protect(_AddressSpace *as) {
  PDE *updir = (PDE*)(pgalloc_usr(1));
  as->ptr = updir;
  // map kernel space
  for (int i = 0; i < NR_PDE; i ++) {
    updir[i] = kpdirs[i];
  }

  return 0;
}

void _unprotect(_AddressSpace *as) {
}

static _AddressSpace *cur_as = NULL;
void __am_get_cur_as(_Context *c) {
  c->as = cur_as;
}

void __am_switch(_Context *c) {
  if (vme_enable) {
    assert(c->as != NULL);
    assert(c->as->ptr != NULL);
    set_satp(c->as->ptr);
    cur_as = c->as;
  }
}

int _map(_AddressSpace *as, void *va, void *pa, int prot) {
  PDE *updir = (PDE*)as->ptr;
  printf("_map: va = %p, pa = %p, prot = %d\n", va, pa, prot);
  printf("    updir = %p\n", updir);
  uint32_t pdir_idx = PDX(va);
  uint32_t ptab_idx = PTX(va);

  PTE *ptab;
  if (updir[pdir_idx] & PTE_V)
    ptab = (PTE*)((updir[pdir_idx] >> 10) << PGSHFT);
  else {
    printf("    allocate new page table for pdir_idx = %d\n", pdir_idx);
    ptab = (PTE*)(pgalloc_usr(1));
    for (int i = 0; i < NR_PTE; i ++)
      ptab[i] = 0;
    updir[pdir_idx] = ((uintptr_t)ptab >> PGSHFT << 10) | PTE_V;
  }

  int pte_flags = PTE_V;
  if (prot & _PROT_READ)  pte_flags |= PTE_R;
  if (prot & _PROT_WRITE) pte_flags |= PTE_W;
  if (prot & _PROT_EXEC)  pte_flags |= PTE_X;

  printf("    ptab = %p, ptab_idx = %d\n", ptab, ptab_idx);
  printf("    existing pte = %x, va_start = %p\n", ptab[ptab_idx], PGADDR(pdir_idx, ptab_idx, 0));
  assert(!(ptab[ptab_idx] & PTE_V));

  ptab[ptab_idx] = (((uintptr_t)pa) >> PGSHFT << 10) | pte_flags;

  return 0;
}

_Context *_ucontext(_AddressSpace *as, _Area ustack, _Area kstack, void *entry, void *args) {
  _Context *context = (_Context *)(PGROUNDDOWN((uintptr_t)(ustack.end) - sizeof(_Context)));
  context->epc = (uintptr_t)entry;
  context->gpr[10] = 0; // a0
  context->gpr[11] = (uintptr_t)args; // a1
  context->gpr[12] = 0; // a2
  context->as = as;
  context->status = 1 << 5; // SPIE
  return context;
}

void set2kpdirs(_AddressSpace *as) {
  as->ptr = kpdirs;
}
