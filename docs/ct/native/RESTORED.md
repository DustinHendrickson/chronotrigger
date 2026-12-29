# The restored script

The native game has three languages: **Restored**, the English one a new player begins with; **English**, the American script of 1995; and
**Japanese**. The player changes from one to the other on the pause screen, also in the middle of a text ([PAUSE.md](PAUSE.md)). The two
original ones are as their cartridges have them.

Restored says what the Japanese script says, in the voices and with the names of the American one, and with its jokes where they do their work.
What was left out or softened for America is back: attraction, drink, religion, threats, death, and much that only fell to the size of the
cartridge. Where the American text is faithful it stays. How it is written, and how to choose, is in
[STYLE.md](../../../native/ct/localization/STYLE.md).

![The American text and the restored one](restored/ayla-both-like.png)

## What it is made from

| Script | File in `references/` | SHA-1 | What it is for |
|---|---|---|---|
| Japan, 1995 | `Chrono Trigger (Japan).sfc` | in [BUILD.md](BUILD.md) | what is meant |
| America, 1995 | `Chrono Trigger (USA).sfc` | in [BUILD.md](BUILD.md) | voices, names, everything that is right as it is |
| Nintendo DS, 2008 | `Chrono Trigger (USA) (En,Fr).nds` | `11f9e8204e484eab42181b210c9f214584be75bf` | the first place to look for what the American one lacks |

No other translation was used. Nothing of the cartridges is in the repository: `native/ct/localization` holds decisions, short changes and new texts.

## How it gets into the game

`python3 native/ct/tools/convert.py` makes `game.dat` with Restored in it when the DS cartridge is there. Its sections stand behind the others,
70 beside 650, under the same names with their own language number (`RESTORED` in `tools/convert/pack.py`). A section it has none of is taken from
the English version, as is every number, map and rule.

Without the DS cartridge everything else is as before: the game then starts in English and says so, Restored is not offered, and a line on
the error output says that it is missing. English is never shown under the name of Restored.

The settings file keeps its form: the byte that was "Japanese or not" is now the language, 0 English, 1 Japanese, 2 Restored. Who has a settings
file keeps the language in it; who has none begins with Restored. Saved games and quick saves do not depend on the language.

The downloads make Restored on the player's machine, of the player's own cartridges. They hold only `restored_recipe.c`
(`tools/convert/restored/recipe.py`): what is ours, and for all else where in the cartridges it is taken from.
`release/data.sh` makes it, and stops if what comes of it is not `convert.py`'s to the byte. After a change here it is run again.

## Working on it

| Command (`python3 native/ct/tools/localization.py ...`) | What it does |
|---|---|
| `sources` | writes the three scripts side by side into `build/ct/restored` |
| `show 1 17 25` | texts 17 to 25 of list 1 as they come out |
| `check` | everything that can be checked without the game: about a second |
| `pack` | puts the restored script anew into the `game.dat` that is there: about a second |
| `manifest` | writes `native/ct/localization/manifest.json` and prints the numbers below |

A change of a text is one line in its list, then `check`, `pack` and `manifest`.

| In `native/ct/localization` | |
|---|---|
| `00.txt` to `25.txt` | the dialogue, a line for each text |
| `item_names.txt` and the other lists | names, helps, what enemies say, chapters, places |
| `open.txt` | texts whose Japanese has more than one good reading |
| `manifest.json` | for each text its place, speaker and sources, what was wrong, why, and how far it was looked at; no text |

`tools/convert/restored` does the work: `sources.py` and `ds.py` read and align the scripts, `decisions.py` the lists, `terms.py` puts the
established names into the DS text, `layout.py` finds lines and pages, `check.py` measures, `build.py` writes the sections. `pictures.py` draws
what the original font and menu lack: the dash, the wave and the sign "Heaven".

A blank ends a name in the game's texts. Names of more than one word therefore have the letter `$FF` between them, as the
American names do: it is as wide as a blank and does not end the name.

## Tests

```bash
python3 native/ct/tests/localization.py
```

compares the English and Japanese sections with what the cartridges give, and asks that the restored ones have the right form, that the lines
that were given word for word are so, and that the manifest is up to date.

```bash
cd native/ct && NSHVC_ROOT=../../../nativeshvc sh tests/languages.sh
```

runs every text of the three languages through the game's own text program, with the widest names a player can give, and asks that each ends, that
every letter is there, that no line leaves the window and no page has a line too many, and that names are said whole.

## The report

Every text has a decision of its own, made with the three versions side by side. The tests above measure form, not meaning.

| | Texts |
|---|---|
| Examined | 5895, of them 4475 dialogue |
| American text kept | 4745 |
| DS text taken | 82 |
| American or DS text changed in places | 399 |
| Written anew from the Japanese | 669 |
| **Other than the American version in all** | **1150** |

What had been wrong with those; a text can be in more than one row:

| | Texts |
|---|---|
| Softened or removed, any of the five below | 282 |
| attraction, anatomy, bodily humour | 44 |
| alcohol | 75 |
| religion and the supernatural, with the element Heaven (天) | 62 |
| harsh language and threats | 39 |
| violence and death | 68 |
| Meaning that was missing | 383 |
| Wrong translation | 345 |
| Voice and nuance | 130 |
| Form only | 44 |

52 texts have more than one good reading and are listed in `open.txt`; what stands in the game is the one that was chosen.

**Seen in the running game:** Ayla's introduction, the feast and the drinking contest, the letter and the talk about milk, Spekkio, Ozzie, Slash and Flea,
the battle with Magus from his first word on, Medina, Toma, the Ocean Palace, Zeal, the slide show ending, the Black Omen's, the item, technique and status
screens, saving, and the ending with the picture below. Magus, the Ocean Palace and the ending ran as the game plays them; most other texts were opened
in their places one after the other. The game was not played through from beginning to end in Restored. Not looked at: the changed place names of the
world map.

| American | Restored |
|---|---|
| ![](restored/ayla-strong-man.png) | Ayla says what she likes |
| ![](restored/lucca-flustered.png) | Lucca's answer, which was another line altogether |
| ![](restored/spekkio-elements.png) | the four elements |
| ![](restored/party-drinking.png) | Lucca has been drinking |
| ![](restored/letter-milk.png) | what Ayla thinks of Marle's chances |
| ![](restored/medina-worship.png) | whom Medina worships |

## What else differs between the two cartridges

The scripts of the places were compared command by command. Of 513, sixteen differ:

- Ten (`$1F $B1 $BC $D1 $105 $11B $145 $163 $1B4 $1D3`) only in the lines of a window on which the answers of a choice stand, each fitted to its
  own language. Restored goes by the American ones, and `check` asks that its answers stand there.
- `$17` keeps a piece of text in itself, in the language's letters.
- `$1A` asks for another button in one place, `$61` shows another text in one, and `$114` has one text more, in the American version. Restored goes by that.
- `$58` and `$5A`, the last of the ending, wait a little longer in the American version. Each language keeps its own.

**The picture over THE END.** One place record of 512 differs, `$58`: the Japanese cartridge shows a picture of Crono and Marle by night there, the American
one a black room. The native game shows the picture in all three languages (`tools/convert/the_end.py`). In the original it stands 8 dots to the
right of the middle, with the words; here both are in the middle, in a window of any shape.

![THE END](restored/the-end.png)
