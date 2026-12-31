<p align="center"><img src="docs/title.png" width="640" alt="ShandalarGodotDX: a red dragon breathes fire under the title"></p>

# ShandalarGodotDX

A small, plain, fast Shandalar for handheld consoles. It is the pocket sibling of [ShandalarGodot](https://github.com/b0realis/ShandalarGodot), written anew in plain C, and it is made for the Miyoo Mini and Miyoo Mini Plus and runs on a PC too. The screen is 320 x 240, shown at exactly double size.

There are four things on the title screen:

- **Shandalar**: walk an island, meet mages, duel them for cards, visit 14 towns, take five castles, and face Arzakon.
- **Duel**: one duel against a mage, at three levels.
- **Deck Builder**: three decks out of all the cards.
- **Exit**

It has the 897 cards of the 1997 game: the basic set, Fourth Edition, Arabian Nights, Antiquities, Legends, The Dark, the twelve Astral cards and the promotional cards.

| Duel | Island | Map |
|---|---|---|
| ![A duel](docs/duel.png) | ![The island](docs/island.png) | ![The map](docs/map.png) |

The look follows the 1997 game and ShandalarGodot: stone tables with the mana signs, a strip of phase signs, the swirl on a creature that just arrived. Every picture is drawn anew by the scripts in `tools`; nothing comes from the old game.

## Put it on a Miyoo Mini (Onion)

1. Build it (see below), then copy the folder `build/miyoo/App/ShandalarGodotDX` to the `App` folder of your memory card.
2. Put the card back and open Apps on the Miyoo. Choose ShandalarGodotDX.

The Miyoo version has not been tried on a real Miyoo yet. If the picture is upside down, change `DX_HOME=.` to `DX_TURN=0 DX_HOME=.` in `launch.sh`.

Your adventure and your decks are saved in that same folder. To update, copy the new files over the old ones and your saves stay.

## Buttons

| Button | In a duel | On the island | In the deck builder |
|---|---|---|---|
| D-pad | Choose a card | Walk | Choose a card |
| A | Play, use, choose | Enter a town | Add one |
| B | Back, cancel | | Remove one |
| X | Read the card | Map | Read the card |
| Y | Go on: attack, end the turn | Your deck | Next color |
| L, R | Up and down a row | | Page |
| Select | Large card on or off | | Next color |
| Start | Menu | Menu | Menu |

Menu (the button in the middle) saves and leaves. If you switch off in the middle of a duel, that duel never happened.

On a PC: arrow keys, Z or Enter is A, X or Backspace is B, A is X, S or Space is Y, Q and W are L and R, Tab is Select, Esc is Start, F is full screen.

## What is simpler than on paper

The rules follow the 1997 game: there is mana burn, and you may draw a new hand once, if it has no land or only land. To stay small, some things are simpler:

- Mana is paid for you, from the lands that leave you the most choice.
- Fireball has one target.
- Damage among several blockers is shared out for you, in order.
- A band has two creatures, and "bands with other legends" is plain banding.
- Illusionary Mask puts the creature into play face up.
- Guardian Angel has no later payments.
- A card that leaves play for a while (Oubliette, Tawnos's Coffin) drops its enchantments and counters.
- The computer never puts about 75 very special cards into its decks. You can play them all.

## Pictures

The game comes without card pictures: they belong to their artists. Until you add them, every card shows its color and its first letter.

To get them, run this once on a computer with Python 3 and Pillow (`python3 -m pip install pillow`), in the folder of the game:

    python3 get_pictures.py

It downloads the 897 pictures from [Scryfall](https://scryfall.com) (about 90 MB, a few minutes) and makes `art.bin` (6 MB) next to the game. For the Miyoo you can run it right in `App/ShandalarGodotDX` on the memory card, or run it on the computer and copy `art.bin` there. The folder `pictures` is only needed while it works; delete it afterwards.

If you already have the pictures as `card_name.jpg` files and the source of the game, nothing is downloaded: `python3 package/get_pictures.py --from FOLDER`.

## Build it

You need Python 3 with Pillow and the X11 "misc" fonts (`xfonts-base` on Debian and Ubuntu), a C compiler and SDL2. The Miyoo version is made with [Zig](https://ziglang.org) 0.16 as the cross compiler and needs no libraries at all.

    tools/build.sh                     # PC
    ZIG=/path/to/zig tools/build.sh    # and the Miyoo version

The PC version is `build/pc/shandalargodot-dx`, the Miyoo folder is `build/miyoo/App/ShandalarGodotDX`.

## Look inside

| File | What it does |
|---|---|
| `data/cards.txt` | All the cards, one line each: see [docs/CARDS.md](docs/CARDS.md) |
| `src/game.c`, `src/ops.inc` | The rules |
| `src/ai.c` | The computer player and its decks |
| `src/table.c`, `src/deck.c`, `src/world.c`, `src/main.c` | Duel, Deck Builder, Shandalar, title |
| `src/ui.c` | Pixels, letters, windows |
| `src/plat_*.c` | One small file for each machine: see [docs/PORTING.md](docs/PORTING.md) |
| `package/get_pictures.py` | Downloads the card pictures |
| `tools/title.py` | Draws the title picture and the icon |
| `tools/look.py` | Draws the stone tables, the letters, the towns and the castles |

The checks:

- `tools/soak.sh` lets the computer play itself, with memory checking.
- `tools/monkey.sh` presses buttons at random, with memory checking.
- `tools/check.py` compares the cards with the card data of the main game.
- `src/try.c` plays each card once and prints what it changed.

## License

GPL version 3, see `LICENSE`. The fonts are the public domain "fixed" fonts of X11.

Magic: The Gathering belongs to Wizards of the Coast. This is a free fan project, not approved or supported by them.
