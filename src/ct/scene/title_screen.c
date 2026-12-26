/* The title: a large picture that swings like a pendulum and comes to rest, the title's sprites that wheel
   into place, and the ground that waves below. */
#include "ct.h"

enum {
    CHANNEL_7 = 0x80,
    SLIDING_GROUPS = 5,
    SWINGS_ABOUT = 0x0200,      /* half a turn */
    TASK_FADE_MUSIC_AND_END = 0x34AB,
    TASK_LEAVE_BY_BUTTON = VER(0x5B99, 0x5B8D),
    SCRIPT_START = 0x5B05,
    SCRIPT_TITLE_STANDS = VER(0x5B51, 0x5B45),
    /* the sprite groups, by where they are described */
    TITLE_UPPER_HALF = VER(0x603F, 0x6008),
    TITLE_LOWER_HALF = VER(0x60BC, 0x6085),
    TITLE_LINE = VER(0x61B4, 0x617D),
    FOOT_GROUP_1 = VER(0x6186, 0x614F),
    FOOT_GROUP_2 = VER(0x61A7, 0x6170),
    LATE_LINE = 0x61D9          /* only in the US version */
};

/* The original goes by the top bit of the difference, not by the carry. */
static bool below(u16 a, u16 b)
{
    return ((u16)(a - b) & 0x8000) != 0;
}

/* The size of a signed number, and back. */
static u16 without_sign(u16 value, bool negative)
{
    return negative ? (u16)-value : value;
}

/* A scroll or matrix register takes its two bytes one after the other. */
static void write_twice(u32 reg, u32 place)
{
    wr8(reg, rd8(place));
    wr8(reg, rd8(place + 1));
}

/* A product of two scene numbers, its two middle bytes. */
static u16 product(u16 a, u16 b)
{
    wr16(scene_scratch, a);
    wr16(scene_scratch + 2, b);
    SceneMultiply(0);
    return rd16(scene_scratch + 5);
}

/* Five groups of sprites slide in from the left, each at its own speed, until each stands at its own place.
   */
static u16 slide_groups(void)
{
    u16 at, y = 0;
    u32 group;

    wr16(sprite_offset_y, 0x0052);
    for (group = 0; group < 2 * SLIDING_GROUPS; group += 2) {
        at = rd16(scene_work_46 + group);
        at = (u16)(at + rd16(title_group_speeds + group));
        if (!below(at, rd16(whirl_wave_angle + 1 + group))) {
            at = rd16(whirl_wave_angle + 1 + group);
        }
        wr16(scene_work_46 + group, at);
        wr16(sprite_offset_x, (at >> 4) & 0x00FF);
        y = SceneDrawParts(rd16(title_group_sprites + group));
    }
    return y;
}

