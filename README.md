# AUS 500 for CHGame

Australian 500 is a trick-taking card game for four players in two teams. Players bid the number of tricks they will take and the trump suit, or Misère, or No Trumps. The winning bidder takes the kitty and discards three cards. You play with the computer opposite you as your partner against the other two. The first team to 500 wins, and a team that falls to −500 loses.

This is Press Play On Tape's Arduboy FX game, ported to CHGame. The Arduboy project is kept unchanged in [original/](original/).

## Controls

| Button | Menus | Playing |
|---|---|---|
| LEFT / RIGHT | On the title: Player Assist on or off | Move along your hand. Bidding: move between the number, the suit and Bid. Joker in No Trumps: choose its suit |
| UP / DOWN | | Bidding: change the number or the suit, or choose Pass or Misère. Kitty: UP picks a card to discard, DOWN puts it back |
| A | Deal | Play the card, make the bid, discard the three kitty cards, continue |
| START | Hold for 3 s to go back to the CHGame menu | Same |

With **Player Assist** on (it starts on), the computer suggests a bid and a card, as the Arduboy version did.

## Screen layout

The Arduboy's screen is 128 × 64 and CHGame's is 128 × 128, so the game keeps its across positions and spreads the table down the taller screen:

- **Top:** your partner's hand as full-size card backs (`Cards_Top`), 4 px from the top edge (as your hand is from the bottom), with their bid bubble and dealer chip below it.
- **Middle:** the two opponents at the sides, the trick in the centre, and the bidding, kitty and result panels, centred on the screen (39 px down).
- **Bottom:** your hand, 53 px down, with the selected card raised. With the kitty (more than 10 cards) the cards close up so they stay clear of the scores.
- **Right edge:** the scores, a column the full height of the screen. At the top are the tricks (and the deck being dealt), then the winning bid, then the game score. Below them, under **BIDS**, are the winning bids of the last five hands, newest first. They are dark grey, and a bid that went down has a dark red line behind it. The list starts empty with each new game.

Every offset is in [src/utils/Layout.h](src/utils/Layout.h).

## Title screen

New for CHGame. A card table under a lamp, framed in gold: "AUSTRALIAN" over the gold 500, the four suits on a plaque, and the five best cards in a hand with hearts as trumps (King and Ace of hearts, the Left and Right Bowers and the Joker). The hand rises and fans open, and a glint runs across the 500 every few seconds. Player Assist is set on this screen, so the Arduboy's separate "Player assist?" screen is gone.

The 500 is `art/Titles/Title_500.png`. The cards are the game's own (`Cards_Bottom`), turned and drawn half as big again by the CHGame library. Everything else is drawn in code, and its places are at the top of [src/game/Title.hpp](src/game/Title.hpp).

