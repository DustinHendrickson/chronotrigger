# The restored script: how it is written

Restored is the English script that players would have had in 1995 with enough room on the cartridge and no rules about
what may be said. The Japanese script says what is meant; the 1995 American script says how people sound and what
things are called; the DS version of 2008 is the first place to look for what the American one left out. Fan
translations are not used, nor remembered ones.

## Working through a list

`python3 native/ct/tools/localization.py sources` writes the three scripts side by side into `build/ct/restored/NN.txt`:
`J` Japanese, `U` American, `D` the DS version's with the established names already put in. For every text one line goes
into `native/ct/localization/NN.txt`:

    20 s                                  the American text as it is, with its lines
    18 d S                                the DS text (lines and pages are found by the program)
    47 h M s [Hard to beat.>Need much strength to beat.]        a text changed in places: h, classes, s or d, [old>new] ...
    79 x A {Robo}: Th-this liquid... / It contains far too many impurities!          written anew
    16 =15                                the same decision as another text of this list
    227 x S Strong one become chief. ...  # muchin puripuri: plump, not muscles      a reason, behind two blanks and #

- Classes, one or more and then without a blank (`RM`), whenever it is not plain `s`: `S` attraction, anatomy, bodily humour; `A` alcohol; `R` religion
  and the supernatural; `P` harsh language, threats, insults; `V` violence and death; `M` meaning that was missing; `T` a
  wrong translation put right; `N` voice and nuance; `F` form only. A `d` that says the same as `s` needs `N` or nothing.
- Every number has its own line. What is marked `the same as` gets `=`.
- In a text: ` / ` begins a new line, `{page}` waits for the button and begins a new page, `{on}` a new page without the
  button. Otherwise lines and pages are made by the program: a window has 4 lines of about 34 letters, and a longer text
  is split between two sentences. Do not count letters; keep sentences under three lines.
- Names the player can change stay in braces: {Crono} {Marle} {Lucca} {Robo} {Frog} {Ayla} {Magus} {Epoch}, {crono} (a
  friend's or Ayla's way to say it), {marle}, {first} {second} {third} (who stands there in the party). Inserts such as
  {item} {8} {16} {24} stay, in the same order as in `U`.
- A speaker's label is in capitals, as `U` has it: `MOM:`, `KNIGHT CAPTAIN:`. Who has none in `U` gets none.
- A choice: the question, then each answer behind ` * `: `Drink up! * Okay. * No.` As many answers as `U` has.
- `{middle} ` in front of a new text (`x`) sets each of its lines in the middle: inscriptions, notices.
- `{wait 12}` pauses. Where `U` ends with `{wait N}{wait 0}` the window closes by itself in the middle of a scene: keep
  a wait like it (`{wait 12}{wait 0}`), longer for a longer text, and `{on}` instead of `{page}`.
- Letters there are: A-Z a-z 0-9 ! ? / " : & ( ) ' . , = - + % # ♪ ♡ ∞ ... -- (the long dash: interrupted) ~ (drawn out). No asterisk,
  semicolon or accents.
- Notices in the middle of the window (`You got ...!`), counters, menus and credits: `s`, unless something is wrong.

`python3 native/ct/tools/localization.py check NN` must say `0 wrong`; `show NN 10 40` shows texts as they come out.

## Choosing

Read a scene as a whole, with who is present, then decide each text. Ask in this order:

1. Does `U` say what `J` says, in the character's voice, with its force and its joke? Then `s`. A line from 1995 is not
   replaced because another is newer or more literal. Most short lines are `s`.
2. Does `U` leave out, soften, blur or mistranslate something, and `D` has it, naturally and in the right voice? Then `d`.
3. Is one of them nearly right? `h`.
4. Neither? `x`, from the Japanese, to sound like its neighbours: short, lively, readable aloud.

Every sentence of `J` that says something has to arrive. Nothing that `J` does not say is added: `D` often embroiders,
above all with {Robo} and with villains. Keep what `J` leaves open open. Do not explain jokes; keep an American joke that
does the scene's work. Watch for `U` capitals used for shouting: fine where they are funny, not to be added.