/*
 * @routine 7E:5978 SceneTitleSetUp
 * WHAT IT DOES: Sets up the title: pictures, maps, colours, the starting places of everything that moves, the
 * screen's layers, and the music.
 * HOW: Packed pictures are unpacked and sent one after the other. The object's script is run once. The five
 * sliding groups all start at one place and have a goal each, in sixteenths of a dot.
 * WAITS: until the sound program reports the music's first cue.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleSetUp(void)
{
    enum { DOT_TILES = 0x00A0, GROUPS_START = 0x05A0, MODE_7 = 0x07, TITLE_MUSIC = 0x30 };
    struct r_a16_y16 copied;
    int group;
    u8 step;

    SceneUnpackToHighRam();
    wr8(VMAIN, 0x80);
    wr16(VMADDL, 0x4000);
    SceneUnpack(0x48);
    wr8(scene_scratch, 0x01);
    wr8(scene_scratch + 2, 0x18);
    SceneSendUnpacked();
    SceneUnpack(0x45);
    wr16(VMADDL, 0x5000);
    SceneSendUnpacked();
    wr16(VMADDL, 0x0000);
    SceneSendDotTiles(DOT_TILES);
    SceneUnpack(0x4E);
    wr16(VMADDL, 0x6400);
    SceneSendUnpacked();
    SceneUnpack(0x4B);
    wr16(VMADDL, 0x6000);
    step = SceneSendTilesAndMap();
    wr8(unpack_target_high + 1, 0);
    wr8(VMAIN, step);
    wr8(DMAP7, 0x09);
    wr16(VMADDL, 0x6480);
    wr16(DAS7L, 0x0F00);
    wr8(MDMAEN, CHANNEL_7);
    wr16(unpack_target, 0x2000);
    SceneUnpack(0x51);
    copied = SceneCopyColours();
    wr16(object_a_script, SCRIPT_START);
    SceneObjectA(copied.y);

    wr16(whirl_wave_angle + 1, 0x0670);
    wr16(figure_character, 0x0770);
    wr16(figure_x, 0x0860);
    wr16(figure_tiles_at_or_flyer_scale, 0x09A0);
    wr16(figure_tile_or_drift_x_frames, 0x0A90);
    for (group = 0; group < 2 * SLIDING_GROUPS; group += 2) {
        wr16(scene_work_46 + (u32)group, GROUPS_START);
    }
    wr16(player_push_left + 1, 0x00F8);
    wr16(figure_frames_left, 0x00D8);
    wr16(names_column, 0x0082);
    wr16(figure_looks_shown, 0x14C8);
    wr16(rival_screen_x_or_sway_strength + 1, 0x0200);
    wr16(text_colour_sent, 0xFFFF);
    wr16(text_colour_kept, 0xFFFF);

    wr8(BGMODE, MODE_7);
    wr8(M7SEL, 0x80);
    wr16(TM, 0x1001);
    wr16(BG1SC, 0x6065);
    wr8(BG3SC, 0x70);
    wr8(BG12NBA, 0x55);
    wr16(CGWSEL, 0x2102);
    wr8(M7X, 0x20);
    wr8(M7X, 0x00);
    wr8(M7Y, 0xC0);
    wr8(M7Y, 0xFF);
    wr8(BG2HOFS, 0x40);
    wr8(BG2HOFS, 0xFF);
    wr8(screen_brightness, 0x0F);
    wr16(scene_fade_frames, 0x0101);
    FieldClearPaletteSlotsEntry();
    SceneStartMusic(TITLE_MUSIC);
    while ((rd8(APUIO3) & 0x0F) == 0) {
    }
}

/*
 * @routine 7E:5B99 SceneTitleLeaveByButton
 * WHAT IT DOES: A frame task: any button ends the title.
 * HOW: Not while one of two locks is set. The music fades out in a task of its own, and unless L or R is held
 * down with the button a mark is left for the part of the game that comes next. The task ends itself.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
 */
struct r_y16_drop SceneTitleLeaveByButton(u16 y, u16 s1)
{
    enum { L_OR_R = 0x30 };

    if (rd16(rival_screen_y_or_sway_x + 1) != 0 || rd16(rival_speed_or_sway_y + 1) != 0
        || rd16(pad_buttons) == 0) {
        return (struct r_y16_drop){ y, false };
    }
    inc8(rival_speed_or_sway_y + 1);
    SceneAddFrameTask(TASK_FADE_MUSIC_AND_END);
    if (!(rd8(pad_buttons) & L_OR_R)) {
        wr8(title_left_by_button, 1);
    }
    return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
}

/*
 * @routine 7E:5BBF SceneTitleCalmWaves
 * WHAT IT DOES: A frame task: lets the title's waves grow lower, and ends itself when they are flat.
 * HOW: Every 32 frames their height falls by one.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
 */
struct r_y16_drop SceneTitleCalmWaves(u16 y, u16 s1)
{
    if ((rd16(frame_count) & 0x001F) != 0 || dec16(horizon_line_or_title_wave) != 0) {
        return (struct r_y16_drop){ y, false };
    }
    return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
}

