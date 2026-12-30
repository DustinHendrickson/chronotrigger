# The native game: building

`native/ct` is the game as C on [nativeshvc](https://github.com/jeff-strutb/nativeshvc), whose checkout is expected beside this one, in version
6.41.1 or later (one before 6.40.3 can lose the GPU on NVIDIA cards with the display filter on Vulkan). Run everything from the root of the repository. To play, take a
[download](../../../release/README.md) instead: it needs none of this.

## 1. The game's data, from your own cartridges

The data is copyrighted and never committed. `convert.py` checks both ROMs and writes `native/ct/assets/game.dat`, which the build puts beside the
program. It holds data only, in the form the game uses: no program code, no addresses of the console.

```bash
python3 native/ct/tools/convert.py
```

| Version | File in `references/` | SHA-1 |
|---|---|---|
| Chrono Trigger (USA) | `Chrono Trigger (USA).sfc` | `de5822f4f2f7a55acb8926d4c0eaa63d5d989312` |
| Chrono Trigger (Japan) | `Chrono Trigger (Japan).sfc` | `a82f0fba9bb111ffd0a878853a4563917d9b67bb` |

Both are needed: one program has both languages, and the player changes from one to the other while playing.

With the DS version in `references/` as well, `Chrono Trigger (USA) (En,Fr).nds` (SHA-1 `11f9e8204e484eab42181b210c9f214584be75bf`), the restored
English script is made too, and is what a new player sees ([RESTORED.md](RESTORED.md)). Without it the game has the two original languages.

With the disc of *Final Fantasy Chronicles* (Rev 1) in `references/` as well, its movies are put beside `game.dat` ([MOVIES.md](MOVIES.md)).
Without it the game is whole without them.

The downloads have the same converter in C (`native/ct/setup/convert`), a file for each part, which the game runs on its first launch. What is
changed in a part here is changed there too: `release/data.sh` stops when the two do not make the same bytes.

## 2. The icon

Both forms of it are in `native/ct/icon`. After a change of the square picture `icon_phone.png` this makes the computer's form, `icon.png`,
anew. It needs `rsvg-convert` (librsvg):

```bash
native/ct/icon/make.sh
```

## 3. The game

The Display page of the pause screen (window size, frame rate, filter), silence while another window is in front, and the controller's rumble need a few calls that the published engine does not have. They are in
`native/ct/engine/display_options.patch`, made for version 6.41.1. Without it the game builds and plays as well, and that page only switches
full screen, and the game is always heard:

```bash
git -C ../nativeshvc apply "$PWD/native/ct/engine/display_options.patch"
```

On Android it is needed: it also has the fix without which the game closes a second after it starts on a phone with
a Mali GPU (a Pixel 7 Pro's Mali-G710). There the GPU reads ahead at a place in the frame's words that was before the
first of them in a picture of draw lists alone, such as a movie, and is lost.

The patch also gives Android its own programs for the Cathode Ray filter (`src/render/vulkan/rr_spv_phone.h`, compiled by
`src/render/shaders/phone.sh`): four samples to a dot instead of ten, and dithers looked for once a dot. On a Pixel 7 Pro
a picture takes 15 ms instead of about 100, so the filter runs at 60 a second. The other platforms' programs are the
same as without it.

The engine's own tool configures and builds each platform (`headless`, `macos`, `ios`, `android`, `windows`, `windows-vulkan`, `linux`):

```bash
../nativeshvc/tools/nshvc-build macos native/ct
```

On Linux the compiler has to be Clang, so there it is `CC=clang ../nativeshvc/tools/nshvc-build linux native/ct`.

For an Android phone from any computer, Windows too, with the Android SDK, an NDK and Java:

```bash
python3 native/ct/tools/build_android.py --sdk <Android SDK> --java <Java> --key <where the signing key is kept>
```

It makes a signed package with the game's data and movies in it, for one's own phone only: it has the cartridge's data in it. Keep the
key, since a later package goes over an older one, and leaves its saves, only when both have the same.

The result is in `native/ct/build/<platform>`. The game has no code of its own for any platform but what keeps its state together in memory
(`src/system/state.h`, `CMakeLists.txt`); hosts and renderers are the engine's.

A build made here has its data in it and asks for nothing. It keeps saved games, the quick save and the settings in the system's
folders (on Windows `%APPDATA%\chrono-trigger`), so that a build folder can be removed without them; the downloads have places of
their own ([release/README.md](../../../release/README.md)).

`python3 native/ct/tools/check_state.py` reads the source and says whether every pointer in the game's state is known to the quick save and to
running ahead. `python3 native/ct/tests/localization.py` and `native/ct/tests/languages.sh` go over the texts of all languages.

### Nintendo Switch (homebrew)

For a Switch that runs homebrew. It needs the engine's patch above, which has an OpenGL renderer and the host for it, and
devkitPro's `switch-dev`, `switch-mesa` and `switch-cmake`:

```bash
cmake -S native/ct -B build/switch -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_TOOLCHAIN_FILE=$DEVKITPRO/cmake/Switch.cmake -DNSHVC_ROOT="$PWD/../nativeshvc"
cmake --build build/switch
```

Into a folder of the SD card's `switch/` go `ct.nro`, `game.dat`, the movies (`*.str`) and `shaders/`. Saves come to be in
`save/` there, and what the game has to say in `log.txt`. A 256 x 256 picture `native/ct/tools/switch/icon.jpg` becomes
its icon. The same renderer on a computer gives the pictures the others give; on a console it has not been tried yet.
