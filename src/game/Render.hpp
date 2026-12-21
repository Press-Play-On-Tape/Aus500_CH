// -----------------------------------------------------------------------------
//  Drawing the table (original/Aus500_Render.ino).
//
//  The Arduboy's places, each moved down by its seat's offset (Layout.h):
//  the player opposite (3) by Top, the players either side (0, 2) and the
//  table's middle by Middle, your bid and dealer chip by Bottom and your hand
//  by Hand. The scores are at Layout::Hud_X, Hud_Y.
// -----------------------------------------------------------------------------

namespace Palettes {

    // The Arduboy's dimmed cards (Cards_Bottom_Grey, kept in art/unused) are
    // Cards_Bottom drawn through this: the face light grey, the ink dark grey,
    // the red dark red.
    static const uint8_t Dim[16] = {
        Colour::DarkGrey, Colour::LightGrey, Colour::DarkGrey, Colour::LightGrey,
        Colour::FeltDark, Colour::Felt, Colour::FeltLight, Colour::DarkRed,
        Colour::DarkRed, Colour::Gold, Colour::Navy, Colour::Blue,
        Colour::Cream, Colour::Orange, Colour::Brown, 15,
    };

}

// How far down each seat's things are: 0 right, 1 you, 2 left, 3 opposite.
int16_t seatOffset(uint8_t seat) {

    switch (seat) {
        case 1:     return Layout::Bottom;
        case 3:     return Layout::Top;
        default:    return Layout::Middle;
    }

}


// A side hand's frame: its cards, at most 10 (with the kitty it is 13 for a
// moment).
uint8_t sideCards(uint8_t seat) {

    uint8_t n = game.players[seat].getCardCount();
    return n > 10 ? 10 : n;

}

void renderPlayerHands(uint8_t currentPlane, bool blinkSelected, bool blinkRaised) {

    if (game.players[Constants::HumanPlayer].isPlaying()) {

        uint8_t cardCount = game.players[Constants::HumanPlayer].getCardCount();
        int8_t xStart = 48 - (cardCount * 4);
        int8_t step = 8;

        if (cardCount > 10) {       // with the kitty: closer, to stay clear of the scores
            step = Layout::Hand_Step;
            xStart = Layout::Hand_X - ((cardCount - 1) * step + Images::Cards_Bottom.w) / 2;
        }

        for (uint8_t i = 0; i < cardCount; i++) {

            Card &card = game.players[Constants::HumanPlayer].getCard(i);
            Rank rank = card.getRank();

            if (rank != Rank::None) {

                int16_t y = Layout::HandY;


                // Raise cards only when the player is throwing cards from the kitty or its his turn ..

                switch (gameState){

                    case GameState::Play_Hand:
                    case GameState::Play_PlayerInput:

                        if (gameRound.getCurrentPlayer_Idx() == Constants::HumanPlayer) {

                            y = Layout::HandY - (card.isSelected() ? Layout::HandRaise : 0);

                        }

                        break;

                    case GameState::Handle_Kitty:

                        if (gameRound.getHighestBid().getPlayerIdx() == Constants::HumanPlayer) {

                            y = Layout::HandY - (card.isSelected() ? Layout::HandRaise : 0);

                        }

                        break;

                    default: break;

                }

                uint8_t frame = card.getCardIndex() / 3;

                if (((blinkRaised && card.isSelected()) || (blinkSelected && i == selectedCard)) && game.getFrameCount(48)) {

                    drawFrame(xStart + (i * step), y, Images::Cards_Bottom, frame, Palettes::Dim);

                }
                else {

                    drawFrame(xStart + (i * step), y, Images::Cards_Bottom, frame);

                }

            }

        }

    }


    if (game.players[2].getCardCount() > 0 && game.players[2].isPlaying()) {
        drawFrame(0, 4 + Layout::Middle, Images::Hand_Left, sideCards(2));
    }

    if (game.players[3].getCardCount() > 0 && game.players[3].isPlaying()) {
        // Cards_Top: the first card back, then the next over it, a step apart
        // and centred (as art/Cards/Cards_Top_70x22.png lays out 1 to 10).
        uint8_t cardCount = game.players[3].getCardCount();
        int16_t x = Layout::TopHand_X - ((cardCount - 1) * Layout::TopHand_Step + Images::Cards_Top.w) / 2;

        for (uint8_t i = 0; i < cardCount; i++) {
            drawFrame(x + i * Layout::TopHand_Step, Layout::TopHandY, Images::Cards_Top, i > 0);
        }
    }

    if (game.players[0].getCardCount() > 0 && game.players[0].isPlaying()) {
        drawFrame(100, 4 + Layout::Middle, Images::Hand_Right, sideCards(0));
    }

}


