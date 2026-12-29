# The Battle Arena

A second way to play, chosen beside "New Game" on the screen with the saved games. The story is not touched by it.

- Three of the seven characters begin at level 5 with 600 G, little gear and one technique each.
- Wave after wave of enemies comes, each a little stronger. Every fifth has a boss; after twelve bosses they come again,
  stronger. The place changes after each boss.
- The page between the waves shows who comes next.
- Between the waves: the shop (gear only, better with the waves; what heals comes from the enemies; a piece costs so many
  tenths of what the wave it comes with brings in, `arena_shop.c`), the main menu, rest for money, and save and quit.
- "How to play" in the lobby explains all this in six short pages (`rift/rift_help.c`).
- A lost battle ends the run. The best wave and its team stay on record.

## Its save

`arena.sav` holds the record and one run, which is kept before and after every wave. In the arena nothing else is
written: no saved game, quick save, autosave or bestiary page. A quick save of the story can be loaded from there.

## How it is made (`native/ct/src/arena/`)

| File | What it does |
| --- | --- |
| `arena.c` | the course from page to page and from wave to wave |
| `arena_script.c` | the places, and a script of its own for them: the party and the wave's enemies |
| `arena_waves.c` | which enemies come, how strong they are, what they bring |
| `arena_team.c`, `arena_shop.c` | the new team; the wares and their prices |
| `data/arena_weapons.c` | weapons of the arena's own, under numbers no item of the original has, for those whom the story gives few |
| `arena_screen.c`, `arena_file.c` | the pages, painted with the same brushes as the rift's (`rift/rift_paint.h`); the save |

The game asks `arena_on()` where the arena differs. Battles, shop and menus are the game's own.

## The enemies

The lists in `arena_waves.c` have only enemies that were fought there and fight as they should away from their own
places. Left out are those that run away or never end an action (Cybot, in groups), and those that weapons hardly hurt
(Heckran, Nizbel, Gigasaur, Juggler and others), as not every team has magic or lightning.

What keeps a fight fair, here and in the rift:

- `arena_hardest_blow()`: no blow of an enemy's takes more than 45 percent of all of one's hit points.
- `arena_defence()`: an enemy's defence against blows counts for 160 at the most, whatever its script makes it.
- `arena_heavy()`: those who beat whole teams in groups come one at a time, and in the rift only against three.
- `bosses[]`: each boss has the hit points, and Golem the blows, that make him two to four minutes long for a team of his wave.
