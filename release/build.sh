#!/bin/sh
# release/build.sh: build the downloads: the finished game for each system, with none of the cartridges' data in it. The
# player's own copies are asked for on the first launch (native/ct/setup). Runs on a Mac.
#
#   release/build.sh [macos] [windows] [linux] [ios] [android]      (none named: all)
#
#   build/release/dist/
#     ChronoTrigger-VERSION-macOS.zip             Chrono Trigger.app, universal, signed and notarized
#     ChronoTrigger-VERSION-Windows.zip           a folder with chronotrigger.exe, x64
#     ChronoTrigger-VERSION-Linux-x86_64.tar.gz   a folder with chronotrigger
#     ChronoTrigger-VERSION-Linux-arm64.tar.gz
#     ChronoTrigger-VERSION-iOS.ipa               for iPhone and iPad, unsigned: the player signs it
#     ChronoTrigger-VERSION-Android-arm64.apk     signed with the key given
#     ChronoTrigger-VERSION-Android-x86_64.apk
#     REV                                         the commits they are all from, this repository's and nativeshvc's (empty:
#                                                 not all, or not from one)
#     NOT-READY                                   why they are not to be published; not there when they are
#
# It is built from commits laid out in build/release, never from the files being worked on: what is released is what is
# committed. Every program is looked through before it is packaged: check_payload.py finds none of the cartridges' data or the
# disc's in it, and check_starts.py nothing that starts another program.
#
#   env: REV, NSHVC_REV   the commits of this repository and of nativeshvc (default: HEAD of each). REV=work: the files
#                    being worked on, to try them
#        VERSION     MAJOR.MINOR (default: the commit's release/VERSION). Android's version number is made of it, which must
#                    never go down
#        CLEAN=1     compile everything again, not only what changed since the last run
#        CT_REFERENCES   the folder with your ROMs and disc (default: references): to learn the MD5 of what is made of
#                    them (data.sh), and for check_payload.py
#        CT_PYTHON_DAT   as data.sh
#        MAC_IDENTITY    what signs the Mac's app (default: the Developer ID Application certificate, by its
#                    fingerprint); "-": nothing but the machine's own mark
#        NOTARIZE=1  the Mac's app is notarized, sent to Apple with the account Xcode is signed in to (Xcode, Settings,
#                    Accounts); without it it is not, and macOS stops the player
#        ANDROID_KEYSTORE, ANDROID_KEY_ALIAS, ANDROID_KEY_PASS   the key of the Android releases. Always the same one: an
#                    app is updated only by one with the same key. Default: the one release/android_key.sh made, its
#                    password from the keychain; without that a test key is used
#        AT_ONCE     systems built at the same time (default 3)
#        NSHVC       nativeshvc's checkout (default: ../nativeshvc)
#        TOOLCHAINS  the folder with linux/sysroot (default: ../brally/tools/toolchains)
#        ARM_SYSROOT the C library and headers of Ubuntu 22.04 for ARM (default: ~/jammy-sysroot-arm64)
#        DXC         Microsoft's shader compiler (default: nativeshvc's build/tools/dxc/bin/dxc)
#        ANDROID_HOME, ANDROID_NDK_HOME
#
# Needs what nativeshvc's builds need (its tools/nshvc-build): Xcode with the iOS SDK, cmake, ninja, glslangValidator and
# spirv-cross, dxc, mingw-w64, the Android SDK (platforms;android-35, build-tools;35.0.0) and NDK with a JDK; for Linux the two
# sysroots, LLVM's ld.lld and pkg-config.
set -eu
ALL=1 WANT=" macos windows linux ios android "
[ $# = 0 ] || ALL='' WANT=" $* "
for a in "$@"; do
    case $a in macos|windows|linux|ios|android) ;; *) echo "build.sh: macos, windows, linux, ios or android (got $a)" >&2; exit 2;; esac