void renderKitty(uint8_t currentPlane) {

    for (uint8_t i = 0; i < 3; i++) {

        if (gameRound.getKitty(i)->getRank() != Rank::None) {
            SpritesU::drawOverwriteFX(38 + (i * 6), 16 + Layout::Middle, Images::Hand_Full, currentPlane);
        }

    }

}


void renderDealer(uint8_t currentPlane) {

    uint8_t dealer = gameRound.getDealer_Idx();

    uint8_t x = 0;
    uint8_t y = 0;

    switch (dealer) {

        case 0:
            x = 92;
            y = 23;
            break;

        case 1:
            x = 52;
            y = 39;
            break;

        case 2:
            x = 8;
            y = 23;
            break;

        case 3:
            x = 52;
            y = 6;
            break;

    }

    SpritesU::drawOverwriteFX(x, y + seatOffset(dealer), Images::Dealer, currentPlane);

}


// Each seat's bid bubble and dealer chip. The bubble's frame is worked out
// from the bid (a suit bid's from its level and suit, No Trumps from its
// level), and the dealer chip goes 2 px from the dealer's bubble (left of
// yours, right of the top player's, below the right player's, above the left
// player's), centred on it the other way. Measured from art/Bid: bids of 6 to
// 9 make the same bubble, 10 a wider one, which moves the chip along by ten.
// Arduboy rows: seatOffset() is added.
struct BidSeat {
    const Sheet *sheet;
    uint8_t x, y;                       // the bubble
    uint8_t suitBase; int8_t suitPerLevel, perSuit;
    uint8_t ntBase; int8_t ntPerLevel;
    uint8_t pass, misere;
    uint8_t chip[5][2];                 // by BidType: Pass, Suit, No Trumps, Misere, none yet
    int8_t ten[2];                      // a 10 moves it: Suit, No Trumps
};

static_assert(static_cast<uint8_t>(BidType::None) == 4, "BidSeat::chip is by BidType");

static const BidSeat BidSeats[4] = {
    { &Images::Bid_Right,  91, 15, 24, -6,  1, 28, -6, 23, 29, { {92, 37}, {92, 35}, {92, 36}, {92, 39}, {92, 23} }, { 2,  3 } },
    { &Images::Bid_Bottom, 41, 38,  0,  1,  5, 20,  1, 26, 25, { {36, 38}, {38, 38}, {37, 38}, {34, 38}, {52, 38} }, { -2, -3 } },
    { &Images::Bid_Left,    7, 16,  5,  6, -1,  1,  6,  6,  0, { { 9, 11}, { 9, 13}, { 9, 12}, { 9,  9}, { 9, 23} }, { -2, -3 } },
    { &Images::Bid_Top,    41,  5,  0,  1,  5, 20,  1, 26, 25, { {64,  5}, {61,  5}, {63,  5}, {66,  5}, {52,  5} }, { 2,  1 } },
};

