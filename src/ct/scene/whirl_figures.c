/* The figures that circle in the whirl scene: three characters and a fixed fourth. Each has a record of 22
   bytes with its pose, its angle and distance from the middle of the screen, and where its picture lies. */
#include "ct.h"

enum {
    FIGURE_SIZE = 0x16,             /* bytes of one figure's record */
    FIGURES_END = 4 * FIGURE_SIZE,
    MIDDLE_X = 0x80,
    MIDDLE_Y = 0x70,
    FIGURE_SCRIPTS = 0xE4,          /* the bank of the characters' pose lists */
    LIST_ENDS = 0xFF,
    NO_UPLOAD = 0xFFFF
};

/* A figure's place in one of its two directions: a square's number and a dot in it, a nibble each. */
static u8 square_and_dot(u32 square, u32 dot)
{
    u8 place = (u8)(rd8(square) << 4);

    return place | rd8(dot);
}

/* The square of a signed byte, worked out by the picture chip's multiplier. */
static void square_of(u8 distance)
{
    if (distance & 0x80) {
        distance = (u8)-distance;
    }
    wr8(M7A, distance);
    wr8(M7A, 0);
    wr8(M7B, distance);
    wr8(M7B, distance);
}

/* A number from the sine table times a figure's distance: the middle byte of the product. */
static u8 along_circle(u16 wave, u16 figure)
{
    u8 distance;

    wr8(M7A, LO(wave));
    wr8(M7A, HI(wave));
    distance = rd8(DP(player_height_or_figure_distance, figure));
    wr8(M7B, distance);
    wr8(M7B, distance);
    return rd8(MPYM);
}

/*
 * @routine 7E:701E SceneFigureDrawSprites
 * WHAT IT DOES: Puts a figure of four sprites into the list of sprites for the next picture.
 * HOW: The pose's entry gives the offsets of the four sprites: a byte across and a byte down each. The tiles
 * are four in a row, two apart, from the figure's own first one. For each sprite two bits go into the list's
 * last part: whether it begins left of the screen, and the large size. The original means to move a sprite
 * that is off the screen to a place of its own, but the two tests before it let every number pass.
 * WAITS: no.
 * Entry: pose the offset of the figure's pose in the character's entry, character the offset of the
 * character's entry. Exit: the offset behind the last byte read of the pose.
 */
u16 SceneFigureDrawSprites(u16 pose, u16 character)
{
    u16 sprite, tile, column, y = 0;
    u8 bits;

    pose = (u16)(pose + rd16(figure_layouts_table + character) + 0x20);
    wr16(figure_list_pointer, pose);
    wr16(figure_list_pointer_bank, rd16(figure_layouts_table + 2 + character));
    sprite = rd16(sprite_list_next);
    tile = rd16(figure_drawn_tile);
    for (u16 i = 0; i < 4; i++) {
        wr16(sprite_table + 2 + sprite + 4 * i, (u16)(tile + 2 * i));
    }
    wr8(scene_scratch, 4);
    do {
        column = rd8(rd24(figure_list_pointer) + y);
        y++;
        column = (u16)(column + rd16(sprite_offset_x));
        wr16(sprite_table + sprite, column);
        bits = rd8(AT(0x00, rd16(sprite_bits_next)));
        bits = (u8)(0x80 | (column >> 9 & 0x40) | bits >> 2);
        wr8(AT(0x00, rd16(sprite_bits_next)), bits);
        bits = rd8(rd24(figure_list_pointer) + y);
        y++;
        wr8(sprite_table + 1 + sprite, (u8)(bits + rd8(sprite_offset_y)));
        sprite = (u16)(sprite + 4);
        if ((sprite & 0x0F) == 0) {
            inc16(sprite_bits_next);
        }
    } while (dec8(scene_scratch) != 0);
    wr16(sprite_list_next, sprite);
    return y;
}

/*
 * @routine 7E:74DD SceneFigurePoseOffset
 * WHAT IT DOES: Turns the number of a pose into its place in a character's list of poses.
 * HOW: An entry has 40 bytes.
 * WAITS: no.
 * Entry: pose its number. Exit: the offset.
 */
u16 SceneFigurePoseOffset(u8 pose)
{
    u16 eight = (u16)(pose << 3);

    wr16(scene_scratch, eight);
    return (u16)((eight << 2) + rd16(scene_scratch));
}

/*
 * @routine 7E:74EB SceneFigureCharacterOffset
 * WHAT IT DOES: Turns the number of a character into its place in the table of the characters' pose lists.
 * HOW: An entry is an address of 3 bytes.
 * WAITS: no.
 * Entry: character its number. Exit: the offset.
 */
u16 SceneFigureCharacterOffset(u8 character)
{
    wr16(scene_scratch, character);
    return (u16)((character << 1) + rd16(scene_scratch));
}

