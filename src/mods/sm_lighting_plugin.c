#include "mod_runtime.h"
#include "sm_mod_overlay.h"
#include "sm_display.h"
#include "sm_renderer.h"

static int Word(const uint8_t *ram, int addr) {
  return ram[addr] | (ram[addr + 1] << 8);
}

/* Screen blend weighted by surface brightness. Preserve black during fades. */
static unsigned Lit(unsigned channel, unsigned tint, unsigned weight) {
  return channel + (((255u - channel) * tint * weight) >> 16);
}

static void Light(uint32_t *pixels, int stride, int width, int height,
                  int cx, int cy, int radius, unsigned tint) {
  int rr = radius * radius;
  int left = cx > radius ? cx - radius : 0;
  int top = cy - radius > 32 ? cy - radius : 32;
  for (int y = top; y < height && y < cy + radius; ++y) {
    int row = rr - (y - cy) * (y - cy);
    for (int x = left; x < width && x < cx + radius; ++x) {
      int d = row - (x - cx) * (x - cx);
      if (d <= 0) continue;
      unsigned f = 256 * d / rr;
      uint32_t p = pixels[y * stride + x];
      unsigned r = (p >> 16) & 255, g = (p >> 8) & 255, b = p & 255;
      unsigned surface = r + 2 * g + b;
      unsigned w = (f * f * (surface < 256 ? surface : 256)) >> 16;
      pixels[y * stride + x] = (p & 0xff000000u) |
          (Lit(r, tint >> 16, w) << 16) |
          (Lit(g, (tint >> 8) & 255, w) << 8) | Lit(b, tint & 255, w);
    }
  }
}

static void DrawLighting(uint32_t *pixels, int stride, int width, int height,
                         int stage_x, const uint8_t *ram) {
  SmPlayerView player;
  bool shown = SmDisplay_GetPlayer(&player);
  if (shown) ram = player.ram;
  if (Word(ram, 0x0998) != 8) return;
  int camera_x = shown ? player.camera_x : Word(ram, 0x0911);
  int camera_y = shown ? player.camera_y : Word(ram, 0x0915);
  int x = shown ? player.x : (int16_t)(Word(ram, 0x0af6) - camera_x);
  int y = shown ? player.y : (int16_t)(Word(ram, 0x0afa) - camera_y);
  Light(pixels, stride, width, height, stage_x + x, y, 68, 0x362310);

  /* Ten player projectile slots, with parallel 16-bit position/type arrays.
   * A basic beam has type zero, so use its damage field to detect activity. */
  for (int i = 0; i < 20; i += 2) {
    if (!Word(ram, 0x0c04 + i)) continue;
    int type = Word(ram, 0x0c18 + i);
    int px = (int16_t)(Word(ram, 0x0b64 + i) - camera_x);
    int py = (int16_t)(Word(ram, 0x0b78 + i) - camera_y);
    unsigned tint = (type & 0xf00) ? 0x9a4015 : (type & 2) ? 0x246a98 :
                    (type & 8) ? 0x26954a : (type & 1) ? 0x833e91 : 0x906729;
    Light(pixels, stride, width, height, stage_x + px, py,
          (type & 0x10) ? 54 : 34, tint);
  }
}

static void ActivateLighting(void) {
  SmModOverlayRegisterPriority(DrawLighting, -100);
}

SNES_MOD_CONSTRUCTOR(sm_register_lighting_plugin) {
  snes_mod_register_presentation_plugin("super-metroid.map-hud.dynamic-lighting",
                                        ActivateLighting);
}