void renderBids(uint8_t currentPlane) {

    uint8_t dealer = gameRound.getDealer_Idx();

    for (uint8_t p = 0; p < 4; p++) {

        const BidSeat &seat = BidSeats[p];
        Bid &bid = gameRound.getBid(p);
        uint8_t type = static_cast<uint8_t>(bid.getBidType());
        if (type > 4) continue;

        int8_t level = bid.getLevel() - 6;
        int16_t frame = -1;

        switch (bid.getBidType()) {
            case BidType::Suit:         frame = seat.suitBase + seat.suitPerLevel * level + seat.perSuit * static_cast<uint8_t>(bid.getSuit()); break;
            case BidType::No_Trumps:    frame = seat.ntBase + seat.ntPerLevel * level; break;
            case BidType::Pass:         frame = seat.pass; break;
            case BidType::Misere:       frame = seat.misere; break;
            default:                    break;
        }

        if (frame >= 0) drawFrame(seat.x, seat.y + seatOffset(p), *seat.sheet, frame);

        if (p == dealer) {

            int16_t x = seat.chip[type][0], y = seat.chip[type][1];

            if (level == 4 && (type == 1 || type == 2)) {
                if (p & 1) x += seat.ten[type - 1];         // you and the top player: along
                else y += seat.ten[type - 1];               // the sides: down
            }

            drawFrame(x, y + seatOffset(p), Images::Dealer, 0);

        }

    }

}


void renderTableCards(uint8_t currentPlane, uint8_t winningHand) {

    renderTableCards(currentPlane, winningHand, 0);

}


void renderTableCards(uint8_t currentPlane, uint8_t winningHand, uint8_t y) {

    // Drawn top, left, right, bottom so they overlap the way they were laid;
    // the hand's winner flashes.
    struct TableCard { const Sheet *sheet; uint8_t x, y, player; };
    static const TableCard TableCards[4] = {
        { &Images::Cards_Bottom, 38,  9, 3 },
        { &Images::Cards_Bottom, 49, 19, 1 },
        { &Images::Cards_Right,  60, 12, 0 },
        { &Images::Cards_Left,   19, 21, 2 },
    };

    for (const TableCard &t : TableCards) {

        if (winningHand == t.player && !game.getFrameCount(48)) continue;

        Card *card = gameRound.getHand(t.player);
        if (card->getRank() == Rank::None) continue;

        SpritesU::drawPlusMaskFX(t.x, y + t.y + Layout::Middle, *t.sheet, card->getCardIndex() + currentPlane);

    }

}

void renderHUD(uint8_t currentPlane, bool displayCard, bool displayWinningBid) {

    // The column, full height: HUD_Top and HUD_Bottom are drawn over it, and
    // its left edge carries their border down between them.
    gfx_fillRect(Layout::Hud_X, 0, Layout::Hud_W, 128, Colour::Black);

    if (!displayWinningBid) {

        renderHUD_Top(currentPlane, displayCard ? 0 : 3, false, false);
        renderHUD_Bottom(currentPlane, 6, true, true);

    }
    else {

        // At the end of a hand, round or game the team that took the hand
        // (top) and, after the hand, the team that won the bid (bottom)
        // flash: every other 48 frames only their score shows.
        bool flash = gameState >= GameState::Play_EndOfHand && gameState <= GameState::Play_EndOfGame && !game.getFrameCount(48);

        if (flash) {
            bool yours = gameRound.getWinningHand() == 1 || gameRound.getWinningHand() == 3;
            renderHUD_Top(currentPlane, yours ? 9 : 12, !yours, yours);
        }
        else {
            renderHUD_Top(currentPlane, 6, true, true);
        }

        if (flash && gameState != GameState::Play_EndOfHand) {
            bool yours = gameRound.getWinningBid_Team() == Constants::HumanTeam;
            renderHUD_Bottom(currentPlane, yours ? 9 : 12, !yours, yours);
        }
        else {
            renderHUD_Bottom(currentPlane, 6, true, true);
        }

        SpritesU::drawOverwriteFX(Layout::Hud_X + 2, Layout::Hud_Bid_Y, Images::Bid_Result_Narrow, (gameRound.getHighestBid().getImageIndex() * 3) + currentPlane);

    }

    renderBidHistory();

    // The line between the table and the scores, top to bottom, drawn last so
    // it is one colour all the way down (the HUD pictures' own border stops
    // short of the bottom row, and is blue in the deck's frame).
    gfx_fillRect(Layout::Hud_X + 1, 0, 1, 128, Colour::DarkGrey);

}

