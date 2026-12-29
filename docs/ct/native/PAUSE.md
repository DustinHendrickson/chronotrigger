# The pause screen

The game's own menu can be opened only where the party is free to go. The pause screen (`native/ct/src/pause`) comes
up anywhere: on a map, in a battle, a menu, a scene or a movie. While it is up no update of the game runs, the sound
holds, and the picture stands still under it.

It opens with Escape, with the key or the button of the action Pause, and with the pause control on a touch screen.
The same, or the way back, closes it.

## What it looks like

Like the settings of the game's menu, on the game's screen of 256 by 224 dots in the middle of the picture. All of it
is the cartridge's:

| What | From (US, Japanese) |
|---|---|
| Windows: the design that the player has chosen, 20 tiles and 8 colours each | `$FF:9E10`, `$FF:B210` |
| The order of the tiles inside a window | `$C2:EEF5`, `$C2:F027` |
| Shading: a window's height in sixteen steps, from 8 brighter to 7 darker | `$C2:8771`, `$C2:876D` |
| Small letters: the Latin ones are the American version's, the kana the Japanese one's | `$FF:8E60`, `$FF:C9FC`, `$FF:C896` |
| Their colours: white, dim for what is not in force, the large letters', yellow | `$FF:9C68`, `$FF:9C70`, `$FF:9C78`, `$FF:CBB4`, `$FF:CA4E` |
| Large letters: those of the texts (part `text`) | `$FF:2060` and on |
| The hand and its colours | `$FF:9CF0`, `$FF:9D30`, `$FF:9DF0` |
| The characters' small faces | `$FF:E55C`, `$FF:DD90`; colours `$FF:CC84`, `$FF:CB1E` |
| The chapters' names and where in the story each begins | `$FF:D03E`, `$FF:CE34`; `$FF:D024`, `$FF:CE1A` |
| The eras' names and the era of each place | `$FF:D396`, `$FF:D090`; `$FF:D296`, `$FF:CF90` |

`tools/convert/pause.py` takes them, and `data/pause_tables.h` has them. They are a part of their own and lean on
none of the menus' tables. Letters of both languages are always there, as a key's name is Latin in a Japanese game
too, and each language is written in its own letters.

`pause_art.c` draws windows, letters and pictures on a screen of its own; the touch controls use it as well.
`pause_panel.c` lays the page out, makes it as large as the picture is shown, dot for dot, and puts it over the
picture. Nothing is blurred and the picture is not darkened.

## The first page

| Window | What is in it |
|---|---|
| Left | in three groups: Resume, Quick Save, Quick Load, Autosave, Bestiary; Gameplay, Sound, Display, Language, Cinematics, Add Files; To Title, Quit Game |
| Right | the thirteen actions of `input/controls.h`, each with its key, or with its button on the controller that was used last; below them Defaults, which puts all of them back |
| Foot | what the item under the hand is, and in yellow how it stands: the whole name of the key, or what the setting is set to |

- **An item** is one line and at most ten letters, as wide as its window. A setting has only its name there, and choosing it
  goes on to its next value.
- **Language** cycles through Restored, English and Japanese. Restored
  is passed over when the game's data has none of it ([RESTORED.md](RESTORED.md)), and Japanese in a build with English only.
  With one language alone the item is left out.
