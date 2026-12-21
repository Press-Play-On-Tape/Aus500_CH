#pragma once

// -----------------------------------------------------------------------------
//  A picture of the game: one frame, or a sheet of frames (the Arduboy's
//  sprite sheets: cards, bids, the title's animation ...). Written by
//  scripts/make_art.py from the PNGs in art/.
//
//  Every frame's art is CHGame span4, in one array (Images::Art), trimmed to
//  what it draws, so it goes in at (dx, dy) from the frame's corner. A frame
//  with a base is a patch: that frame is drawn first, and this over it. A
//  frame that draws nothing has no art.
// -----------------------------------------------------------------------------

#include <stdint.h>

// Packed: 5 bytes, not 6 (a byte a frame, some 540 in all).
struct __attribute__((packed)) Frame {

    static constexpr uint16_t Empty = 0xFFFF;
    static constexpr uint8_t NoBase = 0xFF;

    uint16_t offset;            // into Images::Art, or Empty
    uint8_t dx, dy;
    uint8_t base;               // a frame drawn under this one, or NoBase

};

struct Sheet {

    const Frame *frames;
    uint8_t count;
    uint8_t w, h;

};

namespace Images {

    extern const uint8_t Art[];

}
