#pragma once

// -----------------------------------------------------------------------------
//  The parts of the Arduboy libraries Aus 500 used (Arduboy2, ArduboyG,
//  ArduboyFX and SpritesU), rebuilt on CHGame's.
//
//  The Arduboy drew in four greys, a plane at a time: each picture in the FX
//  chip held three planes a frame, so the game asked for frame * 3 + plane.
//  Here a picture is drawn once, in colour, so SpritesU takes the same numbers
//  and draws frame number / 3 of the sheet (src/images/Sheet.h).
// -----------------------------------------------------------------------------

#include <stdint.h>
#include <stdlib.h>
#include <CHGame.h>
#include "../images/Sprites.h"

// The Arduboy's serial debugging is off: these lines compile to nothing.
#define DEBUG_PRINT(...)
#define DEBUG_PRINTLN(...)
#ifndef F
#define F(s) s
#endif


// -----------------------------------------------------------------------------
//  Pictures

// Frame i of a sheet at (x, y): its corner, as on the Arduboy. A remap (16
// colours, the new colour for each) recolours it as it is drawn.
void drawFrame(int16_t x, int16_t y, const Sheet &sheet, uint8_t i, const uint8_t *remap = nullptr);

// Frame i turned by angle (256 = a whole turn, clockwise), its middle at (cx, cy).
void drawFrameTurned(int16_t cx, int16_t cy, const Sheet &sheet, uint8_t i, uint8_t angle);

// Any frame (a patch with its base, too) turned about (ax, ay), a point in
// the frame's w x h (it may lie outside it), which lands on (px, py); scaled
// by scale (256 = 1:1).
void drawFrameRot(int16_t px, int16_t py, const Sheet &sheet, uint8_t i, int16_t ax, int16_t ay, uint8_t angle,
                  int16_t scale = 256, const uint8_t *remap = nullptr);

namespace SpritesU {

    // The Arduboy's calls, with its frame numbers (frame * 3 + plane). Both
    // draw only the picture's own pixels: the screen is cleared to the table
    // each frame, so there is nothing an Arduboy "overwrite" needs to rub out.
    inline void drawOverwriteFX(int16_t x, int16_t y, const Sheet &sheet, uint16_t n) { drawFrame(x, y, sheet, n / 3); }
    inline void drawPlusMaskFX(int16_t x, int16_t y, const Sheet &sheet, uint16_t n) { drawFrame(x, y, sheet, n / 3); }

}


// -----------------------------------------------------------------------------
//  Buttons: Arduboy2's, from CHGame's snapshot of this frame.

uint8_t getJustPressedButtons();
uint8_t getPressedButtons();


// -----------------------------------------------------------------------------
//  Random numbers, as Arduino's random() gave them (an xorshift: newlib's
//  rand() costs flash).

void rndSeed(uint32_t seed);
uint32_t rndNext();
inline long rnd(long hi)                    { return hi <= 0 ? 0 : (long)(rndNext() % (uint32_t)hi); }        // 0 .. hi - 1
inline long rnd(long lo, long hi)           { return lo >= hi ? lo : lo + (long)(rndNext() % (uint32_t)(hi - lo)); }