/*
 * @routine 7E:5BCF SceneTitleSwing
 * WHAT IT DOES: A frame task: swings the title's large picture like a pendulum, a little less far each time,
 * and works out its matrix.
 * HOW: The cosine of an angle that grows by 7 a frame, times a width that falls by one a frame and stops at
 * 1, is added to half a turn. Cosine and sine of that times the picture's size are the matrix. The picture's
 * scroll down is what a division of 65536 by the size gives, less 256.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleSwing(void)
{
    struct r_a16_c_n part;
    u16 angle, value;

    angle = (u16)(rd16(figure_looks_shown) + 7);
    wr16(figure_looks_shown, angle);
    part = SceneCosine(angle);
    value = product(without_sign(part.a, part.n), rd16(rival_screen_x_or_sway_strength + 1)) >> 2;
    wr16(scene_scratch + 14, (u16)(without_sign(value, part.n) + SWINGS_ABOUT));
    part = SceneCosine(rd16(scene_scratch + 14));
    value = (u16)(product(part.a, rd16(view_size)) + 1);
    wr16(figure_shown_or_drift_y_frames, value);
    wr16(figure_pose_list, value);
    part = SceneSine(rd16(scene_scratch + 14));
    value = without_sign(product(without_sign(part.a, part.n), rd16(view_size)), part.n);
    wr16(drift_depth_frames, value);
    wr16(figure_motion, (u16)-value);

    wr16(scene_scratch, 0);
    wr16(scene_scratch + 6, 0);
    wr16(scene_scratch + 2, 1);
    wr16(scene_scratch + 4, rd16(view_size));
    SceneDivideLong(part.c);
    value = rd16(scene_scratch + 8);
    wr16(view_scroll_y, (u16)(value - 0x0100));
    if (dec16(rival_screen_x_or_sway_strength + 1) == 0) {
        inc16(rival_screen_x_or_sway_strength + 1);
    }
}

/*
 * @routine 7E:5C57 SceneTitleShowPicture
 * WHAT IT DOES: Puts the title's swinging picture on the screen: its matrix and its place.
 * HOW: The numbers go out a byte at a time.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleShowPicture(void)
{
    write_twice(M7A, figure_shown_or_drift_y_frames);
    write_twice(M7B, drift_depth_frames);
    write_twice(M7C, figure_motion);
    write_twice(M7D, figure_pose_list);
    write_twice(BG1HOFS, view_scroll_x);
    write_twice(BG1VOFS, view_scroll_y);
}

/*
 * @routine 7E:5C98 SceneTitleWheelIn
 * WHAT IT DOES: A frame task: brings the title's sprites round an arc to the place where they stay, and then
 * ends itself.
 * HOW: The angle falls by two a frame. Across is the cosine times 216, down the sine times 195. At the end
 * the layers shown change, the object's next script starts and the sprites stand at fixed places.
 * WAITS: no.
 * Entry: y is handed on; s1 the task's place in the list. Exit: y; drop when the task ended.
 */
struct r_y16_drop SceneTitleWheelIn(u16 y, u16 s1)
{
    enum { ARC_END = 0x0070, RADIUS_X = 0x00D8, RADIUS_Y = 0x00C3 };
    struct r_a16_c_n part;
    u16 value, angle = (u16)(rd16(player_push_left + 1) - 2);
    bool c;

    if (below(angle, ARC_END)) {
        wr16(TM, 0x0013);
        wr16(object_a_script, SCRIPT_TITLE_STANDS);
        wr16(figure_frames_left, 0x0038);
        wr16(names_column, 0x003A);
        return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
    }
    wr16(player_push_left + 1, angle);
    part = SceneCosine(angle);
    value = without_sign(product(without_sign(part.a, part.n), RADIUS_X), part.n);
    c = part.c;
    wr16(figure_frames_left, add16(value, (u16)-0x20, &c));
    part = SceneSine(rd16(player_push_left + 1));
    value = product(without_sign(part.a, part.n), RADIUS_Y);
    value = without_sign(value, (value & 0x8000) != 0);
    c = part.c;
    wr16(names_column, add16(value, (u16)-0x40, &c));
    return (struct r_y16_drop){ y, false };
}