done
want() { case $WANT in *" $1 "*) return 0;; *) return 1;; esac; }
die() { echo "build.sh: $*" >&2; exit 1; }
cd "$(dirname "$0")/.."
ROOT=$PWD
TITLE="Chrono Trigger"
P=chronotrigger                         # the program
FILE=ChronoTrigger                      # the downloads
B=$ROOT/build/release
DIST=$B/dist
T=$B/tree                               # this repository's commit
E=$B/engine                             # nativeshvc's
LOG=$B/log
PACKED=$B/packed                        # what goes into the downloads, in the open: what is looked through
NSHVC=$(cd "${NSHVC:-$ROOT/../nativeshvc}" && pwd)
TOOLCHAINS=${TOOLCHAINS:-$(cd "$ROOT/.." && pwd)/brally/tools/toolchains}
ARM_SYSROOT=${ARM_SYSROOT:-$HOME/jammy-sysroot-arm64}
LLD=$(command -v ld.lld || echo /opt/homebrew/opt/lld/bin/ld.lld)
CT_REFERENCES=$(cd "${CT_REFERENCES:-references}" && pwd)
export CT_REFERENCES
DISC=$(find "$CT_REFERENCES" -maxdepth 2 -name '*Chrono Trigger*.bin' | head -1)
[ -f "$DISC" ] || die "there is no disc image in $CT_REFERENCES"
MAC_IDENTITY=${MAC_IDENTITY:-E9985B2397FCF7554ACB8A8EC73B3F4F292C92B1}      # Developer ID Application: Strut B, LLC
if command -v brew >/dev/null; then
    : "${ANDROID_HOME:=$(brew --prefix)/share/android-commandlinetools}"
    : "${ANDROID_NDK_HOME:=$(brew --prefix)/share/android-ndk}"
