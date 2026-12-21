#include <algorithm>
// Plays Aus 500 on this computer (not the board): an autopilot through the
// splash, the title, and whole games with Player Assist on (the computer
// suggests your bids and cards, and the autopilot takes them), then a game
// with it off (passing every bid, playing the first card it may). It saves a
// frame of each screen to shots/*.ppm (run.sh), checks every card played
// follows suit when it can, and stops on any undefined behaviour (UBSan), a
// sprite drawn wrongly or the clear colour drawn.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <set>
#include "CHGame.h"
#include "src/Aus500.cpp"                  // the whole game, so the harness can see its state

HostChGame chgame;
const uint16_t *pal::current = nullptr;
uint32_t micros() { static uint32_t t = 12345; return t += 20013; }

static uint8_t fb[GFX_H][GFX_W];

// --- the framebuffer --------------------------------------------------------------

void gfx_pixel(int x, int y, uint8_t c) {
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    if (c == 15) { fprintf(stderr, "drew the clear colour (15) at %d, %d\n", x, y); abort(); }
    if (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) return;
    fb[y][x] = c;
}
void gfx_clear(uint8_t c) { memset(fb, c, sizeof fb); }
void gfx_fillRect(int x, int y, int w, int h, uint8_t c) {           // 15 allowed: the title's scratch area
    if (c > 15) { fprintf(stderr, "bad colour %d\n", c); abort(); }
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) if (x + i >= 0 && y + j >= 0 && x + i < GFX_W && y + j < GFX_H) fb[y + j][x + i] = c;
}

static int decode(const uint8_t *spr, uint8_t *out) {          // span4 -> w * h pixels (15 = clear)
    int w = spr[0], h = spr[1]; const uint8_t *p = spr + 2;
    memset(out, 15, w * h);
    for (int r = 0; r < h; r++) {
        int runs = *p++, col = 0;
        for (int k = 0; k < runs; k++) {
            uint8_t b = *p++; int len = (b >> 4) + 1;
            for (int i = 0; i < len; i++) if (col + i < w) out[r * w + col + i] = b & 15;
            col += len;
        }
        if (col > w) { fprintf(stderr, "sprite row %d is %d wide, not %d\n", r, col, w); abort(); }
    }
    return w;
}
void sprite4(const uint8_t *spr, int x, int y, const uint8_t *remap, int, uint8_t) {
    static uint8_t px[128 * 128]; int w = decode(spr, px), h = spr[1];
    for (int r = 0; r < h; r++) for (int c = 0; c < w; c++) {
        uint8_t v = px[r * w + c];
        if (v != 15) gfx_pixel(x + c, y + r, remap ? remap[v] : v);
    }
}
void spriteRot(const uint8_t *spr, int ax, int ay, int px, int py, uint8_t angle, int, const uint8_t *remap) {
    static uint8_t art[128 * 128]; int w = decode(spr, art), h = spr[1];
    if (w * h > 1024) return;                                   // as CHGame: larger art draws nothing
    double a = angle * 6.283185307179586 / 256, ca = cos(a), sa = sin(a);
    int r = (int)ceil(sqrt((double)(w * w + h * h)));
    for (int dy = -r; dy <= r; dy++) for (int dx = -r; dx <= r; dx++) {
        double sx = ca * dx + sa * dy, sy = -sa * dx + ca * dy;   // turned back into the art
        int ix = (int)floor(sx + ax + 0.5), iy = (int)floor(sy + ay + 0.5);
        if (ix < 0 || iy < 0 || ix >= w || iy >= h) continue;
        uint8_t v = art[iy * w + ix];
        if (v != 15) gfx_pixel(px + dx, py + dy, remap ? remap[v] : v);
    }
}

// --- CHGame's Draw.cpp, as the library does it (shapes, the 3x5 font) -------------

static uint8_t scratch[1024];
uint8_t *gfx_chunkScratch(void) { return scratch; }
uint8_t gfx_getPixel(int x, int y) { return (x < 0 || y < 0 || x >= GFX_W || y >= GFX_H) ? 0 : fb[y][x]; }
namespace fx {
    static const uint8_t SIN[65] = {
        0, 6, 13, 19, 25, 31, 38, 44, 50, 56, 62, 68, 74, 80, 86, 92, 98, 104, 109, 115, 121, 126,
        132, 137, 142, 147, 152, 157, 162, 167, 172, 177, 181, 185, 190, 194, 198, 202, 206, 209,
        213, 216, 220, 223, 226, 229, 231, 234, 237, 239, 241, 243, 245, 247, 248, 250, 251, 252,
        253, 254, 255, 255, 255, 255, 255};
    int isin(int a) { a &= 255; int q = a >> 6, i = a & 63; return q == 0 ? SIN[i] : q == 1 ? SIN[64 - i] : q == 2 ? -SIN[i] : -SIN[64 - i]; }
}