// The last five hands' winning bids, newest first, in dark grey: with a dark
// red line behind them if they went down.
void renderBidHistory() {

    static const uint8_t Previous[16] = {
        Colour::Black, Colour::White, Colour::DarkGrey, Colour::DarkGrey,
        Colour::FeltDark, Colour::Felt, Colour::FeltLight, Colour::Red,
        Colour::DarkRed, Colour::Gold, Colour::Navy, Colour::Blue,
        Colour::Cream, Colour::Orange, Colour::Brown, 15,
    };

    text35(Layout::Hud_X + 3, Layout::Hud_History_Y, "BIDS", Colour::DarkGrey);

    for (uint8_t i = 0; i < 5; i++) {

        uint8_t h = bidHistory[i];
        if (h == Constants::NoBid) break;

        int16_t y = Layout::Hud_History_Y + 8 + i * Layout::Hud_History_Step;
        drawFrame(Layout::Hud_X + 2, y, Images::Bid_Result_Narrow, h & 0x1F, Previous);
        // Gone down: a dark red line behind the bid, in its black between the
        // letters.
        if (!(h & 0x40)) {
            for (int16_t x = Layout::Hud_X + 4; x < 128; x++) {
                if (gfx_getPixel(x, y + 3) == Colour::Black) gfx_pixel(x, y + 3, Colour::DarkRed);
            }
        }

    }

}

void renderHUD_Top(uint8_t currentPlane, uint8_t backgroundIdx, bool showTeam0, bool showTeam1) {

    backgroundIdx = backgroundIdx + (backgroundIdx >= 6 ? gameRound.getFirstPlayer_Idx() * 9 : 0);
    SpritesU::drawOverwriteFX(Layout::Hud_X, Layout::Hud_Y, Images::HUD_Top, backgroundIdx + currentPlane);
    if (showTeam0)    SpritesU::drawOverwriteFX(Layout::Hud_X + 13, Layout::Hud_Y + 8, Images::HUD_Trick_Score, (gameRound.getTeam_TrickCount(1) * 3) + currentPlane);
    if (showTeam1)    SpritesU::drawOverwriteFX(Layout::Hud_X + 13, Layout::Hud_Y + 15, Images::HUD_Trick_Score, (gameRound.getTeam_TrickCount(0) * 3) + currentPlane);

}


// A team's score in the HUD, as the Arduboy's HUD_Game_Score pictures showed
// it (kept in art/unused): three figures, the last always 0 (scores go in
// tens), up to 990; a minus sign before them when it is below 0.
void renderScore(int16_t x, int16_t y, int16_t score) {

    uint16_t tens = abs(score) / 10;
    if (tens > 99) tens = 99;

    gfx_fillRect(x, y, 14, 8, Colour::Black);

    if (score < 0) {
        drawFrame(x, y, Images::HUD_Digits, 10);
        x++;
    }

    drawFrame(x + 2, y, Images::HUD_Digits, tens / 10);
    drawFrame(x + 6, y, Images::HUD_Digits, tens % 10);
    drawFrame(x + 10, y, Images::HUD_Digits, 0);

}

void renderHUD_Bottom(uint8_t currentPlane, uint8_t backgroundIdx, bool showTeam0, bool showTeam1) {

    if (backgroundIdx >= 6) {
        backgroundIdx = backgroundIdx + (gameRound.getWinningBid_Idx() == 255 ? 4 * 9 : gameRound.getWinningBid_Idx() * 9);
    }

    SpritesU::drawOverwriteFX(Layout::Hud_X, Layout::Hud_Score_Y, Images::HUD_Bottom, backgroundIdx + currentPlane);

    if (showTeam0) renderScore(Layout::Hud_X + 9, Layout::Hud_Score_Y + 19, gameRound.getScore(1));
    if (showTeam1) renderScore(Layout::Hud_X + 9, Layout::Hud_Score_Y + 26, gameRound.getScore(0));

}