fi
export ANDROID_HOME ANDROID_NDK_HOME
[ -n "${DXC:-}" ] || [ ! -x "$NSHVC/build/tools/dxc/bin/dxc" ] || export DXC="$NSHVC/build/tools/dxc/bin/dxc"
LLVM=$(ls -d "$ANDROID_NDK_HOME"/toolchains/llvm/prebuilt/*/bin | head -1)    # its tools read any system's files
if [ -z "${ANDROID_KEYSTORE:-}" ] && [ -f "$HOME/ct-android.keystore" ]; then ANDROID_KEYSTORE=$HOME/ct-android.keystore; fi
if [ -n "${ANDROID_KEYSTORE:-}" ]; then
    [ -f "$ANDROID_KEYSTORE" ] || die "there is no $ANDROID_KEYSTORE"
    ANDROID_KEY_ALIAS=${ANDROID_KEY_ALIAS:-release}
    ANDROID_KEY_PASS=${ANDROID_KEY_PASS:-$(security find-generic-password -a release -s "${ANDROID_KEY_ITEM:-ct-android-key}" -w)}
fi

# ---- the source: only what differs is written, so the rest is not compiled again
clear_out() {                           # folders of build/release. A game that was played there keeps its saves: in kept
    for n in "$@"; do
        [ ! -d "$B/$n" ] || find "$B/$n" -type d -name 'saves*' -not -empty -prune | while IFS= read -r f; do
            k=1
            while [ -e "$B/kept/$k" ]; do k=$((k + 1)); done
            mkdir -p "$B/kept"
            mv "$f" "$B/kept/$k"
            echo "build.sh: saved games were in $f: they are in $B/kept/$k now" >&2
        done
        rm -rf "${B:?}/${n:?}"
    done
}
REV=${REV:-HEAD}
[ "$REV" = work ] || REV=$(git rev-parse --verify "$REV^{commit}")
NSHVC_REV=$(git -C "$NSHVC" rev-parse --verify "${NSHVC_REV:-HEAD}^{commit}")
[ -z "${CLEAN:-}" ] || clear_out game tree engine data
lay_out() {                             # repository, commit or "work", folder
    clear_out new
    mkdir -p "$B/new" "$3"
    if [ "$2" = work ]; then
        (cd "$1" && git ls-files -co --exclude-standard | while IFS= read -r f; do [ ! -f "$f" ] || printf '%s\n' "$f"; done |
            rsync -a --files-from=- ./ "$B/new/")
    else
        git -C "$1" archive "$2" | tar -x -C "$B/new"
    fi
    rsync -rlp --checksum --delete "$B/new/" "$3/"
    clear_out new
}
clear_out log failed packed dist/REV
mkdir -p "$DIST" "$LOG" "$PACKED"
lay_out "$ROOT" "$REV" "$T"
lay_out "$NSHVC" "$NSHVC_REV" "$E"
[ -z "$(find "$T/native/ct/assets" -type f ! -name '.git*' 2>/dev/null)" ] || die "native/ct/assets holds files in the source"
S=$T/release
VERSION=${VERSION:-$(cat "$S/VERSION")}
case $VERSION in
    *[!0-9.]*|*.*.*|.*|*.) die "VERSION is MAJOR.MINOR (got $VERSION)";;
    *.*) ;;
    *) die "VERSION is MAJOR.MINOR (got $VERSION)";;
esac
VERSION_CODE=$((${VERSION%%.*} * 1000 + $(echo "${VERSION#*.}" | sed 's/^0*\([0-9]\)/\1/')))
NAME=$FILE-$VERSION
WHY=''                                  # why they are not to be published
why() { WHY="$WHY$1
"; echo "build.sh: $1" >&2; }
echo "$TITLE $VERSION, from $REV, nativeshvc $NSHVC_REV"
[ -n "$ALL" ] && [ "$REV" != work ] || why "not all of them, or not from a commit"

# ---- what the setup makes the data by, once for all systems
"$S/data.sh" "$T" "$B/data"

# ---- the game for each system, AT_ONCE of them side by side, the processors shared out among them
CPUS=$(sysctl -n hw.ncpu)
AT_ONCE=${AT_ONCE:-3}
SR=$TOOLCHAINS/linux/sysroot
if want linux; then                     # (GTK's headers are the same for either processor, and nothing of it is linked)
    GTK=$(PKG_CONFIG_SYSROOT_DIR=$SR PKG_CONFIG_LIBDIR=$SR/usr/lib/x86_64-linux-gnu/pkgconfig:$SR/usr/share/pkgconfig \
          pkg-config --cflags-only-I gtk+-3.0 | tr ' ' '\n' | sed -n 's/^-I//p' | grep -v "^$SR/usr/include/*\$" | paste -sd ';' -)
fi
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
        linux-*) [ "$1" = linux-aarch64 ] && root=$ARM_SYSROOT || root=$SR
                 set -- -DNSHVC_HOST=linux -DNSHVC_RENDER=vulkan -DCMAKE_TOOLCHAIN_FILE="$S/linux/toolchain.cmake" \
                     -DCPU="${1#linux-}" -DSYSROOT="$root" -DLLD="$LLD" -DLLVM="$LLVM" -DCT_GTK_INCLUDE="$GTK";;
    esac
    # (no file is named by where it is on this machine, in an assertion or a message)
    cmake -S "$T/native/ct" -B "$d" -G Ninja -DCMAKE_BUILD_TYPE=Release -DNSHVC_ROOT="$E" -DCT_DATA=OFF \
        -DCT_SETUP_DATA="$B/data" -DCT_VERSION="$VERSION" \
        -DCMAKE_C_FLAGS="-ffile-prefix-map=$B=." -DCMAKE_OBJC_FLAGS="-ffile-prefix-map=$B=." "$@" &&
        cmake --build "$d" -j $(((CPUS + AT_ONCE - 1) / AT_ONCE))
}
TARGETS=
! want macos || TARGETS="$TARGETS macos-arm64 macos-x86_64"
! want windows || TARGETS="$TARGETS windows"
! want linux || TARGETS="$TARGETS linux-x86_64 linux-aarch64"
! want ios || TARGETS="$TARGETS ios"
! want android || TARGETS="$TARGETS android-arm64-v8a android-x86_64"
mkdir "$B/failed"
i=0
while [ $i -lt "$AT_ONCE" ]; do
    { n=0
      for t in $TARGETS; do
          if [ $((n % AT_ONCE)) = $i ]; then
              if (game "$t") > "$LOG/$t.log" 2>&1; then echo "built $t"; else : > "$B/failed/$t"; fi
          fi
          n=$((n + 1))
      done; } &
    i=$((i + 1))
done
wait
if [ -n "$(ls "$B/failed")" ]; then
    for f in "$B"/failed/*; do
        f=$(basename "$f")
        grep -iE "error" "$LOG/$f.log" | head -10 >&2
        echo "build.sh: $f did not build ($LOG/$f.log)" >&2
    done
    exit 1
fi

# ---- packaged ----------------------------------------------------------------------------------------
fill() { sed "s/@VERSION@/$VERSION/g" "$1" > "$2"; }
shaders() {                             # a built game's folder of shaders, the folder they go in, the kinds its renderer reads
    from=$1 to=$2/shaders
    shift 2
    mkdir -p "$to"
    for f in "$T"/native/ct/shaders/*.shade; do
        for kind in "$@"; do
            cp "$from/$(basename "$f" .shade).$kind" "$to/" || die "a shader is missing: $from/$(basename "$f" .shade).$kind"
        done
    done
}
readme() {                              # what to open, the system's own folder, the file
    fill "$S/README.game.txt" "$3"
    perl -pi -e 'BEGIN { ($o, $s) = splice @ARGV, 0, 2 } s/\@OPEN\@/$o/; s/\@SYSTEM\@/$s/' "$1" "$2" "$3"
}

if want macos; then
    APP="$PACKED/macos/$TITLE.app"
    C=$APP/Contents
    mkdir -p "$C/MacOS" "$C/Resources"
    lipo -create "$B/game/macos-arm64/ct.app/Contents/MacOS/ct" "$B/game/macos-x86_64/ct.app/Contents/MacOS/ct" -output "$C/MacOS/$P"
    strip -Sx "$C/MacOS/$P"
    cp "$B/game/macos-arm64/ct.app/Contents/Resources/AppIcon.icns" "$C/Resources/"
    shaders "$B/game/macos-arm64/ct.app/Contents/Resources/shaders" "$C/Resources" metallib
    fill "$S/macos/Info.plist" "$C/Info.plist"
    printf 'APPL????' > "$C/PkgInfo"
    plutil -lint -s "$C/Info.plist"
    if [ "$MAC_IDENTITY" = - ]; then
        why "the Mac's app is not signed (MAC_IDENTITY)"
        codesign --force --sign - "$APP"
    else
        codesign --force --sign "$MAC_IDENTITY" --options runtime --timestamp "$APP"
    fi
    codesign --verify --deep --strict "$APP"
fi
if want windows; then
    D="$PACKED/windows/$TITLE"
    mkdir -p "$D"
    x86_64-w64-mingw32-strip -o "$D/$P.exe" "$B/game/windows/ct.exe"
    shaders "$B/game/windows/shaders" "$D" dxil hlsl50          # (Direct3D 12 and 11)
    readme "$P.exe" '%APPDATA%\chrono-trigger' "$D/README.txt"
    perl -pi -e 's/\n/\r\n/' "$D/README.txt"
fi
if want linux; then
    for CPU in x86_64 aarch64; do
        D="$PACKED/linux-$CPU/$TITLE"
        mkdir -p "$D"
        "$LLVM/llvm-strip" -o "$D/$P" "$B/game/linux-$CPU/ct"
        chmod 755 "$D/$P"
        cp "$B/game/linux-$CPU/icon.png" "$B/game/linux-$CPU/icon.argb" "$D/"
        shaders "$B/game/linux-$CPU/shaders" "$D" spv
        readme "$P" '~/.local/share/chrono-trigger' "$D/README.txt"
    done
fi
if want ios; then
    D="$PACKED/ios/Payload/$TITLE.app"
    mkdir -p "$D"
    cp "$B/game/ios/ct.app/ct" "$D/$P"
    xcrun vtool -show-build "$D/$P" | grep -q 'platform IOS$' || die "the iPhone's game is not a device's"
    xcrun strip -Sx "$D/$P"
    cp "$B/game/ios/ct.app/Assets.car" "$D/"
    shaders "$B/game/ios/ct.app/shaders" "$D" metallib
    fill "$S/ios/Info.plist" "$D/Info.plist"
    printf 'APPL????' > "$D/PkgInfo"
    plutil -lint -s "$D/Info.plist"
fi
if want android; then
    BT=$ANDROID_HOME/build-tools/35.0.0 JAR=$ANDROID_HOME/platforms/android-35/android.jar
    A=$B/apk
    clear_out apk
    mkdir -p "$PACKED/android" "$A/res/mipmap-nodpi" "$A/res/mipmap-anydpi-v26" "$A/res/values" "$A/classes"
    # (the icon's picture is all inside what every launcher shows of it, 72 of 108)
    sips -z 432 432 "$T/native/ct/icon/icon_phone.png" --padToHeightWidth 648 648 --padColor E9E6E6 \
        --out "$A/res/mipmap-nodpi/icon_front.png" >/dev/null 2>&1
    cp "$S/android/icon.xml" "$A/res/mipmap-anydpi-v26/icon.xml"
    cp "$S/android/colors.xml" "$A/res/values/colors.xml"
    "$BT/aapt2" compile --dir "$A/res" -o "$A/res.zip"
    "$BT/aapt2" link -o "$A/base.apk" -I "$JAR" --manifest "$S/android/AndroidManifest.xml" \
        --min-sdk-version 26 --target-sdk-version 35 --version-code $VERSION_CODE --version-name "$VERSION" "$A/res.zip"
    find "$S/android/java" -name '*.java' -exec javac --release 11 -Xlint:all,-options -Werror -cp "$JAR" -d "$A/classes" {} +
    find "$A/classes" -name '*.class' -exec "$BT/d8" --release --min-api 26 --lib "$JAR" --output "$A" {} +
    (cd "$A" && zip -qX base.apk classes.dex)
    if [ -z "${ANDROID_KEYSTORE:-}" ]; then
        why "the Android apps are signed with a test key (run release/android_key.sh once)"
        ANDROID_KEYSTORE=$B/test.keystore ANDROID_KEY_ALIAS=test ANDROID_KEY_PASS=testing
        [ -f "$ANDROID_KEYSTORE" ] || keytool -genkeypair -keystore "$ANDROID_KEYSTORE" -storepass testing -alias test -keyalg RSA \
            -keysize 2048 -validity 10000 -dname "CN=test" 2>/dev/null
    fi
    export ANDROID_KEY_PASS
    for ABI in arm64-v8a x86_64; do     # a package for each processor, the same but for the game's code
        [ $ABI = x86_64 ] && CPU=x86_64 || CPU=arm64
        mkdir -p "$A/$CPU/lib/$ABI"
        "$LLVM/llvm-strip" -o "$A/$CPU/lib/$ABI/libct.so" "$B/game/android-$ABI/apk/lib/$ABI/libct.so"
        cp "$A/base.apk" "$A/$CPU/game.apk"
        shaders "$B/game/android-$ABI/apk/assets/shaders" "$A/$CPU/assets" spv
        (cd "$A/$CPU" && zip -qrX game.apk lib assets)
        "$BT/zipalign" -f -P 16 4 "$A/$CPU/game.apk" "$PACKED/android/$CPU.apk"
        "$BT/apksigner" sign --ks "$ANDROID_KEYSTORE" --ks-key-alias "$ANDROID_KEY_ALIAS" --ks-pass env:ANDROID_KEY_PASS \
            --key-pass env:ANDROID_KEY_PASS "$PACKED/android/$CPU.apk"
        "$BT/apksigner" verify "$PACKED/android/$CPU.apk"
        rm -f "$PACKED/android/$CPU.apk.idsig"
    done
fi

# ---- looked through: no data of the cartridges or the disc, nothing that starts another program, no folder of this machine's
clear_out failed
mkdir "$B/failed"
for d in "$PACKED"/*; do
    n=$(basename "$d")
    { python3 "$S/check_payload.py" --data "$CT_REFERENCES"/*.sfc "$CT_REFERENCES"/*.nds "$DISC" "$B"/data/made/*.dat --in "$d" \
          > "$LOG/check-$n.log" 2>&1 && python3 "$S/check_starts.py" "$LLVM" "$d" >> "$LOG/check-$n.log" 2>&1 || : > "$B/failed/$n"
      sed "s/^/$n: /" "$LOG/check-$n.log"; } &
done
wait
[ -z "$(ls "$B/failed")" ] || die "not packaged"

# the Mac's app sent to Apple's notary service and fetched back with its ticket, into notary/done: as an archive Xcode
# would make, which it sends with the Apple account it is signed in to, so no password or key is kept for this
notarize() {
    W=$B/notary
    AR=$W/game.xcarchive
    clear_out notary
    mkdir -p "$AR/Products/Applications"
    ditto "$APP" "$AR/Products/Applications/$TITLE.app"
    TEAM=$(codesign -dvv "$APP" 2>&1 | sed -n 's/^TeamIdentifier=//p')
    HEAD='<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>'
    cat > "$AR/Info.plist" <<EOF
$HEAD
<key>ApplicationProperties</key><dict>
<key>ApplicationPath</key><string>Applications/$TITLE.app</string>
<key>CFBundleIdentifier</key><string>com.strutb.$P</string>
<key>CFBundleShortVersionString</key><string>$VERSION</string>
<key>CFBundleVersion</key><string>$VERSION</string>
<key>Team</key><string>$TEAM</string>
</dict>
<key>ArchiveVersion</key><integer>2</integer>
<key>CreationDate</key><date>$(date -u +%Y-%m-%dT%H:%M:%SZ)</date>
<key>Name</key><string>$TITLE</string>
<key>SchemeName</key><string>$TITLE</string>
</dict></plist>
EOF
    cat > "$W/options.plist" <<EOF
$HEAD
<key>method</key><string>developer-id</string>
<key>destination</key><string>upload</string>
<key>teamID</key><string>$TEAM</string>
<key>signingStyle</key><string>manual</string>
<key>signingCertificate</key><string>$MAC_IDENTITY</string>
</dict></plist>
EOF
    xcodebuild -exportArchive -archivePath "$AR" -exportOptionsPlist "$W/options.plist" -exportPath "$W/sent" || return 1
    for n in $(seq 1 60); do            # (usually a minute; it fails until Apple has answered)
        xcodebuild -exportNotarizedApp -archivePath "$AR" -exportPath "$W/done" && return 0
        sleep 10
    done
    return 1
}

# ---- the downloads ----------------------------------------------------------------------------------------
drop() { rm -f "${DIST:?}/$FILE"-*-"$1"; }      # (an earlier version's)
if want macos; then
    drop macOS.zip
    if [ -n "${NOTARIZE:-}" ] && [ "$MAC_IDENTITY" != - ]; then
        notarize > "$LOG/notary.log" 2>&1 || { tail -30 "$LOG/notary.log" >&2; die "not notarized ($LOG/notary.log)"; }
        APP="$B/notary/done/$TITLE.app"
        codesign --verify --deep --strict "$APP"
        xcrun stapler validate -q "$APP"
        echo "notarized"
    else
        why "the Mac's app is not notarized (NOTARIZE=1)"
    fi
    ditto -c -k --norsrc --keepParent "$APP" "$DIST/$NAME-macOS.zip"
fi
if want windows; then
    drop Windows.zip
    (cd "$PACKED/windows" && zip -qrX "$DIST/$NAME-Windows.zip" "$TITLE")
fi
if want linux; then
    for CPU in x86_64 aarch64; do
        [ $CPU = aarch64 ] && NAMED=arm64 || NAMED=x86_64
        drop Linux-$NAMED.tar.gz
        COPYFILE_DISABLE=1 tar --no-xattrs --uid 0 --gid 0 --uname root --gname root -czf "$DIST/$NAME-Linux-$NAMED.tar.gz" \
            -C "$PACKED/linux-$CPU" "$TITLE"
    done
fi
if want ios; then
    drop iOS.ipa
    (cd "$PACKED/ios" && zip -qrX "$DIST/$NAME-iOS.ipa" Payload)
fi
if want android; then
    for CPU in arm64 x86_64; do
        drop Android-$CPU.apk
        cp "$PACKED/android/$CPU.apk" "$DIST/$NAME-Android-$CPU.apk"
    done
fi
if [ -n "$ALL" ] && [ "$REV" != work ]; then echo "$REV $NSHVC_REV" > "$DIST/REV"; else : > "$DIST/REV"; fi
if [ -n "$WHY" ]; then printf '%s' "$WHY" > "$DIST/NOT-READY"; else rm -f "$DIST/NOT-READY"; fi
ls -l "$DIST"