/*
 * @routine 7E:74F5 SceneFigureStartAll
 * WHAT IT DOES: Sets up the four figures of the whirl scene: the three characters that are there, and the
 * fourth, which is always character number 6.
 * HOW: The place each stood at and its pose come from what the part of the game before left for it: five
 * bytes a figure, the squares across and down, the dots across and down, and the pose. Each figure has its
 * own piece of video memory and its own sprite tiles and colors. The place is then turned into an angle and a
 * distance.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFigureStartAll(void)
{
    static const u16 picture_places[4] = { 0x0080, 0x0200, 0x0280, 0x1880 };
    static const u16 first_tiles[4] = { 0x3A08, 0x3C20, 0x3E28, 0x3388 };
    u16 figure = 0;

    for (u16 i = 0; i < 4; i++) {
        u32 stood = figures_stood + 5 * i;
        u8 pose = rd8(stood + 4);
        u16 character;

        wr8(DP(player_place_or_figure_pose, figure), pose);
        wr8(DP(figure_shown_or_drift_y_frames, figure), pose);
        character = i < 3 ? rd16(party_members + i) : 6;
        wr16(DP(figure_character, figure), character);
        SceneFigurePickMotion(LO(character), figure);
        wr16(DP(figure_tiles_at_or_flyer_scale, figure), picture_places[i]);
        wr16(DP(figure_pose_list, figure), 0x3000);
        wr16(DP(figure_tile_or_drift_x_frames, figure), first_tiles[i]);
        wr8(DP(figure_x, figure), square_and_dot(stood, stood + 2));
        wr8(DP(player_limit_ahead_or_figure_y, figure), square_and_dot(stood + 1, stood + 3));
        SceneFigureToCircle(figure);
        figure = (u16)(figure + FIGURE_SIZE);
    }
}

/*
 * @routine 7E:762E SceneFigurePickMotion
 * WHAT IT DOES: Gives a figure the motion that belongs to its character.
 * HOW: A table of one byte a character holds the number of the motion. The number shown is set to another
 * one, so that the motion starts from its beginning.
 * WAITS: no.
 * Entry: character its number (the low three bits count), figure the offset of the record. Exit: nothing.
 */
void SceneFigurePickMotion(u8 character, u16 figure)
{
    u8 motion = rd8(character_whirl_motions + (character & 7));

    wr8(DP(figure_motion, figure), motion);
    wr8(DP(player_right_or_figure_motion, figure), (u8)(motion + 1));
}

/*
 * @routine 7E:7649 SceneFigureToCircle
 * WHAT IT DOES: Works out at which angle and how far from the middle of the screen a figure stands.
 * HOW: The angle comes from the routine for it. The distance is the root of the sum of the two squares, which
 * the picture chip multiplies.
 * WAITS: no.
 * Entry: figure the offset of the record. Exit: nothing.
 */
void SceneFigureToCircle(u16 figure)
{
    u16 across, down, sum;
    bool carry = false;

    down = (u16)((rd16(DP(player_limit_ahead_or_figure_y, figure)) & 0xFF) - MIDDLE_Y);
    wr16(scene_scratch + 4, down);
    across = (u16)((rd16(DP(figure_x, figure)) & 0xFF) - MIDDLE_X);
    wr16(scene_scratch + 6, across);
    wr16(DP(player_width_or_figure_angle, figure), SceneFigureAngle(across, down));
    square_of(rd8(scene_scratch + 4));
    sum = rd16(MPYL);
    square_of(rd8(scene_scratch + 6));
    sum = add16(sum, rd16(MPYL), &carry);
    SceneSquareRoot(sum, carry);
    wr8(DP(player_height_or_figure_distance, figure), LO(rd16(scene_scratch)));
}

/*
 * @routine 7E:76A5 SceneFigureCircle
 * WHAT IT DOES: Moves the three characters on along their circles, one step a frame.
 * HOW: One angle is added to those of all three; the object that leads the scene gives its speed. The third
 * figure is done by going on into the routine for one. The fourth figure stays where it is.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneFigureCircle(void)
{
    u16 turned = rd16(figures_turned_or_flyer_frames);

    wr16(figures_turned_or_flyer_frames, (u16)(turned + rd16(object_b_work_04)));
    SceneFigurePlace(0);
    SceneFigurePlace(FIGURE_SIZE);
    SceneFigurePlace(2 * FIGURE_SIZE);
}

/*
 * @routine 7E:76BC SceneFigurePlace
 * WHAT IT DOES: Works out where one figure stands on its circle and which way it looks.
 * HOW: The quarter of the circle, taken an eighth further on, picks the way it looks from a table. The
 * distance times the cosine and the sine of the angle, added to the middle of the screen, gives the place.
 * The carry left by the sine routine (the second half of the circle) is added too.
 * WAITS: no.
 * Entry: figure the offset of the record. Exit: nothing.
 */
