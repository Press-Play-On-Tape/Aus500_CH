#include <string.h>
#include "Platform.h"


// -----------------------------------------------------------------------------
//  Pictures

void drawFrame(int16_t x, int16_t y, const Sheet &sheet, uint8_t i, const uint8_t *remap) {

    if (i >= sheet.count) return;

    const Frame &f = sheet.frames[i];

    if (f.base != Frame::NoBase) drawFrame(x, y, sheet, f.base, remap);
    if (f.offset != Frame::Empty) sprite4(Images::Art + f.offset, x + f.dx, y + f.dy, remap);

}

// A frame into raw 4 bpp (15 = clear), its base first: rotRaw's art.
static void unpackFrame(uint8_t *buf, uint8_t stride, const Sheet &sheet, uint8_t i) {

    const Frame &f = sheet.frames[i];

    if (f.base != Frame::NoBase) unpackFrame(buf, stride, sheet, f.base);
    if (f.offset == Frame::Empty) return;

    const uint8_t *p = Images::Art + f.offset;
    uint8_t h = p[1];
    p += 2;

    for (uint8_t j = 0; j < h; j++) {

        uint8_t *row = buf + (f.dy + j) * stride;
        uint8_t runs = *p++;
        uint8_t x = f.dx;

        while (runs--) {

            uint8_t b = *p++;
            uint8_t len = (b >> 4) + 1, c = b & 15;

            if (c == 15) { x += len; continue; }

            for (; len; len--, x++) {
                uint8_t &q = row[x >> 1];
                q = (x & 1) ? (uint8_t)((q & 0x0F) | (c << 4)) : (uint8_t)((q & 0xF0) | c);
            }

        }

    }

}

void drawFrameTurned(int16_t cx, int16_t cy, const Sheet &sheet, uint8_t i, uint8_t angle) {

    if (i >= sheet.count) return;

    const Frame &f = sheet.frames[i];
    if (f.offset == Frame::Empty) return;

    // The pivot is the frame's middle, in the trimmed art's pixels.
    spriteRot(Images::Art + f.offset, sheet.w / 2 - f.dx, sheet.h / 2 - f.dy, cx, cy, angle, 256, nullptr);

}

void drawFrameRot(int16_t px, int16_t py, const Sheet &sheet, uint8_t i, int16_t ax, int16_t ay, uint8_t angle, int16_t scale, const uint8_t *remap) {

    if (i >= sheet.count) return;

    uint8_t stride = (sheet.w + 1) >> 1;
    if (stride * sheet.h > 1024) return;

    uint8_t *buf = gfx_chunkScratch();
    memset(buf, 0xFF, stride * sheet.h);
    unpackFrame(buf, stride, sheet, i);
    rotRaw(sheet.w, sheet.h, ax, ay, px, py, angle, scale, remap);

}


// -----------------------------------------------------------------------------
//  Buttons

uint8_t getJustPressedButtons() {

    return chgame.justPressedMask();

}

uint8_t getPressedButtons() {

    return chgame.buttons();

}


// -----------------------------------------------------------------------------
//  Random numbers

static uint32_t rndState = 0x9E3779B9;

void rndSeed(uint32_t seed) {

    rndState = seed != 0 ? seed : 0x9E3779B9;

}

uint32_t rndNext() {

    uint32_t x = rndState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    rndState = x;
    return x;

}
