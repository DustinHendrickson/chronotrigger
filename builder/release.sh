#!/bin/sh
# builder/release.sh: build Chrono Trigger Builder for macOS, Windows and Linux and publish the
# four files on the repository's GitHub Releases page as vVERSION (builder/VERSION).
#
# The release is tagged at HEAD as it is when this starts, which must already be on GitHub.
# Run again at the same version it replaces the files of that release.
#
# Usage: builder/release.sh [--dry-run]     (the files and the notes, nothing published)
set -eu
cd "$(dirname "$0")/.."
DRY=0
[ "${1:-}" != --dry-run ] || DRY=1
VERSION=$(cat builder/VERSION)
TAG=v$VERSION
D=build/builder/dist/ChronoTriggerBuilder-$VERSION
REPO=https://github.com/jeff-strutb/chronotrigger

if [ -n "$(git status --porcelain -- builder)" ]; then
    echo "release: builder/ has uncommitted changes; commit them first" >&2
    exit 1
fi
git fetch -q origin
REV=$(git rev-parse HEAD)               # the commit checked here is the one built and tagged, whatever lands meanwhile
if [ $DRY = 0 ] && ! git merge-base --is-ancestor "$REV" origin/main; then
    echo "release: HEAD is not on origin/main; push it first" >&2
    exit 1
fi
REV=$REV VERSION=$VERSION builder/build.sh

NOTES=build/builder/notes.md
cat > $NOTES <<EOF
Chrono Trigger Builder makes a native build of Chrono Trigger (Super NES, 1995) from your own copies of it.

- **Native, with no emulation**: no slowdown, no flicker, no loading, and no voice taken from the music by a sound effect. Whatever turns, tilts or grows is drawn at the window's own resolution.
- **The picture takes the window's shape**, from 8:7 to 32:9, with new scenery made of the game's own art where a place ends ([how](${REPO}/blob/$REV/docs/ct/native/WIDE_VIEW.md)).
- **English and Japanese in one game**: the pause screen switches between them at any time.
- **The movies of the PlayStation version**, if you have its disc, each frame drawn anew at four times its size as it plays ([how](${REPO}/blob/$REV/docs/ct/native/MOVIES.md)).
- **Bugs of the original put right** ([the list](${REPO}/blob/$REV/docs/ct/native/ORIGINAL_BUGS.md)).
- **A pause screen** in the game's own look, with a quick save that can be made anywhere, and with every key and button to be changed.
- **Touch controls** made for the game, on phones and tablets, which are held on their side: what you see is what you touch.

| The Builder on | builds for |
|---|---|
| macOS | the Mac, the iPhone and iPad, Android on ARM or x86-64 |
| Windows | Windows, Android on ARM or x86-64 |
| Linux, x86-64 or ARM | Linux on either processor, Android on ARM or x86-64 |

The game's data is copyrighted, so the Builder does not include it: you provide a ROM of each cartridge, the Builder checks it by MD5, converts the data the game needs from it, and makes a game that runs on its own. Nothing you provide is needed once the build is done.

### Download
- **macOS** (12 or later, Apple silicon and Intel): \`ChronoTriggerBuilder-$VERSION-macOS.zip\`. Unzip and open Chrono Trigger Builder. It is not notarized: if macOS refuses to open it, allow it in System Settings, Privacy & Security.
- **Windows** (10 or later, 64-bit): \`ChronoTriggerBuilder-$VERSION-Windows.zip\`. Unzip all of it and run \`ChronoTriggerBuilder.exe\` from the unzipped folder (the \`game\` folder beside it holds the game's code). It is not signed: if SmartScreen stops it, choose More info, then Run anyway.
- **Linux** (GTK 3; the game needs a Vulkan driver): \`ChronoTriggerBuilder-$VERSION-Linux-x86_64.AppImage\` for PCs and the Steam Deck (glibc 2.31 or later), \`ChronoTriggerBuilder-$VERSION-Linux-arm64.AppImage\` for 64-bit ARM (glibc 2.35 or later). Make it executable (\`chmod +x\`) and run it. On a Steam Deck, do this in Desktop Mode. If your system has no FUSE, run it with \`--appimage-extract-and-run\`.

### What it needs
| File | | MD5 |
|---|---|---|
| Chrono Trigger (USA), ROM of 4 MB | needed | \`a2bc447961e52fd2227baed164f729dc\` |
| Chrono Trigger (Japan), ROM of 4 MB | needed | \`9d56fb54af198d43dcd62550767999df\` |
| Final Fantasy Chronicles (USA, Rev 1), the Chrono Trigger disc, \`.bin\` | adds the movies | \`ea9a248a933657f72641eccb5b372413\` |

A ROM with a copier's header (512 bytes more) is taken as well. The game takes about 30 MB, with the movies 320 MB.

### Your saved games
They are with your own files, not in the game's folder, so building again leaves them alone.

### Installing on a phone or tablet
- **iPhone and iPad** (iOS 15 or later): where your Mac has Xcode signing, the .ipa is signed with it, ready to install from Xcode (Devices and Simulators) or Apple Configurator. Otherwise it is unsigned, for you to sign and install with a tool such as AltStore or Sideloadly.
- **Android** (8 or later, with Vulkan): choose Android (ARM) for almost every phone and tablet, Android (x86-64) for a device with an Intel or AMD processor. Copy the .apk to the phone or tablet and open it there. It is signed with a key of your own that the Builder makes and keeps; the last page says where. Keep that file: a newer build installs over this one, and your saves stay, only with the same key.

Source: [builder/](${REPO}/tree/$REV/builder), [native/ct/](${REPO}/tree/$REV/native/ct).
EOF
if [ $DRY = 1 ]; then
    cat $NOTES
    ls -l "$D"-*
    exit 0
fi
set -- "$D-macOS.zip" "$D-Windows.zip" "$D-Linux-x86_64.AppImage" "$D-Linux-arm64.AppImage"
if gh release view "$TAG" >/dev/null 2>&1; then
    # the same version again: its tag moves to the source these files are from
    git tag -f "$TAG" "$REV" >/dev/null
    git push -q -f origin "refs/tags/$TAG"
    gh release upload "$TAG" "$@" --clobber
    gh release edit "$TAG" --notes-file $NOTES
else
    gh release create "$TAG" "$@" --target "$REV" --title "Chrono Trigger Builder $VERSION" --notes-file $NOTES
fi
gh release view "$TAG" --json url -q .url