void SceneFigurePlace(u16 figure)
{
    u16 angle = rd16(figures_turned_or_flyer_frames);
    struct r_a16_c_n wave;
    u8 looks;

    angle = (u16)(angle + rd16(DP(player_width_or_figure_angle, figure)));
    looks = rd8(VER(circle_looks, circle_looks_jp) + ((u16)(angle + 0x80) >> 8 & 3));
    wr8(DP(scene_work_65, figure), looks & 3);
    wave = SceneCosine(angle);
    wr8(DP(figure_x, figure), (u8)(along_circle(wave.a, figure) + MIDDLE_X + wave.c));
    angle = rd16(figures_turned_or_flyer_frames);
    angle = (u16)(angle + rd16(DP(player_width_or_figure_angle, figure)));
    wave = SceneSine(angle);
    wr8(DP(player_limit_ahead_or_figure_y, figure), (u8)(along_circle(wave.a, figure) + MIDDLE_Y + wave.c));
}

/*
 * @routine 7E:7721 SceneFigureDrawAll
 * WHAT IT DOES: Draws the four figures, and gets the picture of one of them ready if its pose has changed.
 * HOW: Beginning with the figure whose turn it is, looks for one whose pose is not the one in video memory;
 * the first found has its tiles put together in work RAM for the next vertical blank, and the turn passes to
 * the next. So no more than one picture a frame is sent. Then puts all four into the sprite list and moves
 * their poses on.
 * WAITS: no.
 * Entry: nothing. Exit: the Y register as the last figure left it, which goes on to the next task.
 */
u16 SceneFigureDrawAll(void)
{
    u16 figure, character, pose, y = 0;

    wr16(figure_upload_place, NO_UPLOAD);
    wr16(figures_left_or_flyer_width, 4);
    figure = rd16(figure_turn_or_roll_fast);
    do {
        u8 now = rd8(DP(player_place_or_figure_pose, figure));

        if (now != rd8(DP(figure_shown_or_drift_y_frames, figure))) {
            wr8(DP(figure_shown_or_drift_y_frames, figure), now);
            wr16(figure_upload_place, rd16(DP(figure_tiles_at_or_flyer_scale, figure)));
            character = SceneFigureCharacterOffset(LO(rd16(DP(figure_character, figure))));
            pose = SceneFigurePoseOffset(LO(rd16(DP(player_place_or_figure_pose, figure))));
            SceneFigureBuildPicture(pose, character, PTR(figure_tiles));
            SceneFigureNextTurn(figure);
            break;
        }
        figure = SceneFigureNextTurn(figure);
    } while (dec16(figures_left_or_flyer_width) != 0);
    for (figure = 0; figure != FIGURES_END; figure = (u16)(figure + FIGURE_SIZE)) {
        y = SceneFigureDraw(figure);
        y = SceneFigureStepPose(figure, y);
    }
    return y;
}

/*
 * @routine 7E:7774 SceneFigureNextTurn
 * WHAT IT DOES: Passes the turn to have its picture looked at to the next figure.
 * HOW: Behind the fourth comes the first.
 * WAITS: no.
 * Entry: figure the offset of the record. Exit: the offset of the next.
 */
u16 SceneFigureNextTurn(u16 figure)
{
    figure = (u16)(figure + FIGURE_SIZE);
    if (figure == FIGURES_END) {
        figure = 0;
    }
    wr16(figure_turn_or_roll_fast, figure);
    return figure;
}

/*
 * @routine 7E:7787 SceneFigureDraw
 * WHAT IT DOES: Puts one figure into the sprite list, in the pose whose picture is in video memory.
 * HOW: Writes the figure's first tile into the instruction of the drawing routine that loads it, and hands
 * over the place.
 * WAITS: no.
 * Entry: figure the offset of the record. Exit: the Y register as the drawing left it.
 */
u16 SceneFigureDraw(u16 figure)
{
    u16 pose, character;

    wr16(figure_drawn_tile, rd16(DP(figure_tile_or_drift_x_frames, figure)));
    wr16(sprite_offset_x, rd16(DP(figure_x, figure)) & 0xFF);
    wr16(sprite_offset_y, rd16(DP(player_limit_ahead_or_figure_y, figure)) & 0xFF);
    pose = SceneFigurePoseOffset(LO(rd16(DP(figure_shown_or_drift_y_frames, figure))));
    character = SceneFigureCharacterOffset(LO(rd16(DP(figure_character, figure))));
    return SceneFigureDrawSprites(pose, character);
}

