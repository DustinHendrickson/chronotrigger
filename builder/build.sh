#!/bin/sh
# builder/build.sh: build Chrono Trigger Builder for macOS, Windows and Linux.
#
#   builder/build.sh [macos] [windows] [linux]   (none named: all three)
#
#   build/builder/dist/
#     ChronoTriggerBuilder-VERSION-macOS.zip              Chrono Trigger Builder.app, universal: builds the game for the
#                                                         Mac, the iPhone and iPad, or Android
#     ChronoTriggerBuilder-VERSION-Windows.zip            Chrono Trigger Builder\ChronoTriggerBuilder.exe and game\, x64:
#                                                         for Windows or Android
#     ChronoTriggerBuilder-VERSION-Linux-x86_64.AppImage  the GTK 3 builder with the game in it
#     ChronoTriggerBuilder-VERSION-Linux-arm64.AppImage   (usr/share/chrono-trigger-builder/game), for a PC and for a
#                                                         computer with an ARM processor: each for Linux on either, or
#                                                         Android
#     Every one of them builds for Android on ARM and on x86-64.
#
# Each carries the native game (native/ct on nativeshvc) for each system it builds for, compiled with none of the
# cartridges' data (CT_DATA=OFF): the Builder's converter (src/convert) makes that of the player's own. check_payload.py
# proves it before anything is packed. Both ROMs and the disc are needed for that proof, and for the MD5 of what is made of
# them, which the Builder checks its own against. The converter writes what native/ct/tools/convert.py writes, byte for
# byte: tools/compare.sh proves that here too, whenever either has changed.
#
# All of it, the Builder and nativeshvc too, is built from commits laid out in build/builder, never from the files being
# worked on: what is given away is what is committed.
#
#   env: REV, NSHVC_REV   the commits of this repository and of nativeshvc (default: HEAD of each)
#        HERE=1      this repository's files as they are, to try something out: release.sh takes none of it
#        VERSION     MAJOR.MINOR (default: the commit's builder/VERSION). It is the game's version too, and Android's
#                    version number for it, which must never go down
#        CLEAN=1     compile everything again, not only what changed since the last run
#        CT_ROM_US, CT_ROM_JP, CT_DISC   the player's files (default: in references/, Chrono Trigger (USA).sfc,
#                    Chrono Trigger (Japan).sfc, and there or a folder down the Chrono Trigger disc's .bin of Final Fantasy
#                    Chronicles)
#        NSHVC       nativeshvc's checkout (default: ../nativeshvc)
#        TOOLCHAINS  the folder with linux/sysroot and linux/appimage (default: ../brally/tools/toolchains)
#        ARM_SYSROOT the C library and headers of Ubuntu 22.04 for ARM (default: ~/jammy-sysroot-arm64)
#        DXC         Microsoft's shader compiler (default: nativeshvc's build/tools/dxc/bin/dxc)
#        ANDROID_HOME, ANDROID_NDK_HOME
#
# Runs on a Mac. Needs what nativeshvc's builds need (its tools/nshvc-build): Xcode with the iOS SDK, cmake, ninja,
# glslangValidator and spirv-cross, dxc, mingw-w64, the Android SDK (platforms;android-35, build-tools;35.0.0) and NDK; for
# Linux the two sysroots, LLVM's ld.lld, pkg-config, the two AppImage runtimes and mksquashfs.
set -eu
DO_MAC=1 DO_WIN=1 DO_LINUX=1
if [ $# -gt 0 ]; then
    DO_MAC= DO_WIN= DO_LINUX=
    for a in "$@"; do
        case $a in macos) DO_MAC=1;; windows) DO_WIN=1;; linux) DO_LINUX=1;;
                   *) echo "build.sh: macos, windows or linux (got $a)" >&2; exit 2;; esac
    done
