/* text.c: what the pages of all three front ends say of a build. */
#include <string.h>
#include "rb_int.h"

#define SAVES "chrono-trigger"                  /* the game's own folder among the player's (nshvc_game.id) */

const char *rb_what(void)
{
    return "This makes a native build of Chrono Trigger from your own copies of it, in English and Japanese in one game, and with "
           "the disc of the PlayStation version its movies too. Choose what to build it for.";
}

const char *rb_target_what(int target)
{
    switch (target) {
    case RB_MACOS: return "An app, for macOS 12 or later, on Apple silicon and Intel.";
    case RB_IOS: return "An .ipa, for iOS and iPadOS 15 or later, played by touch or with a game controller.";
    case RB_WINDOWS: return "A folder with the game in it, for 64-bit Windows 10 or later.";
    case RB_LINUX: return "A folder with the game in it, for 64-bit PCs and the Steam Deck. It draws with Vulkan.";
    case RB_LINUX_ARM: return "A folder with the game in it, for handhelds and computers with a 64-bit ARM processor. It draws with "
                              "Vulkan.";
    case RB_ANDROID: return "An .apk, for Android 8 or later on a 64-bit ARM processor, as almost every phone and tablet has, with "
                            "Vulkan. Played by touch or with a game controller.";
    default: return "An .apk, for Android 8 or later on a 64-bit Intel or AMD processor, as in some tablets, Chromebooks and Android "
                    "on a PC, with Vulkan.";
    }
}

const char *rb_files_what(void)
{
    return "The game's data is copyrighted, so the builder cannot include it. Provide a ROM of each cartridge (.sfc or .smc): "
           "one game has both languages. The build takes the game's data from them; the ROMs' program is not used.";
}

const char *rb_file_adds(int file)
{
    switch (file) {
    case RB_ROM_US: return "Needed: the game itself, and English.";
    case RB_ROM_JP: return "Needed: Japanese, which the pause screen switches to while playing.";
    default: return "If you have it (.bin): adds the movies of the PlayStation version, 290 MB. The game is whole without them.";
    }
}

void rb_check_text(int file, const char *name, const rb_check *c, char *out, size_t n)
{
    if (c->ok)
        snprintf(out, n, "\xE2\x9C\x93 %s matches%s%s", name, c->note[0] ? ". " : "", c->note);
    else
        snprintf(out, n, "\xE2\x9C\x97 %s does not match%s: its MD5 is %s. %s", name, rb_file_needed(file) ? "" : " and is left out",
                 c->md5[0] ? c->md5 : "unknown", c->note);
}

const char *rb_saves_kept(int target)
{
    return target == RB_IOS || rb_is_android(target)
        ? "Your saved games are on the device, not in this file."
        : "Your saved games are kept: they are not in it.";
}

void rb_ready_text(int target, int is_signed, char *out, size_t n)
{
    static const char *const keys = "The arrow keys move, X confirms and talks, Z cancels and runs, S opens the menu, A changes who goes "
                                    "along, Q and W turn pages and Tab shows the map; a controller works as it is plugged in. Escape, "
                                    "or a controller's menu button, opens the pause screen, where every key and button can be changed.";
    char key[2048];
    switch (target) {
    case RB_MACOS:
        snprintf(out, n, "%s\n\nYour saved games are kept in your own Library, in Application Support/" SAVES ", and building again "
                         "leaves them alone. Control-Command-F switches to full screen and back.", keys);
        break;
    case RB_WINDOWS:
        snprintf(out, n, "%s\n\nYour saved games are kept in %%APPDATA%%\\" SAVES ", and building again leaves them alone. F11 "
                         "switches to full screen and back.", keys);
        break;
    case RB_LINUX: case RB_LINUX_ARM:
        if (!rb_runs_here(target)) {
            snprintf(out, n, "It is for another processor than this computer's. Copy the whole folder to the computer it is for, "
                             "and start chronotrigger in it; install.sh puts the game in the desktop's menu there.\n\n%s\n\nYour saved games "
                             "are kept in ~/.local/share/" SAVES ". F11 switches to full screen and back.", keys);
            break;
        }
        snprintf(out, n, "%s\n\nYour saved games are kept in ~/.local/share/" SAVES ", and building again leaves them alone. F11 "
                         "switches to full screen and back. Add to Applications puts the game in your desktop's menu, where "
                         "Steam's Add a Non-Steam Game finds it (on a Steam Deck, it then plays in Game Mode).", keys);
        break;
    case RB_IOS:
        snprintf(out, n, "%s\n\nOn the Home Screen it is called " RB_GAME ".", is_signed
            ? "It is signed with your Xcode signing. Install it on your iPhone or iPad from Xcode (Window, Devices and "
              "Simulators: drag it onto the device's installed apps) or with Apple Configurator."
            : "It is not signed: sign and install it yourself, for example with AltStore or Sideloadly.");
        break;
    default:
        rb_android_key_path(key, sizeof key);
        snprintf(out, n, "Copy it to your device and open it there; Android asks once whether that app may "
                         "install others. Or, with a cable and Android's platform tools: adb install -r, and the file. "
                         "Among your apps it is called " RB_GAME ".\n\n"
                         "It is signed with a key of your own, which the builder made and keeps at\n%s\n"
                         "Keep that file. Android puts a newer build over this one only when both have the same key; "
                         "otherwise the game has to be removed first, and its saves go with it.", key);
    }
}