void rotRaw(int w, int h, int ax, int ay, int px, int py, uint8_t angle, int scale, const uint8_t *remap) {
    // As CHGame's (chgame/Draw.cpp), in its integers, so the shots match the board.
    int stride = (w + 1) >> 1;
    int32_t ic = (int32_t)fx::isin(angle + 64) * 256 / scale, is = (int32_t)fx::isin(angle) * 256 / scale;
    for (int y = 0; y < GFX_H; y++) for (int x = 0; x < GFX_W; x++) {
        int32_t dx = x - px, dy = y - py;
        int32_t sx = ((ic * dx + is * dy) * 256 + ax * 65536 + 0x8000) >> 16;
        int32_t sy = ((ic * dy - is * dx) * 256 + ay * 65536 + 0x8000) >> 16;
        if (sx < 0 || sy < 0 || sx >= w || sy >= h) continue;
        uint8_t b = scratch[sy * stride + (sx >> 1)], v = (sx & 1) ? (b >> 4) : (b & 15);
        if (v != 15) gfx_pixel(x, y, remap ? remap[v] : v);
    }
}

static const uint8_t INSET[4][4] = { {1}, {2, 1}, {3, 2, 1}, {4, 3, 2, 1} };
static void hline(int x, int y, int w, uint8_t c) { gfx_fillRect(x, y, w, 1, c); }
static void vline(int x, int y, int h, uint8_t c) { gfx_fillRect(x, y, 1, h, c); }
void fillRound(int x, int y, int w, int h, uint8_t r, uint8_t c) {
    if (r > 4) r = 4;
    if (r * 2 > h) r = (uint8_t)(h / 2);
    const uint8_t *in = INSET[r ? r - 1 : 0];
    for (int i = 0; i < r; i++) { hline(x + in[i], y + i, w - 2 * in[i], c); hline(x + in[i], y + h - 1 - i, w - 2 * in[i], c); }
    gfx_fillRect(x, y + r, w, h - 2 * r, c);
}
void roundRect(int x, int y, int w, int h, uint8_t r, uint8_t c) {
    if (r > 4) r = 4;
    if (r * 2 > h) r = (uint8_t)(h / 2);
    if (!r) { hline(x, y, w, c); hline(x, y + h - 1, w, c); vline(x, y, h, c); vline(x + w - 1, y, h, c); return; }
    const uint8_t *in = INSET[r - 1];
    hline(x + in[0], y, w - 2 * in[0], c);
    hline(x + in[0], y + h - 1, w - 2 * in[0], c);
    for (uint8_t i = 1; i < r; i++) {
        int len = in[i - 1] - in[i]; if (len < 1) len = 1;
        hline(x + in[i], y + i, len, c); hline(x + w - in[i] - len, y + i, len, c);
        hline(x + in[i], y + h - 1 - i, len, c); hline(x + w - in[i] - len, y + h - 1 - i, len, c);
    }
    vline(x, y + r, h - 2 * r, c);
    vline(x + w - 1, y + r, h - 2 * r, c);
}
void dither(int x, int y, int w, int h, uint8_t c, uint8_t phase) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++)
        if (!((x + i + y + j + phase) & 1)) gfx_pixel(x + i, y + j, c);
}
void spotlight(int cx, int cy, int r, uint8_t c) {
    for (int dy = -r; dy <= r; dy++) {
        int y = cy + dy, w = 0;
        if (y & 1) continue;
        while ((w + 1) * (w + 1) + dy * dy <= r * r) w++;
        dither(cx - w, y, 2 * w + 1, 1, c, 0);
    }
}
void remapRect(int x, int y, int w, int h, const uint8_t *m) {
    for (int j = 0; j < h; j++) for (int i = 0; i < w; i++) {
        int xx = x + i, yy = y + j;
        if (xx >= 0 && yy >= 0 && xx < GFX_W && yy < GFX_H) fb[yy][xx] = m[fb[yy][xx]];
    }
}
static const uint8_t FONT35['z' - '!' + 1][3] = {
    {0x00,0x17,0x00},{0x03,0x00,0x03},{0x1F,0x0A,0x1F},{0x12,0x1F,0x09},{0x19,0x04,0x13},{0x0A,0x15,0x1A},{0x00,0x03,0x00},{0x00,0x0E,0x11},
    {0x11,0x0E,0x00},{0x0A,0x04,0x0A},{0x04,0x0E,0x04},{0x20,0x10,0x00},{0x04,0x04,0x04},{0x00,0x10,0x00},{0x18,0x06,0x01},{0x1F,0x11,0x1F},
    {0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x11,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},
    {0x17,0x15,0x1F},{0x0A,0x00,0x00},{0x20,0x1A,0x00},{0x04,0x0A,0x11},{0x0A,0x0A,0x0A},{0x11,0x0A,0x04},{0x02,0x29,0x06},{0x00,0x00,0x00},
    {0x1F,0x05,0x1F},{0x1F,0x15,0x1B},{0x1F,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x1F,0x11,0x1D},{0x1F,0x04,0x1F},
    {0x00,0x1F,0x00},{0x10,0x10,0x1F},{0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x06,0x1F},{0x1F,0x01,0x1F},{0x1F,0x11,0x1F},{0x1F,0x05,0x07},
    {0x1F,0x31,0x1F},{0x1F,0x05,0x1B},{0x17,0x15,0x1D},{0x01,0x1F,0x01},{0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},
    {0x07,0x1C,0x07},{0x19,0x15,0x13},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x00,0x00,0x00},{0x10,0x10,0x10},{0x00,0x00,0x00},
    {0x0C,0x12,0x1E},{0x1F,0x12,0x0C},{0x1E,0x12,0x12},{0x0C,0x12,0x1F},{0x0C,0x1A,0x14},{0x04,0x1F,0x05},{0x2E,0x2A,0x1E},{0x1F,0x02,0x1C},
    {0x00,0x1D,0x00},{0x20,0x1D,0x00},{0x1F,0x04,0x1A},{0x01,0x1F,0x00},{0x1E,0x04,0x1E},{0x1E,0x02,0x1E},{0x1E,0x12,0x1E},{0x3E,0x12,0x0C},
    {0x0C,0x12,0x3E},{0x1E,0x02,0x06},{0x14,0x12,0x0A},{0x02,0x0F,0x12},{0x1E,0x10,0x1E},{0x0E,0x10,0x0E},{0x1E,0x08,0x1E},{0x1A,0x04,0x1A},
    {0x2E,0x28,0x1E},{0x1A,0x12,0x16},
};
int text35(int x, int y, const char *str, uint8_t c) {
    int x0 = x;
    for (; *str; str++) {
        char ch = *str;
        if (ch == '\n') { x = x0; y += 7; continue; }
        if (ch == '~') { x += 2; continue; }
        if (ch >= '!' && ch <= 'z')
            for (int i = 0; i < 3; i++) for (int r = 0, b = FONT35[ch - '!'][i]; b; r++, b >>= 1) if (b & 1) gfx_pixel(x + i, y + r, c);
        x += 4;
    }
    return x - x0;
}
int text35s(int x, int y, const char *str, uint8_t c, uint8_t shade) { text35(x + 1, y + 1, str, shade); return text35(x, y, str, c); }
int text35Width(const char *str) {
    int w = 0, best = 0;
    for (; *str; str++) { if (*str == '\n') { if (w > best) best = w; w = 0; } else w += (*str == '~') ? 2 : 4; }
    if (w > best) best = w;
    return best ? best - 1 : 0;
}

