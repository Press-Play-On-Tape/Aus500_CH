#pragma once

#include <stdint.h>

// -----------------------------------------------------------------------------
//  Where things go on CHGame's 128 x 128 screen.
//
//  The Arduboy's screen was 128 x 64: the table filled it, your hand showed
//  only its top 17 rows along the bottom edge, and the scores were a column
//  on the right. Here nothing is scaled: the table keeps the Arduboy's
//  places, moved down by a seat's offset, so the table has room:
//
//    - the player opposite (3): their hand, full size card backs along the
//      top edge (the Arduboy showed only their edges), and their bid and
//      dealer chip below it, down by Top;
//    - the table's middle: the players on the left (2) and right (0), the
//      kitty, the cards played, the bidding panel and messages, down by Middle;
//    - you (1): your bid and dealer chip down by Bottom, and your hand by
//      Hand, so it is all on screen (row 100: the Arduboy's 47).
//
//  The scores are a column the full height of the screen on the right: the
//  tricks (and the deck the cards are dealt from), the bid and the game score
//  at the top, and below them the last five hands' winning bids. The title's places are in
//  src/game/Title.hpp.
// -----------------------------------------------------------------------------

namespace Layout {

    constexpr int16_t Top = 23;             // the player opposite: their bid and dealer chip
    constexpr int16_t TopHandY = 4;         // their cards (Cards_Top, 70 x 22): 4 from the top, as yours are from the bottom
    constexpr int16_t TopHand_X = 52;       // the middle of their cards
    constexpr int16_t TopHand_Step = 6;     // between their cards
    constexpr int16_t Middle = 39;          // the table's middle and the players either side: centred on row 64
    constexpr int16_t Bottom = 52;          // your bid and dealer chip: 1 px above your cards, as the top player's are 1 px below theirs
    constexpr int16_t Hand = 53;            // your hand: the Arduboy's row 47 is row 100

    constexpr int16_t HandY = 47 + Hand;    // your cards
    constexpr int16_t HandRaise = 4;        // a chosen card, raised
    constexpr int16_t Hand_X = 52;          // the middle of your hand, more than 10 cards
    constexpr int16_t Hand_Step = 7;        // between them, so 13 stay left of the scores

    constexpr int16_t Hud_X = 105;          // the scores: a column down the right edge
    constexpr int16_t Hud_Y = 0;
    constexpr int16_t Hud_W = 23;
    constexpr int16_t Hud_Bid_Y = 29;       // the winning bid, between the tricks and the score
    constexpr int16_t Hud_Score_Y = 32;     // HUD_Bottom (the game score), under HUD_Top
    constexpr int16_t Hud_History_Y = 69;   // "BIDS": the hands before's winning bids, newest first
    constexpr int16_t Hud_History_Step = 10;


    // The deck the cards are dealt from: the card back at the top of the scores.
    constexpr int16_t Deck_X = 110;
    constexpr int16_t Deck_Y = 1;

}
