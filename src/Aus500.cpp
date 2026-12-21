// -----------------------------------------------------------------------------
//  Aus 500: the whole game.
//
//  The Arduboy's game was a set of .ino files sharing globals, with headers
//  that define their functions (src/entities, src/utils). Here they are one
//  file, as the Arduino IDE made them: this one, which includes the game's
//  parts in src/game/*.hpp. The rules and the computer players
//  (src/entities) are the original's.
// -----------------------------------------------------------------------------

#include "Aus500.h"
#include "platform/Platform.h"
#include "utils/Enums.h"
#include "utils/Constants.h"
#include "utils/Utils.h"
#include "utils/Layout.h"
#include "entities/BidInput.h"
#include "entities/Card.h"
#include "entities/Deck.h"
#include "entities/Bid.h"
#include "entities/GameRound.h"
#include "entities/Player.h"
#include "entities/Game.h"
#include "images/Palette.h"

GameRound gameRound;
Game game;

uint8_t winningBidIdx;
uint8_t playerCurrentlyBidding;

#ifndef DEBUG_TITLE
GameState gameState = GameState::SplashScreen_Start;
#else
GameState gameState = GameState::Title_Init;
#endif

uint8_t titleCounter = 0;
uint8_t jokerIndex = 0;
uint8_t selectedCard = 0;
uint8_t kittyHighlight = 0;
uint8_t endOfGame_Y = 0;

DealPhysics dealPhysics;
BidInput bidInput;
// The HUD's list of the last hands' winning bids, newest first: each the
// bid's Bid_Result_Narrow frame, | 0x40 if it was made; Constants::NoBid
// where there is none yet.
uint8_t bidHistory[5];

bool playerAssist = true;                   // chosen on the title

// The Arduboy drew each plane in turn; here a frame is drawn once, in colour.
constexpr uint8_t currentPlane = 0;

void dealCard(uint8_t player);
void dealKitty();
void highlightSuitInHand();
void play_CardSelected();
void renderTableCards(uint8_t currentPlane, uint8_t winningHand);
void renderTableCards(uint8_t currentPlane, uint8_t winningHand, uint8_t y);
void renderHUD_Top(uint8_t currentPlane, uint8_t backgroundIdx, bool showTeam0, bool showTeam1);
void renderBidHistory();
void renderHUD_Bottom(uint8_t currentPlane, uint8_t backgroundIdx, bool showTeam0, bool showTeam1);

#include "game/Utils.hpp"
#include "game/SplashScreen.hpp"
#include "game/Title.hpp"
#include "game/Render.hpp"
#include "game/Play.hpp"


namespace Aus500 {

    void setup() {

        for (uint8_t i = 0; i < 4; i++) {
            game.players[i].setPlayerNumber(i);
            game.players[i].gameRound = &gameRound;
        }

        game.gameRound = &gameRound;
        game.setFrameCount(0);

        #ifdef DEBUG_TITLE
            pal::init(Palettes::Game);
            pal::setCycling(false);
        #endif

    }

    void loop() {

        switch (gameState) {

            case GameState::SplashScreen_Start ... GameState::SplashScreen_End:
                splashScreen();
                break;

            case GameState::Title_Init:
                title_Init();
                [[fallthrough]];

            case GameState::Title_Start ... GameState::Title_End:
                title();
                break;

            case GameState::Play_Init:
                play_Init();
                [[fallthrough]];

            case GameState::Play_Start ... GameState::Play_End:
                play();
                break;

        }

    }

}


void dealCard(uint8_t player) {

    game.players[player].addCard(game.deck.getCard());

}

void dealKitty() {

    gameRound.addKitty(game.deck.getCard());

}