/*
 * @routine 7E:5D01 SceneTitleDrawEmblem
 * WHAT IT DOES: A frame task: draws the title's largest group of sprites in two halves, one 64 lines below
 * the other.
 * HOW: Both from the place that the arc task moves.
 * WAITS: no.
 * Entry: nothing. Exit: the next free place in the sprite list.
 */
u16 SceneTitleDrawEmblem(void)
{
    u16 line;

    wr16(sprite_offset_x, rd16(figure_frames_left));
    wr16(sprite_offset_y, rd16(names_column));
    SceneDrawParts(TITLE_UPPER_HALF);
    line = rd16(names_column);
    wr16(sprite_offset_y, (u16)(line + 0x0040));
    return SceneDrawParts(TITLE_LOWER_HALF);
}

/*
 * @routine 7E:5D20 SceneTitleDrawLine
 * WHAT IT DOES: A frame task: draws a group of the title's sprites at a fixed place in the picture's middle.
 * HOW: Hands their description to the sprite routine.
 * WAITS: no.
 * Entry: nothing. Exit: the next free place in the sprite list.
 */
u16 SceneTitleDrawLine(void)
{
    wr16(sprite_offset_y, 0x0064);
    wr16(sprite_offset_x, 0x003A);
    return SceneDrawParts(TITLE_LINE);
}

/*
 * @routine 7E:5D32 SceneTitleDrawLateLine
 * WHAT IT DOES: A frame task that differs by version. The US one draws a block of large sprites near the
 * screen's foot for a time and then ends itself; 60 frames before that it lets the buttons end the title. The
 * Japanese one slides in the five groups of sprites.
 * HOW: The US version counts its frames down. The Japanese version is what the US version has in a routine of
 * its own.
 * WAITS: no.
 * Entry: s1 the task's place in the list. Exit: y the next free place in the sprite list; drop when the task
 * ended.
 */
struct r_y16_drop SceneTitleDrawLateLine(u16 s1)
{
#if JP
    (void)s1;
    return (struct r_y16_drop){ slide_groups(), false };
#else
    enum { LAST_SECOND = 60 };
    u16 y;

    wr16(sprite_offset_x, 0x0090);
    wr16(sprite_offset_y, 0x00B0);
    y = SceneDrawLargeParts(LATE_LINE);
    if (dec16(rival_gain_or_light_point_x + 1) == 0) {
        return (struct r_y16_drop){ SceneEndFrameTask(y, s1), true };
    }
    if (rd16(rival_gain_or_light_point_x + 1) == LAST_SECOND) {
        SceneAddFrameTask(TASK_LEAVE_BY_BUTTON);
        wr8(reset_by_buttons_off, 0);
    }
    return (struct r_y16_drop){ y, false };
#endif
}

#if !JP
/*
 * @routine 7E:5D71 SceneTitleSlideGroups
 * WHAT IT DOES: A frame task: slides five groups of sprites in from the left to their places.
 * HOW: Each has its own speed and its own goal, in sixteenths of a dot.
 * WAITS: no.
 * Entry: nothing. Exit: the next free place in the sprite list.
 */
u16 SceneTitleSlideGroups(void)
{
    return slide_groups();
}
#endif

/*
 * @routine 7E:5DA7 SceneTitleShowWaves
 * WHAT IT DOES: Called by the object's script: changes the title's screen to the layers whose columns can
 * wave.
 * HOW: Screen mode 2, whose third layer moves each column up and down, and no mosaic. The object's scroll
 * down is set too.
 * WAITS: no.
 * Entry: page the calling object's page. Exit: nothing.
 */