fi
cd "$(dirname "$0")/.."
ROOT=$PWD
MAIN=$(dirname "$(git rev-parse --path-format=absolute --git-common-dir)")  # the checkout, where this is a worktree of it
NAME="Chrono Trigger Builder"
EXE=ChronoTriggerBuilder
ID=chrono-trigger-builder
B=$ROOT/build/builder
DIST=$B/dist
T=$B/tree                               # this repository's commit
E=$B/engine                             # nativeshvc's
S=$T/builder
G=$B/gen
die() { echo "build.sh: $*" >&2; exit 1; }
NSHVC=$(cd "${NSHVC:-$(dirname "$MAIN")/nativeshvc}" && pwd)
TOOLCHAINS=${TOOLCHAINS:-$(dirname "$MAIN")/brally/tools/toolchains}
ARM_SYSROOT=${ARM_SYSROOT:-$HOME/jammy-sysroot-arm64}
LLD=$(command -v ld.lld || echo /opt/homebrew/opt/lld/bin/ld.lld)
ROM_US=${CT_ROM_US:-$MAIN/references/Chrono Trigger (USA).sfc}
ROM_JP=${CT_ROM_JP:-$MAIN/references/Chrono Trigger (Japan).sfc}
DISC=${CT_DISC:-$(find "$MAIN/references" -maxdepth 2 -name '*Chrono Trigger*.bin' | head -1)}
for f in "$ROM_US" "$ROM_JP" "${DISC:-disc image in references}"; do [ -f "$f" ] || die "there is no $f"; done
if command -v brew >/dev/null; then
    : "${ANDROID_HOME:=$(brew --prefix)/share/android-commandlinetools}"
    : "${ANDROID_NDK_HOME:=$(brew --prefix)/share/android-ndk}"
fi
export ANDROID_HOME ANDROID_NDK_HOME
# (in the checkout's own build folder, or on the PATH: the commit laid out below has none)
[ -n "${DXC:-}" ] || [ ! -x "$NSHVC/build/tools/dxc/bin/dxc" ] || export DXC="$NSHVC/build/tools/dxc/bin/dxc"
LLVM=$(ls -d "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin | head -1)    # its ar and strip read any system's files

clear_out() {                           # folders of build/builder
    for n in "$@"; do rm -rf "${B:?}/${n:?}"; done
}

# ---- the source: only what differs is written, so the rest is not compiled again
REV=$(git rev-parse --verify "${REV:-HEAD}^{commit}")
NSHVC_REV=$(git -C "$NSHVC" rev-parse --verify "${NSHVC_REV:-HEAD}^{commit}")
[ -z "${CLEAN:-}" ] || clear_out game tree engine python
lay_out() {                             # repository, commit or "here", folder
    clear_out new
    mkdir -p "$B/new" "$3"
    if [ "$2" = here ]; then
        (cd "$1" && git ls-files -co --exclude-standard | while IFS= read -r f; do [ ! -f "$f" ] || printf '%s\n' "$f"; done |
            rsync -a --files-from=- ./ "$B/new/")
    else
        git -C "$1" archive "$2" | tar -x -C "$B/new"
    fi
    rsync -rlp --checksum --delete "$B/new/" "$3/"
    clear_out new
}
mkdir -p "$DIST" "$B/log" "$G"
if [ "${HERE:-0}" = 1 ]; then
    lay_out "$ROOT" here "$T"
    FROM="the files as they are"
else
    lay_out "$ROOT" "$REV" "$T"
    FROM=$(git log -1 --format=%h "$REV")
fi
lay_out "$NSHVC" "$NSHVC_REV" "$E"
[ -z "$(find "$T/native/ct/assets" -type f ! -name '.git*' 2>/dev/null)" ] || die "native/ct/assets holds files in the source"

VERSION=${VERSION:-$(cat "$S/VERSION")}
case $VERSION in
    *[!0-9.]*|*.*.*|.*|*.) die "VERSION is MAJOR.MINOR (got $VERSION)";;
    *.*) ;;
    *) die "VERSION is MAJOR.MINOR (got $VERSION)";;
esac
MAJOR=${VERSION%%.*}
MINOR=$(echo "${VERSION#*.}" | sed 's/^0*\([0-9]\)/\1/')
VERSION_CODE=$((MAJOR * 1000 + MINOR))
echo "$NAME $VERSION, from $FROM, nativeshvc $(git -C "$NSHVC" log -1 --format=%h "$NSHVC_REV")"

TITLE="Chrono Trigger"
P=chronotrigger                         # the game's program

