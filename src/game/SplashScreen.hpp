// -----------------------------------------------------------------------------
//  The Press Play On Tape splash: Regicide for CHGame's (Scrambler's), its
//  pictures (art/Splash) and animation, in its own palette (Palettes::Splash,
//  loaded in setup()). The game's palette comes in when it is left.
//
//  As on the Arduboy, a button skips it once it has been up for 32 frames.
// -----------------------------------------------------------------------------

namespace SplashColour {
    constexpr uint8_t Black = 0;
    constexpr uint8_t White = 1;
}

void splashScreen_Update() {

    game.incFrameCount();

    if (titleCounter < 32) titleCounter++;

    if (getJustPressedButtons() > 0 && titleCounter == 32) {

        rndSeed(micros() ^ chgame.frameCount);
        pal::init(Palettes::Game);
        pal::setCycling(false);
        gameState = GameState::Title_Init;

    }

}

void splashScreen() {

    splashScreen_Update();

    if (gameState == GameState::Title_Init) {
        gfx_clear(Colour::Felt);            // not the splash in the game's colours for a frame
        return;
    }


    // Regicide's splash ran at 30 frames a second; this game runs at 50.

    constexpr int16_t CentreY = 32;
    uint8_t step = (uint16_t)(game.getFrameCount() * 3 / 5) % 48;

    gfx_clear(SplashColour::Black);
    drawFrame(32, CentreY + 17, Images::Splash_PPOT, 0);

    uint8_t y = 17;

    switch (step) {

        case 12 ... 23:
            y = 30;
            [[fallthrough]];

        case 0 ... 11:
            drawFrame(91, CentreY + 25, Images::Splash_Arrow, 0);
            break;

        case 24 ... 35:
            y = 31;
            break;

        default: // 36 ... 47:
            y = 32;
            break;

    }

    // At y = 17 the dot sits on the tape's border, so it is not drawn.

    if (y != 17) gfx_pixel(52, CentreY + y, SplashColour::White);

    if (y % 2 == 0) {
        drawFrame(45, CentreY + 28, Images::Splash_Spindle, 0);
    }

}