void SceneTitleShowWaves(u16 page)
{
    enum { MODE_2 = 0x0002, SCROLL_DOWN = 0x04 };

    wr16(BGMODE, MODE_2);
    wr16(AT(0x00, page + SCROLL_DOWN), 0xFFB9);
}

/* A colour effect of the game's common kind: which, the first colour, how many, how fast, and between what
   shades. */
static void order_colour_effect(u8 kind, u8 first, u8 count, u8 speed, u8 step, u8 from, u8 to)
{
    wr8(colour_effect_kind, kind);
    wr8(colour_effect_first, first);
    wr8(colour_effect_count, count);
    wr8(colour_effect_speed, speed);
    wr8(colour_effect_state, 0);
    wr8(colour_effect_wait, 1);
    wr8(colour_effect_step, step);
    wr8(colour_effect_from, from);
    wr8(colour_effect_to, to);
}

/*
 * @routine 7E:5DB4 SceneTitleColoursOne
 * WHAT IT DOES: Called by the object's script: starts a slow change of 16 of the title's colours.
 * HOW: Fills the first of the game's colour effects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleColoursOne(void)
{
    order_colour_effect(0x50, 0xC0, 0x10, 0x04, 0x00, 0x00, 0xFF);
}

/*
 * @routine 7E:5DE9 SceneTitleColoursTwo
 * WHAT IT DOES: Called by the object's script: starts a change of 11 of the title's colours the other way.
 * HOW: Fills the first of the game's colour effects.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleColoursTwo(void)
{
    order_colour_effect(0x40, 0xB0, 0x0B, 0x02, 0x03, 0x80, 0x00);
}

/*
 * @routine 7E:5E1E SceneTitleDrawFoot
 * WHAT IT DOES: A frame task: draws two groups of sprites side by side at the title's foot.
 * HOW: Hands their descriptions to the sprite routine.
 * WAITS: no.
 * Entry: nothing. Exit: the next free place in the sprite list.
 */
u16 SceneTitleDrawFoot(void)
{
    wr16(sprite_offset_y, 0x00D0);
    wr16(sprite_offset_x, 0x0078);
    SceneDrawParts(FOOT_GROUP_1);
    wr16(sprite_offset_x, 0x00B8);
    return SceneDrawParts(FOOT_GROUP_2);
}

/*
 * @routine 7E:5FFE SceneTitleWaves
 * WHAT IT DOES: A frame task: lets waves run through the title's picture from the middle to the right.
 * HOW: Each column takes over the height of the one to its left, and the middle one gets a new height from
 * the sine of the frame count, times the waves' size.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleWaves(void)
{
    enum { MIDDLE_COLUMN = 0x40, LAST_COLUMN = 0x7C, BASE_HEIGHT = 0x004A, FOR_LAYER_1 = 0x2000 };
    struct r_a16_c_n part;
    u16 height;
    u32 column;

    for (column = LAST_COLUMN; column >= MIDDLE_COLUMN; column -= 2) {
        wr16(scene_buffer_one + 2 + column, rd16(scene_buffer_one + column));
    }
    part = SceneSine((u16)(rd16(frame_count) << 4));
    height = without_sign(product(without_sign(part.a, part.n), rd16(horizon_line_or_title_wave)), part.n);
    wr16(scene_buffer_one + 64, ((height - BASE_HEIGHT) & 0x03FF) | FOR_LAYER_1);
}

/*
 * @routine 7E:6212 SceneTitleSendWaves
 * WHAT IT DOES: Sends the heights of the title's columns to the picture memory, and sets the third layer's
 * scroll.
 * HOW: 128 bytes go to the map the screen mode takes its column heights from.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneTitleSendWaves(void)
{
    wr16(VMADDL, 0x7000);
    wr8(DMAP7, 0x01);
    wr8(BBAD7, 0x18);
    wr16(A1T7L, 0x0C00);
    wr8(A1B7, 0x00);
    wr16(DAS7L, 0x0080);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, CHANNEL_7);
    write_twice(BG3HOFS, scene_work_44);
}