/*
 * @routine 7E:77AE SceneFigureStepPose
 * WHAT IT DOES: Moves a figure's motion on: when the time of a pose is up, the next pose of the list comes.
 * HOW: Two lists run side by side, one of poses and one of their times. $FF ends the poses. The lists start
 * again then, and also when the figure has got another motion. When it looks another way the next pose comes
 * at once.
 * WAITS: no.
 * Entry: figure the offset of the record, y a register that is handed on. Exit: y, or the way the figure
 * looks when the lists were started again.
 */
u16 SceneFigureStepPose(u16 figure, u16 y)
{
    u8 motion = rd8(DP(figure_motion, figure));
    bool restart = motion != rd8(DP(player_right_or_figure_motion, figure));
    u8 pose = 0;

    if (!restart) {
        u8 looks = rd8(DP(scene_work_65, figure));

        if (looks == rd8(DP(figure_looks_shown, figure)) && dec8(DP(figure_frames_left, figure)) != 0) {
            return y;
        }
        pose = rd8(AT(FIGURE_SCRIPTS, rd16(DP(figure_pose_list, figure))));
        restart = pose == LIST_ENDS;
    }
    if (restart) {
        wr8(DP(figure_looks_shown, figure), rd8(DP(scene_work_65, figure)));
        wr8(DP(player_right_or_figure_motion, figure), rd8(DP(figure_motion, figure)));
        y = SceneFigureFindMotion(figure);
        pose = rd8(AT(FIGURE_SCRIPTS, rd16(DP(figure_pose_list, figure))));
    }
    wr8(DP(player_place_or_figure_pose, figure), pose);
    wr8(DP(figure_frames_left, figure), rd8(AT(FIGURE_SCRIPTS,
        rd16(DP(player_hidden_or_figure_times, figure)))));
    inc16(DP(figure_pose_list, figure));
    inc16(DP(player_hidden_or_figure_times, figure));
    return y;
}

/*
 * @routine 7E:77E7 SceneFigureFindMotion
 * WHAT IT DOES: Finds the lists of poses and of times of a figure's motion.
 * HOW: Two tables with a word a character give the start of its lists. A motion takes four bytes of either.
 * The pose list has four parts of the same length, one for each way to look; the length is worked out from
 * where the next character's list starts.
 * WAITS: no.
 * Entry: figure the offset of the record. Exit: the way the figure looks, 0 to 3 (it is left in Y).
 */
u16 SceneFigureFindMotion(u16 figure)
{
    u16 character, motion, times, length, list, looks;

    character = (u16)((rd16(DP(figure_character, figure)) & 0xFF) << 1);
    wr16(scene_scratch + 6, rd16(figure_movements_table + character));
    motion = (u16)((rd16(DP(figure_motion, figure)) & 0xFF) << 2);
    wr16(scene_scratch + 2, motion);
    times = (u16)(motion + rd16(figure_durations_table + character));
    wr16(DP(player_hidden_or_figure_times, figure), times);
    wr16(scene_scratch + 4, times);
    length = rd16(figure_movements_table + 2 + character);
    length = (u16)(length - rd16(scene_scratch + 6));
    wr16(scene_scratch + 10, length >> 1);
    wr16(scene_scratch + 8, length >> 2);
    looks = rd16(DP(scene_work_65, figure)) & 0xFF;
    list = rd16(scene_scratch + 6);
    if (looks >= 2) {
        list = (u16)(list + rd16(scene_scratch + 10));
    }
    if (looks == 1 || looks > 2) {
        list = (u16)(list + rd16(scene_scratch + 8));
    }
    list = (u16)(list + rd16(scene_scratch + 2));
    wr16(DP(figure_pose_list, figure), list);
    return looks;
}

/*
 * @routine 7E:7868 SceneFigureUpload
 * WHAT IT DOES: Sends the picture of the figure whose pose has changed to video memory, if there is one.
 * HOW: Two copies of 256 bytes, the upper and the lower half of the tiles; the second goes on in work RAM
 * where the first stopped.
 * WAITS: no; it runs in the vertical blank.
 * Entry: nothing. Exit: nothing.
 */
void SceneFigureUpload(void)
{
    u16 place = rd16(figure_upload_place);

    if (place == NO_UPLOAD) {
        return;
    }
    wr16(VMADDL, place);
    wr16(DMAP7, 0x1801);
    wr16(A1T7L, PTR(figure_tiles));
    wr8(A1B7, 0);
    wr16(DAS7L, 0x0100);
    wr8(VMAIN, 0x80);
    wr8(MDMAEN, 0x80);
    place = rd16(figure_upload_place);
    wr16(VMADDL, (u16)(place + 0x0100));
    wr16(DAS7L, 0x0100);
    wr8(MDMAEN, 0x80);
}
