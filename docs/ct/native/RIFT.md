# The time rift

A game mode of its own, chosen beside New Game: a run through four ages by paths that part and meet. It is not the
original's. It stands on the battle arena ([ARENA.md](ARENA.md)) and like that one keeps to itself: its file is
`rift.sav`, and it writes to none of the story's saves, autosaves, quick saves or the bestiary.

## A run

- Crono begins alone at level 1, like everybody who joins, with his first technique, little gear and a few Tonics.
- Each age is a map of nine steps and a boss, two to four nodes to a step. Most nodes lead to two or three of the next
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
- On every way to the boss there are at least two battles, four on most, and never more than three steps in a row without one
  (`fill_ways`, `break_quiet` in `rift/rift_map.c`). A saved run whose map was made by older rules goes on at the nearest
  node (`rift_fit_path`).
- "How to play", in the lobby and behind More, explains the mode in ten short pages (`rift/rift_help.c`, which has the
  arena's six too). Who changes a rule or a figure that it names changes it there as well.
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
- **Skills**: any of the 56 techniques that one character has alone, for anybody, up to eight each and none twice:
  Lightning 2, Ice 2, Fire 2 and Cure 2, which two characters have, count as one. A character's techniques are offered
  once that character has been unlocked with crystals: a first run finds only Crono's. The third age has the strongest
  (Luminaire, Dark Matter) as something rare, the last as something usual.
- **Double and triple techniques** go by the skills, not by the characters (`rift_combos.c`): two who know Cyclone and
  Flame Toss can do Fire Whirl, whoever they are. The five that take a stone are not in the rift. The animations were made
  for certain characters and count for each other; with others one can miss the count, and then goes on by itself
  (`free_who_missed` in `script_parts.c`).
- **Powers** for everybody: healing after battles, more damage, more money, and so on.

Technique points teach nothing here.

## What each character is like

Everybody can learn everything, so each has a passive that makes some techniques better in one hand than in another
(`rift/rift_traits.c`; all of it leaves the story and the arena as they are):

| Character | Passive | What it does |
| --- | --- | --- |
| Crono | Storm Blade | Lightning techniques do 130%. After a critical hit his next wait is half as long |
| Marle | Kind Heart | Her healing techniques give 130%, and a third of that to every other member who stands |
| Lucca | Inventor | Fire techniques do 130%. Items she uses in battle give twice the points, and their states last twice as long |
| Robo | Guardian | He is struck instead of a friend with a third of his HP or less, by what is meant for that one alone, unless he is as weak himself or cannot act. He takes 80% |
| Frog | Knight's Oath | Up to 50% more damage by the hit points he has lost, and he strikes back 40% of the time |
| Ayla | Wild Instinct | 25 in 100 more critical hits, half the MP for physical techniques, half the damage with magic |
| Magus | Dark Pact | Shadow techniques do 130%, each enemy he brings down gives 4 MP, and he gets half of any healing in battle |

The team's page and the top of the Skills page say what somebody's passive is. There and on the cards a technique that
suits him is green, one that does not is red, and the power that a card names has it counted in.

## How it scales

All in `rift/rift_scale.c`, by the step (1 to 40):

- **Techniques**: the story's figures are made for its end, so their power has a bound that rises with the steps: 14 + 0.8 a
  step for what strikes one enemy, 7 + 0.4 a step for what strikes several (a plain attack has 8). Of what is beyond it a
  fifth counts. Dark Matter does 60% at step 30 and 69% at the last. Healing techniques are bound in the same way, in
  battle and in the menu. A card says "power 60%" while a technique is held back.
- **Experience** goes by the level of the party's highest: about a level a battle, up to three and a half for who is behind
  three levels for every four steps, a quarter for who is ahead. An elite or a boss brings half as much again.
- **Usual battles** are to cost something. A party of several is outnumbered by one or two; enemies have 80, 125 or 178% of
  their hit points for one, two or three members and a little more speed, so that they get to act before they fall. Their
  blows do 100, 125 or 210% in the first age, and less of that extra in each later one, down to none in the last. Elites and bosses have figures of their own (`rift/rift.c`).
  For two and three members all of these have 4 and 8% counted in for the techniques that they do together, which is
  about what those save them.
- **Money** is a part of what the arena pays at that wave: 52, 65 or 78% for one, two or three members, less half a percent for
  each step. An elite or a boss brings half as much again.

Measured with an automatic player who chooses and fights sensibly: alone with nothing bought about a third beat the first
boss and one in thirty the second; alone with a few gifts most beat the first and a quarter the second; two or three members
with some gifts reach the third age or the last; with everything bought about half of the runs are won. One who fights at
random looks much weaker than a person does, so balance is not to be judged by him.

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
