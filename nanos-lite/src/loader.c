#include "proc.h"
#include <elf.h>
#include "fs.h"

#ifdef __ISA_AM_NATIVE__
# define Elf_Ehdr Elf64_Ehdr
# define Elf_Phdr Elf64_Phdr
#else
# define Elf_Ehdr Elf32_Ehdr
# define Elf_Phdr Elf32_Phdr
#endif

static uintptr_t loader(PCB *pcb, const char *filename) {
  _protect(&pcb->as);
  Elf_Ehdr ehdr;
  int fd = fs_open(filename, 0, 0);
  fs_read(fd, &ehdr, sizeof(ehdr));
  uint64_t phoff = ehdr.e_phoff;
  uint16_t phnum = ehdr.e_phnum;
  uint16_t phentsize = ehdr.e_phentsize;
  for (int i = 0; i < phnum; i++) {
    Elf_Phdr phdr;
    fs_lseek(fd, phoff + i * phentsize, SEEK_SET);
    fs_read(fd, &phdr, sizeof(phdr));
    if (phdr.p_type == PT_LOAD) {
      fs_lseek(fd, phdr.p_offset, SEEK_SET);
      long phend = phdr.p_vaddr + phdr.p_memsz;
      long file_end = phdr.p_vaddr + phdr.p_filesz;
      for (long va = PGROUNDDOWN(phdr.p_vaddr); va < phend; va += PGSIZE) {
        void *page = new_page(1);
        _map(&pcb->as, (void *)va, (void *)page, 
             _PROT_READ | _PROT_WRITE | _PROT_EXEC);
        void *pa = page;
        int start = va < phdr.p_vaddr ? phdr.p_vaddr - va : 0;
        int map_end = PGSIZE;
        int read_end = PGSIZE;
        if (va + PGSIZE > phend)
          map_end = phend - va;
        if (va > file_end)
          read_end = start;
        else if (va + PGSIZE > file_end)
          read_end = file_end - va;
        int len = read_end - start;
        fs_read(fd, pa + start, len);
        if (map_end > read_end)
          memset(pa + read_end, 0, map_end - read_end);
      }
      if ((phdr.p_flags & PF_W) && pcb->max_brk < phend)
        pcb->max_brk = phend;
    }
  }
  fs_close(fd);
  return ehdr.e_entry;
}

void naive_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);
  Log("Jump to entry = %x", entry);
  ((void(*)())entry) ();
}

void context_kload(PCB *pcb, void *entry) {
  _Area stack;
  stack.start = pcb->stack;
  stack.end = stack.start + sizeof(pcb->stack);

  set2kpdirs(&pcb->as);

  pcb->cp = _kcontext(stack, entry, NULL);
  pcb->cp->as = &pcb->as;
}

void context_uload(PCB *pcb, const char *filename) {
  uintptr_t entry = loader(pcb, filename);

  _Area stack;
  stack.start = pcb->stack;
  stack.end = stack.start + sizeof(pcb->stack);

  pcb->cp = _ucontext(&pcb->as, stack, stack, (void *)entry, NULL);
  printf("context_uload: entry = %p\n", (void *)entry);
}
