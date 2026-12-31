# The card table

`data/cards.txt` holds every card, one line each. `tools/gen.py` puts the file into the game when you build. An unknown word stops the game at the start and names the card, so a typing mistake is found at once.

    name|cost|types and subtypes|power/toughness|keywords|script|text

    Serra Angel|3WW|C Angel|4/4|fly vigil||Attacking does not cause Serra Angel to tap.
    Lightning Bolt|R|I|||do dmg 3 any|3 damage to any target.
    Prodigal Sorcerer|2U|C Wizard|1/1||T: dmg 1 any|Tap: 1 damage to any target.

## Types

`C` creature, `A` artifact, `E` enchantment, `I` instant, `S` sorcery, `L` land. They combine: `AC` is an artifact creature. An enchantment that sits on something says on what: `E+c` creature, `E+l` land, `E+a` artifact.

A token is a card with the keyword `token`. No deck can hold it.

## Script

Statements are separated by `;`. Most of them are an effect, a number and a target.

| Statement | Meaning | Example |
|---|---|---|
| `do EFFECT N TARGET` | When the spell resolves | `do pump 3/3 cre` |
| `COST: EFFECT N TARGET` | An ability | `R: pump 1/0 self` |
| `up WHO EFFECT N TARGET` | Each upkeep; `me`, `each` or `host` say whose | `up host dmg 1` |
| `up WHO pay COST EFFECT ...` | The same, unless you pay | `up me pay U sacself 0` |
| `up WHO may COST EFFECT ...` | Only if you pay | `up host may WW life 1` |
| `on EVENT EFFECT N TARGET` | When something happens: `enter`, `dies`, `atk`, `hitp`, ... | |
| `& EFFECT N TARGET` | One more effect of the statement before | |
| `a P/T KEYWORDS` | What an aura gives to its creature | `a 1/2` |
| `s TAG` | A rule of its own, written in the code | `s castle` |

**Costs** are mana (`2R`) and signs: `T` tap, `!` give it up, `-` take off a counter, `@` once a turn, `l` and a digit for life. The rarer signs are in `flags()` in `src/game.c`.

**Numbers** can be letters: `X`, `M` the target's mana value, `K` the target's hand, `N` the counters here, `P` the power here, `S` what was given up.

**Targets** can be narrowed with dots: `cre.fly.opp` is a flying creature of the opponent.

`all` before the effect takes everything that fits, and `pick2` lets the player pick two.

## The words

`src/game.h` lists every word: `KWS` keywords, `OPS` effects, `TGTS` targets, `FLTS` the words after a dot, `EVS` events, `TAGS` the rules of their own.

## A new card

1. Write its line. If the words are enough, that is all.
2. If not, add a word to `OPS` in `src/game.h` and its effect to `src/ops.inc`.
3. Give the effect a value in `score()` in `src/ai.c`, so the computer knows when to use it.
4. Build, then run `tools/soak.sh` and `tools/monkey.sh`.