# ---- the game for each system, all at once, the processors shared out among them
TARGETS="android-arm64-v8a android-x86_64"
[ -z "$DO_MAC" ] || TARGETS="$TARGETS macos-arm64 macos-x86_64 ios"
[ -z "$DO_WIN" ] || TARGETS="$TARGETS windows"
[ -z "$DO_LINUX" ] || TARGETS="$TARGETS linux-x86_64 linux-aarch64"
JOBS=$(($(sysctl -n hw.ncpu) / $(echo $TARGETS | wc -w) + 1))
sysroot() {                             # processor
    if [ $1 = aarch64 ]; then echo "$ARM_SYSROOT"; else echo "$TOOLCHAINS/linux/sysroot"; fi
}
game() {                                # target
    d=$B/game/$1
    case $1 in
        macos-*) set -- -DNSHVC_HOST=macos -DNSHVC_RENDER=metal -DCMAKE_OSX_ARCHITECTURES="${1#macos-}" \
                     -DCMAKE_OSX_DEPLOYMENT_TARGET=12.0;;
        ios) set -- -DNSHVC_HOST=ios -DNSHVC_RENDER=metal -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=iphoneos \
                     -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
                     -DCMAKE_OSX_DEPLOYMENT_TARGET=15.0;;
        android-*) set -- -DNSHVC_HOST=android -DNSHVC_RENDER=vulkan -DANDROID_ABI="${1#android-}" \
                     -DANDROID_PLATFORM=android-26 -DCMAKE_TOOLCHAIN_FILE="$ANDROID_NDK_HOME/build/cmake/android.toolchain.cmake";;
        windows) set -- -DNSHVC_HOST=windows -DNSHVC_RENDER=d3d12 -DCMAKE_SYSTEM_NAME=Windows \
                     -DCMAKE_C_COMPILER=x86_64-w64-mingw32-gcc -DCMAKE_RC_COMPILER=x86_64-w64-mingw32-windres;;
        linux-*) set -- -DNSHVC_HOST=linux -DNSHVC_RENDER=vulkan -DCMAKE_TOOLCHAIN_FILE="$S/linux/toolchain.cmake" \
                     -DCPU="${1#linux-}" -DSYSROOT="$(sysroot "${1#linux-}")" -DLLD="$LLD" -DLLVM="$LLVM";;
    esac
    # (no file is named by where it is on this machine, in an assertion or a message)
    cmake -S "$T/native/ct" -B "$d" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$E" -DCT_DATA=OFF \
        -DCMAKE_C_FLAGS="-ffile-prefix-map=$B=." -DCMAKE_OBJC_FLAGS="-ffile-prefix-map=$B=." "$@" &&
        cmake --build "$d" -j $JOBS
}
clear_out failed
mkdir "$B/failed"
for t in $TARGETS; do
    { if game $t > "$B/log/$t.log" 2>&1; then echo "built $t"; else : > "$B/failed/$t"; fi; } &
done
wait
if [ -n "$(ls "$B/failed")" ]; then
    for f in $(ls "$B/failed"); do
        grep -iE "error" "$B/log/$f.log" | head -10 >&2
        echo "build.sh: the game did not build ($B/log/$f.log)" >&2
    done
    exit 1
fi

