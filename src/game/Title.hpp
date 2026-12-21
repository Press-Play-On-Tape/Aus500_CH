// -----------------------------------------------------------------------------
//  The title: a card table under a lamp, framed in gold. "AUSTRALIAN" over
//  the 500, the four suits on a plaque, and a hand of the five best cards
//  with hearts as trumps (King, Ace, Left and Right Bowers, Joker) that rises
//  and fans open. A glint runs across the 500 now and then. Player Assist is
//  chosen here (LEFT / RIGHT); A deals.
//
//  (The Arduboy's title was a 128 x 64 picture of the 500 whose suits turned,
//  then a second screen asking "Player assist?". Both are in art/unused.)
// -----------------------------------------------------------------------------

namespace Title {

    constexpr int16_t Name_Y = 9;               // "AUSTRALIAN"
    constexpr int16_t Logo_Y = 16;              // the 500 (Title_500, 62 x 29)
    constexpr int16_t Suits_Y = 49;             // the suits' plaque
    constexpr int16_t Fan_X = 64;               // the point the cards turn about
    constexpr int16_t Fan_Y = 122;
    constexpr int16_t Fan_Reach = 16;           // ... below the cards' bottom edge, in card pixels
    constexpr int16_t Fan_Scale = 384;          // the cards half as big again (256 = as drawn)
    constexpr int16_t Assist_Y = 107;           // "PLAYER ASSIST < ON >"
    constexpr int16_t Deal_Y = 114;             // "PRESS A TO DEAL"

    constexpr uint8_t Fan_Cards = 5;
    constexpr uint8_t Fan_Step = 8;             // between the cards: 256 is a full turn

    // The hand, left to right: K, A of hearts, J of diamonds (the Left Bower),
    // J of hearts (the Right Bower) and the Joker, on top. Cards_Bottom frames.
    constexpr uint8_t Fan[Fan_Cards] = { 42, 43, 29, 40, 0 };

    constexpr uint8_t Rise = 16;                // frames for the hand to rise
    constexpr uint8_t Open = 16;                // ... and to fan open
    constexpr uint8_t Ready = Rise + Open;      // then A deals
    constexpr uint16_t Glint_Every = 180;       // frames between glints

    // The logo's shadow, and the glint across it: gold to cream, white stays.
    constexpr uint8_t Shadow[16] = {
        Colour::FeltDark, Colour::FeltDark, Colour::FeltDark, Colour::FeltDark,
        Colour::FeltDark, Colour::FeltDark, Colour::FeltDark, Colour::FeltDark,
        Colour::FeltDark, Colour::FeltDark, Colour::FeltDark, Colour::FeltDark,
        Colour::FeltDark, Colour::FeltDark, Colour::FeltDark, 15,
    };

    // The cards in the title's palette, where DarkRed, Navy, Blue and Brown
    // are felt blends: their blues (the Joker's) black, as the smoothing
    // takes them (scripts/make_title_fan.py, CARD_MAP).
    constexpr uint8_t Cards[16] = {
        Colour::Black, Colour::White, Colour::DarkGrey, Colour::LightGrey,
        Colour::FeltDark, Colour::Felt, Colour::FeltLight, Colour::Red,
        Colour::Red, Colour::Gold, Colour::Black, Colour::Black,
        Colour::Cream, Colour::Orange, Colour::Black, 15,
    };

    constexpr uint8_t Glint[16] = {
        Colour::Black, Colour::White, Colour::DarkGrey, Colour::LightGrey,
        Colour::FeltDark, Colour::Felt, Colour::FeltLight, Colour::Red,
        Colour::DarkRed, Colour::Cream, Colour::Navy, Colour::Blue,
        Colour::White, Colour::Orange, Colour::Brown, 15,
    };

    // The suits on their plaque: black becomes the plaque.
    constexpr uint8_t Plaque[16] = {
        Colour::FeltDark, Colour::White, Colour::DarkGrey, Colour::LightGrey,
        Colour::FeltDark, Colour::Felt, Colour::FeltLight, Colour::Red,
        Colour::DarkRed, Colour::Gold, Colour::Navy, Colour::Blue,
        Colour::Cream, Colour::Orange, Colour::Brown, 15,
    };

    uint16_t frame = 0;

}


void title_Init() {

    gameState = GameState::Title_OptPlay;
    Title::frame = 0;
    pal::init(Palettes::Title);
    game.resetFrameCount();

}

void title_Update() {

    game.incFrameCount();
    if (Title::frame < 0xFFFF) Title::frame++;

    uint8_t justPressed = getJustPressedButtons();

    if (gameState != GameState::Title_OptPlay) return;

    if (justPressed & (LEFT_BUTTON | RIGHT_BUTTON | UP_BUTTON | DOWN_BUTTON)) {
        playerAssist = !playerAssist;
    }

    if (justPressed & A_BUTTON) {

        if (Title::frame < Title::Ready) {
            Title::frame = Title::Ready;                // A in the opening: skip it
        }
        else {
            rndSeed(micros() ^ chgame.frameCount);
            pal::init(Palettes::Game);
            gameState = GameState::Play_Init;
        }

    }

}


// Ease out: fast, then settling. t from 0 to n gives 0 to 256.
static int16_t easeOut(uint16_t t, uint8_t n) {

    if (t >= n) return 256;
    int16_t u = 256 - (int16_t)(t * 256 / n);
    return 256 - (int16_t)((int32_t)u * u / 256);

}

