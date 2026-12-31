# Another handheld

The game draws into one picture of 320 x 240 and asks for buttons. All that is special to a machine is one file with four functions, for example `src/plat_miyoo.c` (about 45 lines) or `src/plat_sdl.c` (about 30).

| Function | What it does |
|---|---|
| `bool pf_init(void)` | Open the screen and the buttons; false if that fails |
| `void pf_show(const uint32_t *px)` | Show 320 x 240 pixels, `0xRRGGBB`, then wait for the next frame: 30 a second |
| `int pf_keys(void)` | The buttons held now: `B_UP`, `B_A`, ... and `B_QUIT` to save and leave |
| `void pf_done(void)` | Close everything |

If the machine has SDL2, `src/plat_sdl.c` may work as it is.

## What it needs

- A screen of at least 320 x 240. Larger ones show it at a whole number of times the size.
- A D-pad, A, B, X, Y and Start. L, R and Select are handy.
- Under 1 MB for the game, and about 6 MB more with card pictures.

## Settings from outside

| Variable | Meaning |
|---|---|
| `DX_HOME` | The folder for saves, decks and `art.bin` |
| `DX_TURN=0` | Miyoo: do not turn the picture by 180 degrees |
| `DX_SEED` | A fixed start for the dice, for tests |

`src/plat_test.c` has no screen at all: it plays a list of buttons and saves pictures. Its first line shows how.