# ---- the payload: the game packed for each system
fill() {                                # a file with @TITLE@, @PROG@, @VERSION@ in it, where it goes
    sed -e "s/@TITLE@/$TITLE/g" -e "s/@PROG@/$P/g" -e "s/@VERSION@/$VERSION/g" "$1" > "$2"
}
shaders() {                             # a built game's folder of shaders, the folder of the package they go in, the kinds its renderer reads
    from=$1 to=$2/shaders
    shift 2
    mkdir -p "$to"
    for f in "$T"/native/ct/shaders/*.shade; do
        for kind in "$@"; do
            cp "$from/$(basename "$f" .shade).$kind" "$to/" || die "a shader is missing: $from/$(basename "$f" .shade).$kind"
        done
    done
}
BT=$ANDROID_HOME/build-tools/35.0.0
clear_out payload apk
# Android: whole but for the data and the signature, which the Builder adds. The icon's picture is all inside what every
# launcher shows of it, 72 of 108
A=$B/apk
mkdir -p "$A/res/mipmap-nodpi" "$A/res/mipmap-anydpi-v26" "$A/res/values" "$B/payload/android"
sips -z 432 432 "$T/native/ct/icon/icon_phone.png" --padToHeightWidth 648 648 --padColor E9E6E6 \
    --out "$A/res/mipmap-nodpi/icon_front.png" >/dev/null 2>&1
cp "$S/android/icon.xml" "$A/res/mipmap-anydpi-v26/icon.xml"
cp "$S/android/colors.xml" "$A/res/values/colors.xml"
fill "$S/android/AndroidManifest.xml" "$A/AndroidManifest.xml"
"$BT/aapt2" compile --dir "$A/res" -o "$A/res.zip"
"$BT/aapt2" link -o "$A/base.apk" -I "$ANDROID_HOME/platforms/android-35/android.jar" --manifest "$A/AndroidManifest.xml" \
    --min-sdk-version 26 --target-sdk-version 35 --version-code $VERSION_CODE --version-name "$VERSION" "$A/res.zip"
for ABI in arm64-v8a x86_64; do         # a package for each processor, the same but for the game's code
    [ $ABI = x86_64 ] && CPU=x86_64 || CPU=arm64
    mkdir -p "$A/$CPU/lib/$ABI"
    "$LLVM/llvm-strip" -o "$A/$CPU/lib/$ABI/libct.so" "$B/game/android-$ABI/apk/lib/$ABI/libct.so"
    cp "$A/base.apk" "$A/$CPU/game.apk"
    shaders "$B/game/android-$ABI/apk/assets/shaders" "$A/$CPU/assets" spv
    (cd "$A/$CPU" && zip -qrX game.apk lib assets)
    "$BT/zipalign" -f -P 16 4 "$A/$CPU/game.apk" "$B/payload/android/android-$CPU.apk"
done

if [ -n "$DO_MAC" ]; then
    D=$B/payload/macos
    C=$D/mac/Contents
    mkdir -p "$C/MacOS" "$C/Resources" "$D/ios"
    lipo -create "$B/game/macos-arm64/ct.app/Contents/MacOS/ct" "$B/game/macos-x86_64/ct.app/Contents/MacOS/ct" \
        -output "$C/MacOS/$P"
    strip -Sx "$C/MacOS/$P"
    cp "$B/game/macos-arm64/ct.app/Contents/Resources/AppIcon.icns" "$C/Resources/"
    shaders "$B/game/macos-arm64/ct.app/Contents/Resources/shaders" "$C/Resources" metallib
    fill "$S/src/mac/game-Info.plist" "$C/Info.plist"
    printf 'APPL????' > "$C/PkgInfo"
    plutil -lint -s "$C/Info.plist"
    codesign --force --sign - "$D/mac" 2>/dev/null
    # the iPhone and iPad's, not signed
    cp "$B/game/ios/ct.app/ct" "$D/ios/$P"
    xcrun vtool -show-build "$D/ios/$P" | grep -q 'platform IOS$' || die "the iPhone's game is not a device's"
    xcrun strip -Sx "$D/ios/$P"
    cp "$B/game/ios/ct.app/Assets.car" "$D/ios/"
    shaders "$B/game/ios/ct.app/shaders" "$D/ios" metallib
    fill "$S/src/mac/game-ios-Info.plist" "$D/ios/Info.plist"
    printf 'APPL????' > "$D/ios/PkgInfo"
    plutil -lint -s "$D/ios/Info.plist"
    cp "$B/payload/android/"*.apk "$D/"
    cp "$S/src/mac/ios_sign.sh" "$B/payload/macos/"
fi
if [ -n "$DO_WIN" ]; then
    D=$B/payload/windows
    mkdir -p "$D/windows"
    x86_64-w64-mingw32-strip -o "$D/windows/$P.exe" "$B/game/windows/ct.exe"
    shaders "$B/game/windows/shaders" "$D/windows" dxil hlsl50     # (Direct3D 12 and 11)
    fill "$S/README.game.txt" "$D/windows/README.txt"
    perl -pi -e 's/\n/\r\n/' "$D/windows/README.txt"
    cp "$B/payload/android/"*.apk "$D/"
fi
if [ -n "$DO_LINUX" ]; then
    for CPU in x86_64 aarch64; do
        D=$B/payload/linux/linux-$CPU
        mkdir -p "$D"
        "$LLVM/llvm-strip" -o "$D/$P" "$B/game/linux-$CPU/ct"
        chmod 755 "$D/$P"
        cp "$B/game/linux-$CPU/icon.png" "$B/game/linux-$CPU/icon.argb" "$D/"
        shaders "$B/game/linux-$CPU/shaders" "$D" spv
        fill "$S/linux/game.desktop" "$D/$P.desktop"
        fill "$S/linux/install.sh" "$D/install.sh"
        chmod 755 "$D/install.sh"
        fill "$S/README.game.txt" "$D/README.txt"
    done
    cp "$B/payload/android/"*.apk "$B/payload/linux/"
fi

# ---- the converter: the data it makes, which is the Python programs' too, and the sum of it, with the movies and without
clear_out data
mkdir -p "$B/data"
python3 "$S/tools/patches.py" "$G/field_side_patches.c"
# (-ffp-contract=off: every processor has to come to the same numbers. No loops made into vectors: Apple's clang 21 gets
# some wrong at -O2, where bytes are set by comparing sums of doubles, without a word)
CONVERT="-std=gnu11 -O2 -ffp-contract=off -fno-tree-vectorize -fno-tree-slp-vectorize -Wall -Wextra -Wno-missing-field-initializers -I$S/src/core -I$S/src/convert -I$T/native/ct/src"
CONVERT="$CONVERT -I$G -ffile-prefix-map=$B=."
CONVERTER="$(ls "$S"/src/convert/*.c) $G/field_side_patches.c"
# shellcheck disable=SC2086
clang $CONVERT $CONVERTER "$S/src/core/data.c" "$S/src/core/util.c" "$S/src/core/md5.c" "$S/tools/data_main.c" -lpthread -lm -o "$G/data"
SUM_MOVIES=$("$G/data" "$ROM_US" "$ROM_JP" "$DISC" "$B/data")
SUM=$({ printf 'game.dat\0'; cat "$B/data/game.dat"; } | md5 -q)
"$S/tools/compare.sh" "$T" "$B/data" "$ROM_US" "$ROM_JP" "$B/python"
cat > "$G/data_md5.h" <<EOF
/* data_md5.h: made by builder/build.sh */
#define RB_DATA_MD5 "$SUM"
#define RB_DATA_MOVIES_MD5 "$SUM_MOVIES"
EOF
CORE="$CONVERT -DRB_VERSION=\"$VERSION\""
SOURCES="$(ls "$S"/src/core/*.c) $CONVERTER"
set --                                  # what is given away, for the proofs

# shellcheck disable=SC2086
# ---- macOS: Chrono Trigger Builder.app
if [ -n "$DO_MAC" ]; then
    APP="$B/mac/$NAME.app"
    clear_out mac
    mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
    clang -arch arm64 -arch x86_64 -mmacosx-version-min=12.0 -fobjc-arc $CORE $SOURCES "$S/src/mac/main.m" \
        -framework Cocoa -o "$APP/Contents/MacOS/$EXE"
    strip "$APP/Contents/MacOS/$EXE"
    cp "$B/game/macos-arm64/ct.app/Contents/Resources/AppIcon.icns" "$APP/Contents/Resources/"
    sed "s/@VERSION@/$VERSION/g" "$S/src/mac/Info.plist" > "$APP/Contents/Info.plist"
    printf 'APPL????' > "$APP/Contents/PkgInfo"
    cp -R "$B/payload/macos" "$APP/Contents/Resources/payload"
    codesign --force --sign - "$APP"
    codesign --verify --strict "$APP"
    set -- "$@" "$B/mac"
fi

# ---- Windows: the program, and the game beside it as plain files: it carries no program in itself
if [ -n "$DO_WIN" ]; then
    W="$B/win/$NAME"
    O=$B/win/obj
    clear_out win
    mkdir -p "$W" "$O"
    cat > "$O/payload.h" <<EOF
#define RB_VER_MAJOR $MAJOR
#define RB_VER_MINOR $MINOR
#define RB_VERSION_STR "$VERSION"
EOF
    cp "$B/game/windows/ct-icon/icon.ico" "$O/icon.ico"
    x86_64-w64-mingw32-windres -I"$O" -I"$S/src/win" "$S/src/win/builder.rc" -O coff -o "$O/res.o"
    # shellcheck disable=SC2086
    x86_64-w64-mingw32-gcc -municode -mwindows -static -s -DUNICODE -D_UNICODE $CORE $SOURCES "$S/src/win/main.c" "$O/res.o" \
        -lcomctl32 -lole32 -lshell32 -luuid -lbcrypt -o "$W/$EXE.exe"
    cp -R "$B/payload/windows" "$W/game"
    set -- "$@" "$W"
fi

# ---- Linux: what the AppImages hold. GTK is the Steam Runtime's for both: its headers are the same for either processor, and for ARM
# its libraries are turned into stubs, the names in them and no code, which is all that is linked against.
if [ -n "$DO_LINUX" ]; then
    SR=$TOOLCHAINS/linux/sysroot
    GTK_FLAGS=$(PKG_CONFIG_SYSROOT_DIR=$SR PKG_CONFIG_LIBDIR=$SR/usr/lib/x86_64-linux-gnu/pkgconfig:$SR/usr/share/pkgconfig \
                pkg-config --cflags gtk+-3.0 | sed "s|-I$SR/usr/include ||")     # (the C library's are the sysroot's own)
    GTK_LIBS="gtk-3 gdk-3 pango-1.0 gdk_pixbuf-2.0 gio-2.0 gobject-2.0 glib-2.0"
    clear_out linux
    mkdir -p "$B/linux/stubs"
    for l in $GTK_LIBS; do
        "$LLVM/llvm-ifs" --input-format=ELF --strip-ifs-target --output-ifs="$B/linux/stubs/lib$l.ifs" "$SR/usr/lib/x86_64-linux-gnu/lib$l.so"
        "$LLVM/llvm-ifs" --input-format=IFS --arch=AArch64 --bitwidth=64 --endianness=little \
            --output-elf="$B/linux/stubs/lib$l.so" "$B/linux/stubs/lib$l.ifs"
    done
    for CPU in x86_64 aarch64; do
        AD=$B/linux/$CPU/$EXE.AppDir
        mkdir -p "$AD/usr/bin" "$AD/usr/share/$ID"
        [ $CPU = x86_64 ] && LIBS=$SR/usr/lib/x86_64-linux-gnu || LIBS=$B/linux/stubs
        # shellcheck disable=SC2086,SC2046
        clang --target=$CPU-linux-gnu --sysroot="$(sysroot $CPU)" --ld-path="$LLD" $CORE -D_GNU_SOURCE -Wno-unused-command-line-argument $GTK_FLAGS \
            $SOURCES "$S/src/linux/main.c" -L"$LIBS" -Wl,--as-needed $(printf ' -l%s' $GTK_LIBS) -lpthread -lm -o "$AD/usr/bin/$EXE"
        "$LLVM/llvm-strip" "$AD/usr/bin/$EXE"
        chmod 755 "$AD/usr/bin/$EXE"
        cp -R "$B/payload/linux" "$AD/usr/share/$ID/game"
        ln -s usr/bin/$EXE "$AD/AppRun"
        cp "$B/game/linux-$CPU/icon.png" "$AD/$ID.png"
        ln -s $ID.png "$AD/.DirIcon"
        cat > "$AD/$ID.desktop" <<EOF
[Desktop Entry]
Type=Application
Name=$NAME
Comment=Builds Chrono Trigger from your own cartridges
Exec=$EXE
Icon=$ID
Terminal=false
Categories=Game;
X-AppImage-Version=$VERSION
EOF
        set -- "$@" "$AD"
    done
fi

# ---- the proofs: no data of the cartridges in it, no folder of this machine's and not its user's name
python3 "$S/check_payload.py" --data "$ROM_US" "$ROM_JP" "$B/data"/* --in "$@"
if grep -rlaF -e "$HOME" -e "/$(id -un)/" "$@"; then
    die "those name this machine's folders"
fi

clear_out data

# ---- the downloads
clear_out dist/REV
if [ -n "$DO_MAC" ]; then
    find "$DIST" -name "$EXE-*-macOS.zip" -type f -delete
    ditto -c -k --norsrc --keepParent "$APP" "$DIST/$EXE-$VERSION-macOS.zip"
fi
if [ -n "$DO_WIN" ]; then
    find "$DIST" -name "$EXE-*-Windows.zip" -type f -delete
    (cd "$B/win" && zip -qrX "$DIST/$EXE-$VERSION-Windows.zip" "$NAME")
fi
if [ -n "$DO_LINUX" ]; then             # the AppImage's runtime with a squashfs of the AppDir after it
    find "$DIST" \( -name "$EXE-*-Linux-x86_64.AppImage" -o -name "$EXE-*-Linux-arm64.AppImage" \) -type f -delete
    for CPU in x86_64 aarch64; do
        [ $CPU = aarch64 ] && NAMED=arm64 || NAMED=x86_64
        IMAGE=$DIST/$EXE-$VERSION-Linux-$NAMED.AppImage
        mksquashfs "$B/linux/$CPU/$EXE.AppDir" "$B/linux/$CPU.squashfs" -root-owned -noappend -no-xattrs -comp zstd -quiet -no-progress
        cat "$TOOLCHAINS/linux/appimage/runtime-$CPU" "$B/linux/$CPU.squashfs" > "$IMAGE"
        chmod 755 "$IMAGE"
    done
fi
# the source the files are from (release.sh --no-build): said only when all three were made from it at once
[ "$DO_MAC$DO_WIN$DO_LINUX${HERE:-0}" != 1110 ] || echo "$REV $NSHVC_REV" > "$DIST/REV"
ls -l "$DIST"