// A rectangle's outline, its corners cut by a pixel.
static void title_Frame(int16_t x, int16_t y, int16_t w, int16_t h, uint8_t c) {

    gfx_fillRect(x + 1, y, w - 2, 1, c);
    gfx_fillRect(x + 1, y + h - 1, w - 2, 1, c);
    gfx_fillRect(x, y + 1, 1, h - 2, c);
    gfx_fillRect(x + w - 1, y + 1, 1, h - 2, c);

}

static void title_Table() {

    // The felt: a band of dark checks round the edge, and in the middle the
    // light of a lamp (every other pixel of every other row, in a circle).
    gfx_clear(Colour::FeltDark);
    gfx_fillRect(5, 5, 118, 118, Colour::Felt);

    for (int16_t y = 5; y < 123; y++) {

        // The band: checks where x + y is even.
        int16_t x0 = 5 + ((y + 1) & 1);

        if (y < 9 || y >= 119) {
            for (int16_t x = x0; x < 123; x += 2) gfx_pixel(x, y, Colour::FeltDark);
        }
        else {
            for (int16_t x = x0; x < 9; x += 2) gfx_pixel(x, y, Colour::FeltDark);
            for (int16_t x = x0 + 114; x < 123; x += 2) gfx_pixel(x, y, Colour::FeltDark);
        }

        // The lamp: even pixels of even rows, within 40 of (64, 76).
        int16_t dy = y - 76;

        if ((y & 1) == 0 && dy * dy <= 40 * 40) {

            int16_t w = 0;
            while ((w + 1) * (w + 1) + dy * dy <= 40 * 40) w++;
            for (int16_t x = (64 - w + 1) & ~1; x <= 64 + w; x += 2) gfx_pixel(x, y, Colour::FeltLight);

        }

    }

    title_Frame(2, 2, 124, 124, Colour::Gold);
    title_Frame(3, 3, 122, 122, Colour::Orange);

}

static void title_Logo() {

    using namespace Title;

    const char *name = "A~U~S~T~R~A~L~I~A~N";
    text35s((128 - text35Width(name)) / 2, Name_Y, name, Colour::Cream, Colour::FeltDark);

    int16_t x = (128 - Images::Title_500.w) / 2;
    drawFrame(x + 1, Logo_Y + 2, Images::Title_500, 0, Shadow);
    drawFrame(x, Logo_Y, Images::Title_500, 0);

    // The glint: a slanted band of light across the lettering.
    uint16_t t = frame % Glint_Every;

    if (frame >= Ready && t < 48) {

        int16_t gx = x - 16 + (int16_t)(t * 2);

        for (uint8_t j = 0; j < Images::Title_500.h; j++) {
            remapRect(gx - (j / 2), Logo_Y + j, 3, 1, Glint);
        }

    }

    // The suits on a plaque, gold rules either side.
    constexpr int16_t w = 4 * 9 + 3 * 2 + 6;
    int16_t px = (128 - w) / 2;

    gfx_fillRect(px, Suits_Y, w, 11, Colour::FeltDark);
    title_Frame(px, Suits_Y, w, 11, Colour::Gold);
    gfx_fillRect(14, Suits_Y + 5, px - 17, 1, Colour::Gold);
    gfx_fillRect(px + w + 3, Suits_Y + 5, 128 - 14 - (px + w + 3), 1, Colour::Gold);

    for (uint8_t s = 0; s < 4; s++) {
        drawFrame(px + 3 + s * 11, Suits_Y + 2, Images::Bid_Suits, s, Plaque);
    }

}

// The hand: the cards' shadows on the felt first, then the cards.
static void title_Hand(int16_t y, int16_t open) {

    using namespace Title;

    const Sheet &card = Images::Cards_Bottom;

    for (uint8_t pass = 0; pass < 2; pass++) {

        for (uint8_t i = 0; i < Fan_Cards; i++) {

            int16_t turn = ((int16_t)i - (Fan_Cards / 2)) * Fan_Step * open / 256;
            drawFrameRot(Fan_X + (pass ? 0 : 2), y + (pass ? 0 : 2), card, Fan[i], card.w / 2, card.h - 1 + Fan_Reach,
                         (uint8_t)turn, Fan_Scale, pass ? Cards : Shadow);

        }

    }

}

// The hand rises as one, then opens, the cards turned as they move. Open,
// its edges are smoothed: Title_Fan, drawn over it (scripts/make_title_fan.py).
static void title_Fan() {

    using namespace Title;

    int16_t rise = easeOut(frame, Rise);
    int16_t open = frame < Rise ? 0 : easeOut(frame - Rise, Open);

    title_Hand(Fan_Y + ((256 - rise) * 80) / 256, open);

    if (frame >= Ready) drawFrame(0, 0, Images::Title_Fan, 0);

}

static void title_Options() {

    using namespace Title;

    if (frame < Ready) return;                  // once the hand is open

    const char *label = "PLAYER ASSIST";
    const char *value = playerAssist ? "< ON >" : "< OFF >";
    int16_t w = text35Width(label) + 5 + text35Width(value);
    int16_t x = (128 - w) / 2;

    x += text35s(x, Assist_Y, label, Colour::Cream, Colour::FeltDark) + 4;
    text35s(x, Assist_Y, value, Colour::Gold, Colour::FeltDark);

    if (((frame >> 4) & 3) != 3) {
        const char *deal = "PRESS A TO DEAL";
        text35s((128 - text35Width(deal)) / 2, Deal_Y, deal, Colour::White, Colour::FeltDark);
    }

}

void title() {

    title_Update();

    if (gameState != GameState::Title_OptPlay) return;      // A pressed: the game starts next frame

    title_Table();
    title_Logo();
    title_Fan();
    title_Options();

}
