# The time rift

A game mode of its own, chosen beside New Game: a run through four ages by paths that part and meet. It is not the
original's. It stands on the battle arena ([ARENA.md](ARENA.md)) and like that one keeps to itself: its file is
`rift.sav`, and it writes to none of the story's saves, autosaves, quick saves or the bestiary.

## A run

- Crono begins alone at level 1, like everybody who joins, with his first technique, little gear and a few Tonics.
- Each age is a map of nine steps and a boss, three to five nodes to a step. Most nodes lead to two or three of the next
  step, of different kinds; ways part and meet but never cross. Six steps are in view, left and right look ahead; what
  the node under the hand can lead to is bright, the rest dim. The window below tells what waits there, who the enemies
  are, and what comes next.
- Below the map, behind the nodes: Equip (the game's own menu: equipment, items, techniques; yellow when the bag holds
  something better), Skills (figures, gear, skills and powers) and More (save and quit, end the run). The menu button
  opens the same menu. Camps and shops lead to it too, and gear that is chosen can be put on at once.
- What happens on the way, and a camp, is shown on a small stage (`rift/rift_scene.c`) with the game's own figures. Texts and
  effects are in `rift/rift_events.c`, the look of each stage in `scenes[]`, in the same order.
- Every other page is made in the same way, from one set of brushes (`rift/rift_paint.c`: the large letters in any colour,
  figures, stages, light, rules and bands): the lobby at the time gate, the crystals and the team (`rift/rift_home.c`);
  the cards, which lie side by side (left and right choose one, down goes to drawing again or taking nothing), gear, the
  shop, and skills and powers (`rift/rift_finds.c`); the battle's name, rising again and the end (`rift/rift_scene.c`).
  The map and its menu are in `rift/rift_screen.c`. On the page of the team left and right choose, too; who is locked can
  be looked at.
- The run is saved whenever the map comes up. A node that was left in the middle is done again, with the same chances.
- Beaten, or behind the fourth boss, the run ends and is paid in Time Crystals.

| Node | What it does |
| --- | --- |
| Battle | Money and experience |
| Elite (skull) | Harder; choose a better upgrade afterwards |
| Shrine (crystal) | Choose one of three upgrades |
| Event (?) | One of 14, with choices that say what they cost and how likely they are |
| Shop | Goods, an upgrade for money, healing |
| Campfire | Rest (60%), train (a level) or study (a skill). Always the step before the boss |
| Treasure | Choose one of three things. Always the fifth step |

## Upgrades

They last for the run (`rift_cards.c`):

- **Figures**: Power, Magic, Speed, Stamina, Hit, Evade, Magic defense, most HP or MP of one character.
- **Skills**: any of the 56 techniques that one character has alone, for anybody, up to eight each. Later ages bring the
  stronger ones. Double and triple techniques are there when those who do them have found the techniques they need.
- **Powers** for everybody: healing after battles, more damage, more money, and so on.

Technique points teach nothing here.

## What stays

Crystals: one for each step and battle, three for an elite, ten for a boss, 25 for the end, and those found on the way. They
buy the six other characters, a second and a third place in the party (the second comes first: it opens the
characters), and gifts for every run (`rift_gifts.c`).

## For who changes it

- `arena_on()` is true in the rift too, so all that keeps the arena apart from the story holds. `rift_on()` is asked where
  the two differ.
- `technique_doer()` (`battle/tech_lists.c`) says who does a part of a technique. In the rift one of a single character's
  is done by whoever has it. All 7 characters were tried with all 56; none stops the battle. Life and Life 2 are not
  offered to one who is alone.
- The limits of an enemy's blows and defence are the arena's (ARENA.md, "The enemies").
- Each age has five to ten bosses, `bosses[]` in `rift.c`, with the hit points and blows that each needs here; one is
  drawn by chance. A boss of two parts (Zombor, the Mutants, Lavos Spawn) has its second part in the place among the
  enemies that its script asks for. Some were tried and are none here: the Mammon Machine and Guardian have no figure,
  Great Ozzie alone does nothing, Flea Plus alone and the Blue and Red Beasts run away, Ozzie hides in his ice, Mother
  Brain and Spekkio beat nearly every team, and Lavos himself does not fight. Enemies are fewer and weaker for one or two members,
  and bosses more so (`rift_life_percent`, `rift_damage_percent`).