static std::set<std::string> taken;
static void shot(const std::string &name) {
    if (!taken.insert(name).second) return;
    std::string path = "shots/" + name + ".ppm";
    FILE *f = fopen(path.c_str(), "wb"); fprintf(f, "P6 128 128 255\n");
    for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) {
        uint16_t c = pal::current[fb[y][x]];
        uint8_t rgb[3] = { (uint8_t)((c >> 8 & 15) * 17), (uint8_t)((c >> 4 & 15) * 17), (uint8_t)((c & 15) * 17) };
        fwrite(rgb, 1, 3, f);
    }
    fclose(f);
    printf("  frame %6u  %s\n", chgame.frameCount, name.c_str());
}

// --- the autopilot ------------------------------------------------------------------

int main(int argc, char **argv) {
    int gamesWanted = argc > 1 ? atoi(argv[1]) : 3;
    long frames = 4000000;

    pal::init(Palettes::Splash);
    Aus500::setup();

    int botPlays = 0;
    int games = 0, hands = 0, tricks = 0, wins = 0, losses = 0, noAssistRounds = 0;
    long since = 0, lastTap = -10;
    GameState last = gameState;
    bool assist = true;
    int8_t step = 1;

    for (long f = 0; f < frames && games < gamesWanted; f++) {

        GameState s = gameState;
        if (s != last) { since = 0; last = s; } else since++;
        uint8_t tap = 0;
        auto press = [&](uint8_t b) { if (f - lastTap >= 3) { tap = b; lastTap = f; } };
        Player &you = game.players[Constants::HumanPlayer];
        const char *suffix = assist ? "" : "_NoAssist";
        std::string sx = suffix;

        switch (s) {
            case GameState::SplashScreen_Start ... GameState::SplashScreen_End:
                if (since == 30) shot("01_Splash");
                if (since >= 40) press(A_BUTTON);
                break;
            case GameState::Title_OptPlay:
                if (Title::frame == 8) shot("02_Title_Rising");
                if (Title::frame == 22) shot("02_Title_Opening");
                if (Title::frame == 64) shot("02_Title");
                if (Title::frame == 200) shot("02_Title_Glint");
                if (Title::frame >= 210 && playerAssist != assist) press(RIGHT_BUTTON);
                else if (Title::frame >= 214) {
                    if (!assist) shot("03_Title_Assist_Off");
                    if (getenv("TITLE_ONLY")) { printf("title only: stopped at the title\n"); exit(0); }
                    press(A_BUTTON);
                }
                break;
            case GameState::Play_Deal_00 ... GameState::Play_Deal_42:
                if (dealPhysics.x > dealPhysics.x2 && dealPhysics.y < dealPhysics.y2 && you.getCardCount() >= 4) shot("10_Deal");
                break;
            case GameState::Bid:
                if (since == 20 && playerCurrentlyBidding != Constants::HumanPlayer) shot("11_Bidding");
                break;
            case GameState::Bid_Player:
                if (since == 4) shot("12_Your_Bid" + sx);
                if (since < 8) break;
                if (assist) press(A_BUTTON);
                else if (bidInput.getMode() < BidMode::Bid) press(RIGHT_BUTTON);
                else if (bidInput.getMode() == BidMode::Bid) press(DOWN_BUTTON);
                else if (bidInput.getMode() == BidMode::Pass) press(A_BUTTON);
                else press(UP_BUTTON);
                break;
            case GameState::Bid_Error:
                if (since == 4) shot("13_Bid_Too_Low");
                if (since > 8) press(A_BUTTON);
                break;
            case GameState::Bid_Failed:
                if (since == 2) shot("14_Everyone_Passed");
                break;
            case GameState::Bid_Finished:
                if (since == 20) shot("15_Bid_Won");
                break;
            case GameState::Handle_Kitty:
                if (gameRound.getHighestBid().getPlayerIdx() != Constants::HumanPlayer) break;
                if (since == 4) shot("16_Your_Kitty");
                if (since < 10) break;
                if (you.getSelectedCount() == 3 && kittyHighlight == 0) { shot("17_Kitty_Chosen"); press(A_BUTTON); }
                else if (kittyHighlight > 0 || !you.getCard(selectedCard).isSelected()) press(UP_BUTTON);
                else press(RIGHT_BUTTON);
                break;
            case GameState::Play_Hand:
                if (since == 16 && gameRound.getHand(0)->getRank() != Rank::None && gameRound.getHand(3)->getRank() != Rank::None) shot("20_Trick" + sx);
                break;
            case GameState::Play_PlayerInput: {
                if (since == 4) shot("21_Your_Turn" + sx);
                if (since < 8) break;
                // The card the game will take must follow suit if it can.
                Card &c = you.getCard(selectedCard);
                Card led = gameRound.getCardLed();
                bool follows = led.getSuit() == Suit::None || gameRound.getFirstPlayer_Idx() == Constants::HumanPlayer ||
                               c.getSuit() == led.getSuit() || !you.hasSuit(led.getSuit());
                if (c.isSelected() && (follows || assist)) { press(A_BUTTON); break; }
                if (assist) { press(A_BUTTON); break; }
                if (selectedCard == you.getCardCount() - 1) step = -1;
                if (selectedCard == 0) step = 1;
                press(step > 0 ? RIGHT_BUTTON : LEFT_BUTTON);
                break;
            }
            case GameState::Play_SelectSuitForJoker:
                if (since == 4) shot("22_Joker_Suit");
                if (since > 8) press(A_BUTTON);
                break;
            case GameState::Play_EndOfHand:
                if (since == 0) tricks++;
                if (since == 10) shot("23_Trick_Won");
                if (since > 20) press(A_BUTTON);
                break;
            case GameState::Play_EndOfRound:
                if (since == 0) { hands++; if (!assist) noAssistRounds++; }
                if (since == 10) shot("24_Hand_Scored");
                if (since > 20) press(A_BUTTON);
                if (!assist && noAssistRounds >= 3 && since > 20) { games++; f = frames; }
                break;
            case GameState::Play_EndOfGame: {
                bool won = gameRound.getScore(Constants::HumanTeam) >= 500 || gameRound.getScore(Constants::BotTeam) <= -500;
                if (since == 100) shot(won ? "30_Game_Won_1" : "30_Game_Lost_1");
                if (since == 260) shot(won ? "31_Game_Won_2" : "31_Game_Lost_2");
                if (since > 270 && endOfGame_Y > 60) {
                    press(A_BUTTON);
                    if (tap) {
                        printf("game %d: %s, %d - %d\n", games + 1, won ? "won" : "lost", gameRound.getScore(Constants::HumanTeam), gameRound.getScore(Constants::BotTeam));
                        won ? wins++ : losses++; games++;
                        if (games == gamesWanted - 1) assist = false;
                    }
                }
                break;
            }
            default: break;
        }

        if (f % 50000 == 0 && getenv("TRACE") && s == GameState::Play_PlayerInput) {
            Card led = gameRound.getCardLed();
            printf("bid type %d trumps %d led %d/%d first %u:", (int)gameRound.winningBid_Type(), (int)gameRound.winningBid_Suit(), (int)led.getSuit(), (int)led.getRank(), gameRound.getFirstPlayer_Idx());
            for (uint8_t i = 0; i < you.getCardCount(); i++) printf(" %d/%d%s", (int)you.getCard(i).getSuit(), (int)you.getCard(i).getRank(), you.getCard(i).isSelected() ? "*" : "");
            printf("  justplayed %d/%d\n", (int)you.getCardJustPlayed().getSuit(), (int)you.getCardJustPlayed().getRank());
        }
        if (f % 50000 == 0 && getenv("TRACE")) { printf("frame %ld state %d since %ld sel %u cnt %u cur %u\n", f, (int)s, since, selectedCard, you.getCardCount(), gameRound.getCurrentPlayer_Idx()); fflush(stdout); }
        // A computer player about to play (Play_Hand plays on its 32nd frame): may it?
        int8_t botIdx = -1; Suit botLed = Suit::None; bool botHasLed = false;
        if (s == GameState::Play_Hand && game.getFrameCount() == 31 && gameRound.getCurrentPlayer_Idx() != Constants::HumanPlayer &&
            gameRound.getCurrentPlayer_Idx() != gameRound.getFirstPlayer_Idx()) {
            botIdx = gameRound.getCurrentPlayer_Idx();
            botLed = gameRound.getCardLed().getSuit();
            botHasLed = botLed != Suit::None && game.players[botIdx].hasSuit(botLed);
        }

        chgame.before = chgame.now;
        chgame.now = tap;
        chgame.frameCount++;
        Aus500::loop();

        if (botIdx >= 0) {
            botPlays++;
            Card *c = gameRound.getHand(botIdx);
            if (botHasLed && c->getSuit() != botLed) {
                printf("PLAYER %d PLAYED %d/%d WHILE HOLDING THE SUIT LED (%d)\n", botIdx, (int)c->getSuit(), (int)c->getRank(), (int)botLed);
                return 3;
            }
        }
    }

    printf("%d games (%d won, %d lost), %d hands, %d tricks, %d cards followed by the computer players, all allowed; frame %u\n", games, wins, losses, hands, tricks, botPlays, chgame.frameCount);
    return games < gamesWanted ? 2 : 0;
}
