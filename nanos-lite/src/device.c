#include "common.h"
#include <amdev.h>
#include "fs.h"
#include "proc.h"

size_t serial_write(const void *buf, size_t offset, size_t len) {
  for (size_t i = 0; i < len; i ++) {
    _putc(((char *)buf)[i]);
  }
  return len;
}

#define NAME(key) \
  [_KEY_##key] = #key,

static const char *keyname[256] __attribute__((used)) = {
  [_KEY_NONE] = "NONE",
  _KEYS(NAME)
};

#define KEYDOWN_MASK 0x8000

size_t events_read(void *buf, size_t offset, size_t len) {
  int key = read_key();
  if (key == _KEY_NONE) {
    int t = uptime();
    return snprintf(buf, len, "t %d\n", t);
  } else {
    if (key & KEYDOWN_MASK) {
      key &= ~KEYDOWN_MASK;
      if (key >= _KEY_F1 && key <= _KEY_F3)
        switch_fg_pcb(key - _KEY_F1 + 1);
      return snprintf(buf, len, "kd %s %d\n", keyname[key], key);
    } else {
      return snprintf(buf, len, "ku %s %d\n", keyname[key], key);
    }
  }
}

static char dispinfo[128] __attribute__((used)) = {};

size_t dispinfo_read(void *buf, size_t offset, size_t len) {
  return snprintf(buf, len, "%s", dispinfo + offset);
}

size_t fb_write(const void *buf, size_t offset, size_t len) {
  int W = screen_width();
  int H = screen_height();
  int x = (offset / sizeof(uint32_t)) % W;
  int y = (offset / sizeof(uint32_t)) / W;
  int w = len / sizeof(uint32_t);
  assert(offset + len <= W * H * sizeof(uint32_t));
  if (x + w <= W)
    draw_rect((uint32_t *)buf, x, y, w, 1);
  else {
    int w1 = W - x;
    int w2 = w - w1;
    draw_rect((uint32_t *)buf, x, y, w1, 1);
    if (w2 <= W)
      draw_rect((uint32_t *)buf + w1, 0, y + 1, w2, 1);
    else {
      int h = w2 / W;
      draw_rect((uint32_t *)buf + w1, 0, y + 1, W, h);
      int w3 = w2 - h * W;
      if (w3 > 0)
        draw_rect((uint32_t *)buf + w1 + h * W, 0, y + 1 + h, w3, 1);
    }
  }
  return len;
}

size_t fbsync_write(const void *buf, size_t offset, size_t len) {
  draw_sync();
  return 0;
}

void init_device() {
  Log("Initializing devices...");
  _ioe_init();

  // TODO: print the string to array `dispinfo` with the format
  // described in the Navy-apps convention
  snprintf(dispinfo, sizeof(dispinfo), "WIDTH:%d\nHEIGHT:%d\n", 
           screen_width(), screen_height());
}
