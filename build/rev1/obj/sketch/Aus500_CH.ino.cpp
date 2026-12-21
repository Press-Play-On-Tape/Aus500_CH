#include <Arduino.h>
#line 1 "/Users/simonholmes/projects/Aus500_CH/Aus500_CH.ino"
// Aus 500, for CHGame.
//
// Australian 500: the trick-taking game for four, in two teams of partners.
// Bid how many tricks your team will take and in which trumps, take the kitty,
// then play the hand out. The first team to 500 points wins (or to -500 loses).
// You play with the computer opposite you as your partner, against the two
// either side. The original is Press Play On Tape's Arduboy FX game (its files
// are kept in original/).
//
// The Arduboy's 128 x 64 table is laid out again for CHGame's 128 x 128
// (src/utils/Layout.h); the rules, the computer players and the order of play
// are the original's.
//
// The art is in art/**/*.png, at the size it is drawn: edit those, then run
// python3 scripts/make_art.py to rebuild src/images/Sprites.*. The colours
// are in art/palette/Aus500.clr (and .ase, .gpl) for drawing them.

// Arduino finds libraries from the sketch's own includes, so both are named here.
#include <CHGame.h>
#include <CHGfx.h>

#include "src/Aus500.h"
#include "src/images/Palette.h"

void setup() {

    chgame.boot();
    dbg::begin("A500 1.0");
    gfx_begin(GFX_DIV2, GFX_12BPP);
    pal::init(Palettes::Splash);        // the splash's own colours; the game's come in after it
    pal::setCycling(false);             // 14 and 15 are the game's colours, not FX_A/FX_B
    chgame.setFrameRate(50);            // the Arduboy's rate (ArduboyG: 156 Hz, three planes a frame)

    Aus500::setup();

}

void loop() {

    dbg::poll();
    if (!chgame.nextFrame()) return;
    chgame.pollButtons();

    pal::tick();
    gfx_wait();                         // the last frame has gone: draw this one
    pal::commit();

    Aus500::loop();                     // the game updates, then draws

    gfx_flushAsync();

}
