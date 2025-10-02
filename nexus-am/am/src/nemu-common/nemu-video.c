#include <am.h>
#include <amdev.h>
#include <nemu.h>
#include <klib.h>

size_t __am_video_read(uintptr_t reg, void *buf, size_t size) {
  switch (reg) {
    case _DEVREG_VIDEO_INFO: {
      _DEV_VIDEO_INFO_t *info = (_DEV_VIDEO_INFO_t *)buf;
      uint32_t data = inl(SCREEN_ADDR);
      info->width = data >> 16;
      info->height = data & 0xffff;
      return sizeof(_DEV_VIDEO_INFO_t);
    }
  }
  return 0;
}

size_t __am_video_write(uintptr_t reg, void *buf, size_t size) {
  switch (reg) {
    case _DEVREG_VIDEO_FBCTL: {
      _DEV_VIDEO_FBCTL_t *ctl = (_DEV_VIDEO_FBCTL_t *)buf;
      if (ctl->pixels) {
        uint32_t *pixels = ctl->pixels;
        int W = screen_width();
        int H = screen_height();
        assert(ctl->x >= 0 && ctl->w > 0 && ctl->x + ctl->w <= W);
        assert(ctl->y >= 0 && ctl->h > 0 && ctl->y + ctl->h <= H);
        for (int i = 0; i < ctl->h; i ++) {
          uintptr_t addr = FB_ADDR + 4 * ((ctl->y + i) * W + ctl->x);
          memcpy((void *)addr, &pixels[i * ctl->w], ctl->w * 4);
        }
      }
      if (ctl->sync) {
        outl(SYNC_ADDR, 0);
      }
      return size;
    }
  }
  return 0;
}

void __am_vga_init() {
  int i;
  int size = screen_width() * screen_height();
  uint32_t *fb = (uint32_t *)(uintptr_t)FB_ADDR;
  for (i = 0; i < size; i ++) fb[i] = i;
  draw_sync();
}
