#include <string.h>
#include "sm_mod_support.h"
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

/* Per-area bounced light, ordered by the room's area index. */
static const unsigned sky[] = {
  0x386adb, /* Crateria */
  0x38ba76, /* Brinstar */
  0xf05821, /* Norfair */
  0x7853bf, /* Wrecked Ship */
  0x179dda, /* Maridia */
  0xb53162, /* Tourian */
  0x628eaf, /* Ceres */
};
static int mood;

/* Midtones receive the strongest color. Black and white stay fixed. */
static unsigned Shade(unsigned c, unsigned tint, unsigned bounce,
                      unsigned depth, unsigned strength) {
  int delta = (int)tint + (int)bounce - (int)depth;
  int change = delta * (int)strength * (int)(c * (255 - c));
  int value = (int)c + change / 65536;
  return value > 255 ? 255 : (unsigned)value;
}

static void Ambient(uint32_t *pixels, int stride, int width, int height,
                    const uint8_t *ram, int camera_y) {
  unsigned area = ram[0x079f];
  unsigned color = area < sizeof(sky) / sizeof(*sky) ? sky[area] : 0x667799;
  unsigned fx = Word(ram, 0x196e);
  int surface = (int16_t)Word(ram, fx == 6 ? 0x195e : 0x1962);
  bool liquid = surface >= 0 && (fx == 2 || fx == 4 || fx == 6);
  unsigned reflection = fx == 6 ? 0x145478 : fx == 4 ? 0xc69b20 : 0xff5214;
  for (int y = 32; y < height; ++y) {
    int distance = camera_y + y - surface;
    if (distance < 0) distance = -distance;
    int falloff = liquid && distance < 80 ? 80 - distance : 0;
    unsigned glow = falloff * falloff / 50;
    unsigned depth = 50 + 34 * (y - 32) / (height - 32);
    unsigned r = (color >> 16) / 3, g = ((color >> 8) & 255) / 3, b = (color & 255) / 3;
    unsigned red = (reflection >> 16) * glow / 256;
    unsigned green = ((reflection >> 8) & 255) * glow / 256;
    unsigned blue = (reflection & 255) * glow / 256;
    for (int x = 0; x < width; ++x) {
      uint32_t p = pixels[y * stride + x];
      pixels[y * stride + x] = (p & 0xff000000u) |
          (Shade((p >> 16) & 255, r, red, depth, mood) << 16) |
          (Shade((p >> 8) & 255, g, green, depth, mood) << 8) |
          Shade(p & 255, b, blue, depth, mood);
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
  if (mood && !(Word(ram, 0x0592) & 0x8000))
    Ambient(pixels, stride, width, height, ram, camera_y);
  Light(pixels, stride, width, height, stage_x + x, y, 68 + mood * 12, 0x362310);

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
  SmModValue value;
  const char *mode = SmModOption(&value, "super-metroid.map-hud", "dynamic-lighting",
                                 "ambient", "atmospheric");
  mood = !strcmp(mode, "classic") ? 0 : !strcmp(mode, "deep") ? 2 : 1;
  SmModOverlayRegisterPriority(DrawLighting, -100);
}

SNES_MOD_CONSTRUCTOR(sm_register_lighting_plugin) {
  snes_mod_register_presentation_plugin("super-metroid.map-hud.dynamic-lighting",
                                        ActivateLighting);
}