Restore wherever the Japanese has it, without weakening or heightening: attraction, flirting, bodies, breastfeeding;
酒, bars, drunkenness, hangovers (never soda, soup, food, unless the Japanese is about food; not "sake": drink, liquor,
wine, ale, booze, by place and speaker); gods, prayer, heaven and hell, souls, demons, the dead; killing and dying said
plainly; insults, threats and curses (くそ, ちくしょう: "Damn!", "Damn it!"; バカ: fool, idiot; きさま: "you wretch",
"cur" or simply the tone). No modern slang, no swearing for its own sake.

## Voices

- **{Frog}** always speaks his Shakespearean English, though the Japanese does not (`D` has dropped it: seldom use it as it
  is). Grammatical: thou art, thou hast, thou dost, thy, thine before a vowel, ye for several; he hath, it doth. "Hath" and
  "doth" never with I or we. Honour, dignity, dry humour, real anger and grief; the rough 俺 of the Japanese is the heat
  underneath. Not every word an old one. **GLENN**, before the curse, speaks plainly and gently, as in `U`.
- **{Ayla}** and Ioka: short, direct, no articles, few verb forms. Blunt, warm, uninhibited, perceptive; never cute.
- **{Lucca}**: quick, dry, sure of herself, delighted by machines, flustered when it gets personal.
- **{Marle}**: warm, impulsive, rebellious, honest, funny.
- **{Robo}**: polite, exact, simple sentences. `D` inflates him: prefer `s` when it says the same. He grows more human.
- **{Magus}**: cold, sardonic, few words, no archaisms; contempt, and under it Schala. JANUS: a rude, sad child.
- **Schala**: gentle, formal. **QUEEN ZEAL**: imperious, then mad. **DALTON**: a vain braggart. **OZZIE**: a pompous coward.
  **FLEA**: preening, flirtatious, amused by being taken for a woman, whatever he is ("male or female, power is beautiful").
  **SLASH**: a cool swordsman. The Gurus: kind old men, each odd in his way. **SPEKKIO**: a breezy, boastful god.
- Children, soldiers, drunks, robots and old folk sound like themselves. Drunks slur (sh for s) and hiccup.

## What things are called

As in 1995: Crono ... Magus, Schala, Janus, Lavos, Zeal, Guardia, Truce, Porre, Dorino, Sandorino, Choras, Medina, Ozzie,
Slash, Flea, Cyrus, Glenn, Masa, Mune, Masamune, Epoch, Mammon Machine, Dreamstone, Gate, Gate Key, Gaspar (Guru of Time),
Belthasar (Guru of Reason), Melchior (Guru of Life), Reptites, Tyrano Lair, Enlightened Ones, Earthbound Ones, Mt. Woe,
Ocean Palace, Sun Palace, Sun Keep, Black Omen, Giant's Claw, Cursed Woods, Denadoro Mts., Hero Medal, Knight Captain,
Knights of the Square Table, Naga-ette, Factory, End of Time, Millennial Fair, Leene Square, Leene's Bell, the Entity.

| Japanese | Here |
|---|---|
| 魔王 | {Magus} or Magus, his name. Where his title or his rule over demons is what matters: the Demon King |
| 魔族 | the Mystics; where it matters what they are: demons, demonkind |
| 魔王軍 | Magus's army, Magus's troops |
| ラヴォス神, 神 | the god Lavos, our god; a god, the gods, by who speaks |
| 戦いの神 (スペッキオ) | the God of War ("Master of War" was the American version's way round it) |
| 天 / 冥 / 水 / 火 | Heaven / Shadow / Water / Fire: the elements of magic. 天 was "Lightning"; actual lightning stays |
| 聖なる, 神殿, ほこら, 祈り | holy or sacred, temple, shrine, prayer (established place names stay) |
| トマの酒 | Toma's drink is liquor: "ale" when it has to have a name (the item is Toma's Ale) |
| 教会, 修道院, シスター | cathedral or chapel, nuns, Sister |
| マヨネーのブラ / ビネガーのパンツ | Flea's bra / Ozzie's underpants |

These lines are settled, word for word:
"{Ayla} like strong man. So {Ayla} like {crono}!" "You strong, too. {Ayla} like strong person. Man, woman...both like!"
{Marle}: "Oh, dear..." {Lucca}: "I...I don't... I mean, I'm not--!"

List `01` is done and shows the measure.