**Smoothed cards.** Once the hand is open, it is smoothed: the black lines (the cards' borders, ranks and black suits) and the edges where a card meets the felt, its shadow or the card under it are drawn in in-between shades. Two things make that possible:

- The title has its own palette (`Palettes::Title`): the game's, with four colours the title never shows (dark red, navy, blue and brown) swapped for blends (pink, and felt-to-white in three steps). Pictures named `Title_*` are made in it. `art/palette/Aus500_Title.clr` (and `.ase`, `.gpl`) hold it for your editor.
- `art/Titles/Title_Fan.png` holds just the smoothed edge pixels, drawn over the turned cards. `python3 scripts/make_title_fan.py` makes it: it draws the open hand 16 times a pixel, averages, and keeps the pixels that differ from what the library draws. Run it again (then `make_art.py`) after changing the cards or the hand's places. The title's palette turns navy, blue, brown and dark red into felt blends, so the title draws the cards with blue, navy and brown as black and dark red as red (`Title::Cards`, and `CARD_MAP` in the script). That keeps the Joker's blue symbol black there. The red pips and letters are not smoothed; that would cost more flash than there is.

While the hand moves, the cards are drawn as turned, without smoothing: it would be too slow to do every frame, and moving edges hide it.

## Art

Every image is a PNG in [art/](art/), at the size it is drawn. A name ending in `_WxH` (such as `Cards_Bottom_18x24.png`) is a sheet of frames that size, read left to right and then top to bottom. Edit the images with any paint program, then rebuild the image data:

```
python3 scripts/make_art.py
```

This writes [src/images/Sprites.h](src/images/Sprites.h), [Sprites.cpp](src/images/Sprites.cpp) and [Palette.h](src/images/Palette.h), plus `art/sheet.png` (every frame, 2×) so you can check the result. It prints each sheet's size. The art is about 19.2 KB, and the game has only about 600 B of flash to spare (see Building), so check the totals when you add detail.

- **Transparency:** magenta (#FF00FF) is see-through. Fully transparent pixels work too.
- **Colours:** the game has 15 colours plus clear (the title has its own set; see Title screen): black, white, two greys, three felt greens, red, dark red, gold, navy, blue, cream, orange and brown. Any other colour becomes the nearest of those. To pick them in an editor, use `art/palette/Aus500.clr` (the Mac colour picker: Colour Palettes tab, menu > Open..., or copy it to `~/Library/Colors`), `Aus500.ase` (Photoshop, Aseprite, Affinity, Pixelmator) or `Aus500.gpl` (GIMP, Krita). `Aus500_Splash.*` hold the splash colours. The colours are `PAL` in [scripts/palette.py](scripts/palette.py). If you change them, run `python3 scripts/make_swatches.py` to remake the swatch files.
- **Splash screen:** the `art/Splash/` images and the splash's animation are Regicide's (Regicide_CH). They have their own palette, `SPLASH_PAL`.
- **Cards:** red suits are drawn red and black suits black. The greyed cards that can't be played are not separate art. The game draws `Cards_Bottom` with a dimming colour map (`Palettes::Dim`), so a card is only drawn once.
- **The Joker** is always the first card in the card sheets. Frames 44 onwards (the Arduboy's suited Jokers) are left empty, to save flash; the sheets as they were are in `art/unused/Cards/Before_Unused_Frames_Cleared/`.
- **Your partner's hand:** `Cards/Cards_Top_70x22.png` draws 1 to 10 card backs, each centred. The build keeps only two cards from it: the first card, and the next card where it lies over the one before (the last card of the 3-card frame). The game lays them 6 px apart the same way. `make_art.py` checks every frame against that layout and says which pixels differ. Your frames for 2, 4, 6, 8 and 10 cards leave each card's bottom-left corner clear, where the odd counts draw it dark, so those frames are drawn with it dark, one pixel per card. All 10 frames as drawn would have cost about 6 KB, which the game doesn't have.
- **Side hands:** `Hand_Left_5x40.png` and `Hand_Right_5x40.png` hold 0 to 10 cards. The Arduboy's second row of frames was never used, so it has been removed to save flash; the sheets as they were are in `art/unused/Cards/Before_Second_Row_Removed/`.
- **Scores:** `HUD/HUD_Digits_3x5.png` holds the digits 0–9 and a minus sign. The Arduboy had a 200-frame picture of every score.
- **The dealt card** is one picture, `Deal_Card`, turned by the CHGame library as it flies out. The Arduboy had 36 frames.
- **Size:** frames are stored trimmed. A frame that differs only a little from an earlier one is stored as a patch on it, and repeated frames are stored once.
- **art/unused/** holds the Arduboy images the port doesn't use (the 200 score frames, the turning and flipping card frames, the grey cards, the backups). They are kept for reference and are not built.
- **From scratch:** `python3 scripts/convert_arduboy_art.py` remade the colour PNGs from the greyscale ones in `original/`. It doesn't overwrite a PNG you have edited unless you name it or give `--force`.

## Sound

The Arduboy version had no sound (its `music/` folder came with the template and is never played), so this one has none either.

## Changes from the Arduboy version

- **"YOU WON" after a loss:** the end of the game showed YOU WON when your team fell to −500. The check was `<= 500` instead of `<= -500`. It now shows YOU LOST.
- **Following suit:** the computer's card choice (and the card Player Assist suggests) could break the rules by playing a trump while still holding the suit that was led, which then stuck the game on an illegal card. Every computer card is now checked: a player who holds the suit that was led plays the lowest of it.
- **No Trumps:** with no trumps, the check for whether a player could follow suit read past the end of its table (suit 255). It now answers no.
- **Player Assist bid:** with assist on, the suggested bid was written straight into your bid, so a new hand showed your bubble as PASS (or the suggestion) before you had bid. The suggestion now only sets up the bid panel, and a suggested No Trumps bid is now shown there too.
- **Side hands with the kitty:** a side player holding the kitty (11 to 13 cards) was briefly drawn as 1 to 3 cards. Side hands now show at most 10.
- **Missing cases:** two scoring functions could end without returning a value, and a bid's picture had no default. They now return "no winner", 0 and the Pass picture.
- **Greyscale → colour:** the four ArduboyG greys became the felt table, white cards with red and black suits, a navy card back, gold lettering and cream bid bubbles.

## Building

Open `Aus500_CH.ino` in the Arduino IDE with the CHGame board package, then choose board Rev0 or Rev1. Or, without the IDE:

```
sh scripts/build.sh            # both boards; or rev0 / rev1
```

This uses the board package's own compiler and settings. It writes `build/rev0/Aus500_CH.bin` and `build/rev1/Aus500_CH.bin`. A build uses about 50.3 KB of the 50.9 KB of flash, about 19.2 KB of it art. About 15 KB is the CHGame core's own (printf, strtod and soft-float, which the core links in whole). The build uses 13 KB of the 18.4 KB of RAM.

To pack both into `build/Aus500_CH.chgame` for the SD card menu:

```
python3 scripts/make_chgame.py
```

The menu's name, description and button list are in [chgame.json](chgame.json), and its picture is [docs/cart.png](docs/cart.png). The Arduboy original had no LICENSE file. If you add one at the top of the sketch, `make_chgame.py` includes it in the package.

## Testing on a computer

```
sh scripts/host_test/run.sh        # 3 games; or give the number
```

This plays the game on a Mac with stand-ins for the CHGame library, in about two minutes. An autopilot goes through the splash, the title and Player Assist, then plays whole games: with assist on, and the last one with it off. It checks that every card the computer plays follows suit, and stops on any undefined behaviour. It saves a frame of each screen and step to `scripts/host_test/shots/`. `python3 scripts/make_cart.py` remakes `docs/cart.png` from the title screen's frame. `TITLE_ONLY=1 sh scripts/host_test/run.sh 1` stops at the title, for a quick look at it.
