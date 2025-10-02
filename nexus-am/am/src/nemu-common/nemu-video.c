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
        for (int i = 0; i < ctl->w; i ++)
          for (int j = 0; j < ctl->h; j ++) {
            uintptr_t addr = FB_ADDR + 4 * ((ctl->x + i) * screen_width() + (ctl->y + j));
            printf("x = %d, y = %d, w = %d, h = %d, i = %d, j = %d, addr = %lx, pixel = %x\n",
                ctl->x, ctl->y, ctl->w, ctl->h, i, j, addr, ctl->pixels[j * ctl->w + i]);
            outl(addr, ctl->pixels[j * ctl->w + i]);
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