- **Cinematics** cycles Cinematic Quality through Original, Medium and High on all GPU renderers with the movies
  installed. The foot shows the current choice. The [first-launch test](MOVIES.md#drawn-larger) sets the
  default. A change applies when playback resumes and is saved for later launches.
- **Add Files** is there only in a download that was set up without the disc or without the DS cartridge. The setup asks for
  them at the next start ([release/README.md](../../../release/README.md)).
- **A key or a button** is chosen anew by choosing the action and pressing it. What had it before gets the other's.
  Escape, or a click, leaves it as it was. The game has one player, so there is one set.
- **The two that quit** ask "Really?" and are done when they are chosen a second time. Whatever else is done in
  between takes the question back.
- **Quick Load and Autosave** are dim while there is nothing to load, and Bestiary while nobody has been beaten.
- **Quick Save and To Title** are not there at the title: there is no game to save or to leave.
- **Quick Save** is dim in the arena and in the rift, which have saves of their own ([ARENA.md](ARENA.md), [RIFT.md](RIFT.md)).

Up and down go round a window, left and right go over to the other. The mouse and a finger choose what they touch.

On a phone or a tablet the actions, and with them the controls as they were, are there only while a controller is
connected. Without one there is a single window in the middle, and each item is 20 dots high. There is no window to
switch and no program to end there.

## The display's page

Display leads to a page with a line for each choice and what is chosen behind it. Choosing a line goes on to the next.

| Line | Choices |
|---|---|
| Screen | Fullscreen, Windowed |
| Window Size | 960x720 to 2560x1440, those the display has room for; dim while full screen |
| Frame Rate | Display: as many pictures as it shows. 60 FPS: one for each update of the game. The game runs at the same speed |
| Filter | Off; Scanlines and CRT, which are laid over the picture (`video/screen_filter.c`); Cathode Ray, the engine's own, which shows the picture as on the glass of a television |

A phone has only the last two. All but the first are kept in `display.sav` (`system/display.c`), and are there only with the engine's patch ([BUILD.md](BUILD.md)).

## The pages of choices

On a computer, Gameplay, Sound and Autosave lead to pages of their own. Left and right change what a line stands at,
and choosing it goes on to the next. All of it is kept in `play.sav` (`system/play_options.c`).

| Gameplay | |
|---|---|
| Autosave | The game is saved when the party walks free in another place than before (`system/autosave.c`) |
| Fast Forward | Off; Hold: while the action Fast is held (F, or the right trigger); Tap: from one press to the next |
| Fast Speed | Two, three or four frames of the game in an update. The time played counts one, and movies keep their speed |
| Always Run | The party runs, and walks while Cancel is held; otherwise it is the other way round, as in the original |
| Enemy HP | In battle the hit points that each enemy has left stand below it, and in the line at the foot when it is aimed at. Those that the game keeps secret stay so |
| Rumble | The controller shakes at heavy blows (`input/rumble.c`): when a member loses 8 percent of all hit points or more, the harder the more it was, and at the party's critical or very strong ones. Xbox controllers on Windows; needs the engine's patch |
| Difficulty | To the next page |

| Difficulty | |
|---|---|
| Enemies | Easy: the party deals half as much again and takes half. Hard: 75 and 150 percent. Very Hard: 50 and 200 percent |
| Experience, Money | What a battle gives, from 50 to 300 percent. Experience stands for the tech points too |

| Sound | |
|---|---|
| Music, Effects, Movies | How loud each is (`sound/loudness.c`). The song goes on while this page is up |
| Background | Whether the game is heard while another window is in front. Needs the engine's patch |

At first the enemies' hit points are shown, the difficulty and the loudness are the original's, fast forward is three times while
held, and the game is silent in the background.

The five latest autosaves are kept, `auto.sav` the newest, then `auto2.sav` to `auto5.sav`, no two of the same place. Autosave
on the first page lists them with the time played and the chapter. An autosave holds only what the game's own save
holds and the place the party stands in, so that any later version can go on from it. The first place after the title or
after loading is not saved: the player has just come from there.

## The bestiary

Bestiary leads to a page of the enemies that were beaten (`battle/bestiary.c`, `pause/pause_bestiary.c`), by name. Up and
down go from one to the next, left and right by a page.

| Shown | |
|---|---|
| HP, Level, Exp., Tech pts., Money | As the game's tables have them, before the chosen difficulty changes what a battle gives |
| The four elements | Weak: more damage than usual. Less: less of it. None: next to nothing. Heal: it does the enemy good. Dim: as usual |
| Beaten | How often |
| Charm | What can be charmed from the enemy, the rarer thing first |
| Drops | What the enemy leaves |

Kinds of one name are one line if all of that is the same for them. What was beaten is kept in `bestiary.sav`, for all saved
games together: neither a quick load nor a new game takes anything out of it. The hit points that the game keeps secret in battle
are shown here, as the enemy has been beaten.

## The quick save's page

Before a quick save is written over or loaded, or an autosave loaded, it is shown as the menu's screen for saving shows a game, in the window
design of that game: the chapter in the window above; the era, the time, the money and how often it was saved below;
and the three of the party with faces, names, levels and points. The two windows below lie where the menu has them.
The window of the chapter is as wide as the screen's, for a quick save has no number.

The question is the menu's own when it is to be written over, and the like of it when it is to be loaded. After
saving the page shows the game that was just saved, until a button is pressed.

A quick save from another version of the game that cannot be gone on with is said to be so in the line at the foot.

## Sound

The sound is held with the sound program's own command (`SOUND_PAUSE`) and let go when the screen closes. A movie
holds the game's sound for itself, so then it stays held.
