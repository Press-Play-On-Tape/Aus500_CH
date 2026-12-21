#pragma once
// Host stand-ins for the parts of CHGame and CHGfx Aus 500 uses: enough to
// run it on a Mac and see its frames (run.sh).
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define A_BUTTON      (1u << 0)
#define B_BUTTON      (1u << 1)
#define UP_BUTTON     (1u << 2)
#define DOWN_BUTTON   (1u << 3)
#define LEFT_BUTTON   (1u << 4)
#define RIGHT_BUTTON  (1u << 5)
#define START_BUTTON  (1u << 6)
#define SELECT_BUTTON (1u << 7)

struct HostChGame {
    uint32_t frameCount = 0;
    uint8_t now = 0, before = 0;
    uint8_t buttons() const { return now; }
    uint8_t justPressedMask() const { return (uint8_t)(now & ~before); }
};
extern HostChGame chgame;
uint32_t micros();

#define GFX_W 128
#define GFX_H 128
void gfx_clear(uint8_t c);
void gfx_pixel(int x, int y, uint8_t c);
void gfx_fillRect(int x, int y, int w, int h, uint8_t c);
void sprite4(const uint8_t *data, int x, int y, const uint8_t *remap = nullptr, int scale = 256, uint8_t flip = 0);
void spriteRot(const uint8_t *data, int ax, int ay, int px, int py, uint8_t angle, int scale, const uint8_t *remap);
uint8_t *gfx_chunkScratch(void);
uint8_t gfx_getPixel(int x, int y);
namespace fx { int isin(int a); }
void rotRaw(int w, int h, int ax, int ay, int px, int py, uint8_t angle, int scale, const uint8_t *remap);
void fillRound(int x, int y, int w, int h, uint8_t r, uint8_t c);
void roundRect(int x, int y, int w, int h, uint8_t r, uint8_t c);
void dither(int x, int y, int w, int h, uint8_t c, uint8_t phase);
void spotlight(int cx, int cy, int r, uint8_t c);
void remapRect(int x, int y, int w, int h, const uint8_t *remap);
int text35(int x, int y, const char *str, uint8_t c);
int text35s(int x, int y, const char *str, uint8_t c, uint8_t shade = 0);
int text35Width(const char *str);

namespace pal {
    extern const uint16_t *current;
    inline void init(const uint16_t *p) { current = p; }
    inline void setCycling(bool) {}
}
