# The downloads

The [Releases page](https://github.com/jeff-strutb/chronotrigger/releases) has the finished game for the Mac, Windows, Linux, Android, the iPhone
and iPad. None of them holds data of the game: on its first launch it asks for the player's own copies, checks each by MD5, makes its data
of them and plays. Later launches go straight to the game, and an update makes the data anew by itself if it has to.

| The player's copy | | MD5 |
|---|---|---|
| Chrono Trigger (USA), `.sfc` | needed | `a2bc447961e52fd2227baed164f729dc` |
| Chrono Trigger (Japan), `.sfc` | needed | `9d56fb54af198d43dcd62550767999df` |
| Final Fantasy Chronicles (USA, Rev 1), the Chrono Trigger disc, `.bin` | adds the movies | `ea9a248a933657f72641eccb5b372413` |
| Chrono Trigger (USA) (En,Fr) for the DS, `.nds` | adds the restored English script | `cb379392a800e236f80b55c84f123e99` |

After the setup none of these is needed any more. The last two can be added later with Add Files in the pause screen.

## Where the saves and the data are

| The game on | keeps them in |
|---|---|
| Windows, Linux | `saves` and `data`, beside the program |
| macOS | the same two in `Chrono Trigger Data`, beside the app; not in it, for that would break its signature |
| Android, iPhone, iPad | the app's own storage; the data is left out of backups, the saves are in them |

**Deleting the game's folder, or the app on a phone, deletes both.**

Saves of earlier versions, which were in the system's folders, are copied over on the first start and also left where they were. A new version
that is unpacked somewhere else copies the saves and the data of the copy played last; the system's folder keeps a note of where that is, and
nothing else. Where the game's folder cannot be written (an app opened straight from Downloads, a locked folder) the system's folder
is used until it can be, and then all is copied over.

To update on Windows and Linux, unpack the new version over the old folder, or start the new one once before deleting the old one.

## How it works

`native/ct/setup` is the first launch, inside the game's own program: `setup.c` checks the files and makes the data, `places.c` finds the folders
and brings saves over, `convert/` turns the cartridges' data into the game's, and `setup_<system>` has the screens (AppKit, Win32, GTK 3, UIKit;
Android's are in `release/android/java`). The program is never changed or built on the player's machine, and it starts no other program.
[setup.h](../native/ct/setup/setup.h) explains the rest.

## Building them

On a Mac, from commits and never from the files being worked on:

```bash
release/build.sh
```

`release/build.sh windows linux` builds only those. The downloads are put in `build/release/dist`. What it needs is said at its top.

| | |
|---|---|
| `build.sh` | builds, packages, signs and looks through all of it |
| `data.sh` | what the setup makes the data by, and the MD5 of what it has to come to. It compares the C converter with [convert.py](../native/ct/tools/convert.py), and stops where they differ |
| `check_payload.py` | fails the build if a download holds data of the cartridges or the disc |
| `check_starts.py` | fails the build if a download has a script in it, or a program that can start another one |
| `test_setup.py` | tries a finished download without a window: first start, old saves, an update in place, a copy in a new folder, a locked folder, a setup that was cut off |
| `android_key.sh` | once: makes the key that signs every Android release |
| `publish.sh` | publishes `dist` on the Releases page. It refuses what is not signed, not notarized or not built from the commit being released |

The Mac's app is signed with the Developer ID certificate and notarized with `NOTARIZE=1` through the account Xcode is signed in to. The
Windows program and the `.ipa` are not signed; players sign the `.ipa` themselves.
