#include <assert.h>
#include <string.h>
#include "../src/mods/sm_lighting_plugin.c"

static uint8_t live[0x20000], shown[0x20000];
static uint32_t frame[224][352];
static bool use_shown, mask, fixture, sprite;
void SmRendererRequireLightingMask(bool enabled) { mask = enabled; }
bool SmRendererSightOccluded(int x, int y) {
  return mask && fixture && ((x >= 86 && x <= 100 && y >= 94 && y <= 122) ||
      (sprite && x >= 220 && x < 228 && y >= 80 && y < 88));
}
int snes_mod_register_reset_callback(SNESModActivationCallback cb) { (void)cb; return 1; }
static const char *mode = "classic";
const char *SmModOption(SmModValue *out, const char *package, const char *feature,
                        const char *option, const char *fallback) {
  (void)out; (void)package; (void)feature; (void)option;
  return mode ? mode : fallback;
}
static SmModOverlayDraw draw;

bool SmDisplay_GetPlayer(SmPlayerView *out) {
  if (!use_shown) return false;
  *out = (SmPlayerView){.ram = shown, .x = 50, .y = 110, .camera_x = 20};
  return true;
}
bool SmModOverlayRegisterPriority(SmModOverlayDraw callback, int priority) {
  assert(priority < 0);
  draw = callback;
  return true;
}
int snes_mod_register_presentation_plugin(const char *id, SNESModActivationCallback cb) {
  assert(!strcmp(id, "super-metroid.map-hud.dynamic-lighting"));
  cb();
  return 1;
}
static void Render(void) {
  memset(frame, 64, sizeof(frame));
  frame[110][94] = 0xff000000;
  if (fixture) {
    for (int y = 80; y < 88; ++y)
      for (int x = 220; x < 228; ++x) frame[y][x] = 0x40ff6010;
    frame[99][96] = frame[99][97] = 0x4018d050;
  }
  draw(&frame[0][0], 352, 342, 224, 43, live);
}
int main(void) {
  const uint32_t base = 0x40404040;
  ActivateLighting();
  Render();
  assert(frame[100][43] == base);
  live[0x998] = 8;
  live[0xaf6] = 10;
  live[0xafa] = 40;
  Render();
  assert(frame[31][53] == base && frame[40][53] > base);
  assert(frame[40][53] > frame[40][85] && frame[40][121] == base);
  use_shown = true;
  shown[0x998] = 8;
  shown[0xc04] = 1;
  shown[0xc18] = 2;
  shown[0xb64] = 220;
  shown[0xb78] = 170;
  Render();
  assert(frame[40][53] == base && frame[110][93] > base);
  assert(frame[110][94] == 0xff000000);
  uint32_t ice = frame[170][243];
  assert((ice & 255) > ((ice >> 16) & 255) && (ice >> 24) == 64);
  shown[0xb64] = 62;
  shown[0xb65] = 1;
  shown[0xb78] = 223;
  Render();
  assert(frame[170][243] == base && frame[223][341] > base);
  assert(frame[223][342] == base);
  mode = NULL;
  ActivateLighting();
  Render();
  uint32_t cool = frame[180][5];
  assert((cool & 255) > ((cool >> 16) & 255));
  assert(frame[31][5] == base && frame[180][342] == base);
  assert(frame[110][94] == 0xff000000 && (cool >> 24) == 64);
  mode = "deep";
  ActivateLighting();
  Render();
  assert(frame[180][5] < cool);
  shown[0x79f] = 2;
  Render();
  uint32_t warm = frame[180][5];
  assert((warm & 255) < ((warm >> 16) & 255));
  shown[0x196e] = 2;
  shown[0x1962] = 180;
  Render();
  assert(frame[180][5] > warm);
  shown[0x1962] = 80;
  Render();
  assert(frame[180][5] == warm);
  shown[0x196e] = 6;
  shown[0x195e] = 180;
  Render();
  assert((frame[180][5] & 255) > (warm & 255));
  shown[0x593] = 128;
  Render();
  assert(frame[180][5] == base);
  shown[0x593] = shown[0x196e] = shown[0xc04] = 0;
  shown[0xb00] = 16;
  fixture = true;
  Render();
  uint32_t lit = frame[84][232], visor = frame[99][96];
  assert(((visor >> 8) & 255) > 208);
  assert(frame[118][93] < 0x40504040);
  sprite = true;
  shown[0xa1f] = 4;
  Render();
  assert(((lit >> 16) & 255) > ((frame[84][232] >> 16) & 255) + 8);
  assert(((frame[99][96] >> 8) & 255) < 220);
  assert(frame[84][222] == 0x40ff6010);
  static uint32_t wide[SM_HEIGHT][SM_MAX_WIDTH];
  memset(wide, 255, sizeof(wide));
  draw(&wide[0][0], SM_MAX_WIDTH, SM_MAX_WIDTH, SM_HEIGHT, 214, live);
  assert(wide[223][SM_MAX_WIDTH - 1] == 0xffffffffu);
  ResetLighting();
  assert(!mask);
  return 0;
}
