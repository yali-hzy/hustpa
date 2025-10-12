#include "fs.h"

typedef size_t (*ReadFn) (void *buf, size_t offset, size_t len);
typedef size_t (*WriteFn) (const void *buf, size_t offset, size_t len);

typedef struct {
  char *name;
  size_t size;
  size_t disk_offset;
  size_t open_offset;
  ReadFn read;
  WriteFn write;
} Finfo;

enum {FD_STDIN, FD_STDOUT, FD_STDERR, FD_FB};

size_t invalid_read(void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

size_t invalid_write(const void *buf, size_t offset, size_t len) {
  panic("should not reach here");
  return 0;
}

/* This is the information about all files in disk. */
static Finfo file_table[] __attribute__((used)) = {
  {"stdin", 0, 0, 0, invalid_read, invalid_write},
  {"stdout", 0, 0, 0, invalid_read, serial_write},
  {"stderr", 0, 0, 0, invalid_read, serial_write},
  {"/dev/events", 0, 0, 0, events_read, invalid_write},
#include "files.h"
};

#define NR_FILES (sizeof(file_table) / sizeof(file_table[0]))

void init_fs() {
  // TODO: initialize the size of /dev/fb
}

int fs_open(const char *pathname, int flags, int mode) {
  for (int i = 0; i < NR_FILES; i ++)
    if (strcmp(pathname, file_table[i].name) == 0) {
      file_table[i].open_offset = 0;
      return i;
    }
  assert(0);
  return -1;
}

size_t fs_read(int fd, void *buf, size_t len) {
  if (fd < 0 || fd >= NR_FILES)
    return -1;
  if (file_table[fd].open_offset >= file_table[fd].size && (file_table[fd].name[0] == '/' &&
      strcmp(file_table[fd].name, "/dev/events") != 0))
    return 0;
  int ret = 0;
  if (file_table[fd].read)
    ret = file_table[fd].read(buf, file_table[fd].open_offset, len);
  else {
    int offset = file_table[fd].disk_offset + file_table[fd].open_offset;
    int read_len = len;
    if (file_table[fd].open_offset + len > file_table[fd].size)
      read_len = file_table[fd].size - file_table[fd].open_offset;
    ret = ramdisk_read(buf, offset, read_len);
    file_table[fd].open_offset += ret;
  } // no need to support vga
  return ret;
}

size_t fs_write(int fd, const void *buf, size_t len) {
  if (fd < 0 || fd >= NR_FILES)
    return -1;
  int ret = 0;
  if (file_table[fd].write)
    ret = file_table[fd].write(buf, file_table[fd].open_offset, len);
  else {
    int offset = file_table[fd].disk_offset + file_table[fd].open_offset;
    int write_len = len;
    if (file_table[fd].open_offset + len > file_table[fd].size)
      write_len = file_table[fd].size - file_table[fd].open_offset;
    ret = ramdisk_write(buf, offset, write_len);
    file_table[fd].open_offset += ret;
  }
  return ret;
}

size_t fs_lseek(int fd, size_t offset, int whence) {
  if (fd < 0 || fd >= NR_FILES)
    return -1;
  int new_offset;
  switch (whence) {
  case SEEK_SET:
    new_offset = offset;
    break;
  case SEEK_CUR:
    new_offset = file_table[fd].open_offset + offset;
    break;
  case SEEK_END:
    new_offset = file_table[fd].size + offset;
    break;
  default:
    return -1;
  }
  if (new_offset < 0 || new_offset > file_table[fd].size)
    return -1;
  return file_table[fd].open_offset = new_offset;
}

int fs_close(int fd) {
  if (fd < 0 || fd >= NR_FILES)
    return -1;
  return 0;
}