#include "common.h"
#include "syscall.h"
#include "fs.h"
#include "proc.h"

int sys_open(const char *pathname, int flags, int mode) {
  return fs_open(pathname, flags, mode);
}

int sys_read(int fd, void *buf, size_t count) {
  return fs_read(fd, buf, count);
}

int sys_write(int fd, const void *buf, size_t count) {
  return fs_write(fd, buf, count);
}

int sys_lseek(int fd, size_t offset, int whence) {
  return fs_lseek(fd, offset, whence);
}

int sys_close(int fd) {
  return fs_close(fd);
}

int sys_brk(void *addr) {
  printf("sys_brk: addr = %p, current->max_brk = %p\n", addr, (void *)current->max_brk);
  if (PGROUNDDOWN((uintptr_t)addr) > PGROUNDDOWN(current->max_brk)) {
    size_t size = PGROUNDUP((uintptr_t)addr) - PGROUNDUP(current->max_brk);
    size_t npages = size / PGSIZE;
    for (size_t i = 0; i < npages; i ++) {
      void *page = new_page(1);
      _map(&current->as, (void *)(PGROUNDUP(current->max_brk) + i * PGSIZE), page,
           _PROT_READ | _PROT_WRITE | _PROT_EXEC);
    }
  }
  if ((uintptr_t)addr > current->max_brk)
    current->max_brk = addr;
  return 0;
}

int sys_execve(const char *fname, char * const argv[], char *const envp[]) {
  naive_uload(current, fname);
  return -1;
}

_Context* do_syscall(_Context *c) {
  uintptr_t a[4];
  a[0] = c->GPR1;
  a[1] = c->GPR2;
  a[2] = c->GPR3;
  a[3] = c->GPR4;

  switch (a[0]) {
    case SYS_yield:
      _yield();
      c->GPRx = 0;
      break;
    case SYS_exit:
      _halt(a[1]);
      sys_execve("/bin/init", NULL, NULL);
      break;
    case SYS_open:
      c->GPRx = sys_open((const char *)a[1], a[2], a[3]);
      break;
    case SYS_read:
      c->GPRx = sys_read(a[1], (void *)a[2], a[3]);
      break;
    case SYS_write:
      c->GPRx = sys_write(a[1], (const void *)a[2], a[3]);
      break;
    case SYS_lseek:
      c->GPRx = sys_lseek(a[1], a[2], a[3]);
      break;
    case SYS_close:
      c->GPRx = sys_close(a[1]);
      break;
    case SYS_brk:
      c->GPRx = sys_brk((void *)a[1]);
      break;
    case SYS_execve:
      c->GPRx = sys_execve((const char *)a[1], (char * const *)a[2], (char * const *)a[3]);
      break;
    default: panic("Unhandled syscall ID = %d", a[0]);
  }

  return c;
}
