/* The bike race's sprites: where the two bikes stand on the screen and how large, their pictures, the course
   gauge's markers, the boosts left and the numbers. */
#include "ct.h"

enum {
    ANGLE_QUARTER = 0x0100,
    SMALLEST = 0x0040,          /* no bike is shown smaller than this */
    SIZE_MASK = 0x0FFF,
    ONLY_THE_BIKES = 0x0040,    /* scene flag: no course gauge, no boosts, no numbers */
    ROAD_CENTRE = 0x0040,       /* places across the road are counted from here when they are turned */
    IDLE = 0,
    TO_BE_SCALED = 1,           /* a bike's picture request */
    SCALED = 2,
    RETURN_OPCODE = 0x60
};

/* The original goes by the top bit of the difference, not by the carry. */
static bool below(u16 a, u16 b)
{
    return ((u16)(a - b) & 0x8000) != 0;
}

/* A signed product of two scene numbers, whole part. */
static u16 product(u16 turned, u16 factor, u8 *x)
{
    wr16(scene_scratch, turned);
    wr16(scene_scratch + 2, factor);
    *x = SceneMultiplySigned();
    return rd16(scene_scratch + 4);
}

/* How far a bike is from the view's centre, lengthways: the lead, or what was kept of it when the race ended.
   */
static u16 lengthways(bool kept_in_other_form_only)
{
    u16 lead = rd16(player_lead);

    if (rd16(race_step) != 0 && (!kept_in_other_form_only || rd16(scene_work_44) != 0)) {
        lead = rd16(kept_lead);
    }
    return lead;
}

/*
 * @routine 7E:4D0D SceneRaceProjectBikes
 * WHAT IT DOES: Works out where both bikes stand on the screen, seen from the turning camera, and how large
 * they are.
 * HOW: The sine and cosine of the view's direction are kept with both signs, and both bikes' places are
 * turned by them. Which bike is then put on the screen first goes by these places, because each search for a
 * road line starts from the line found before.
 * WAITS: no.
 * Entry: y passes through and out again, c goes into the first sum. Exit: y.
 */
u16 SceneRaceProjectBikes(u8 y, bool c)
{
    struct r_a16_c_n part;
    struct r_x8_c turned;
    struct r_x8_y16_c shown;
    u16 player, rival, angle;
    u8 x;

    angle = add16((u16)-rd16(view_angle), ANGLE_QUARTER, &c);
    wr16(scene_scratch, angle);
    part = SceneCosine(angle);
    wr16(heading_cosine, part.a);
    wr16(heading_cosine_negative, (u16)-part.a);
    part = SceneSine(rd16(scene_scratch));
    wr16(heading_sine, part.a);
    wr16(heading_sine_negative, (u16)-part.a);
    turned = SceneRaceTurnPlayer();
    x = SceneRaceTurnRival(turned.x, turned.c);
    wr16(line_searched_last, rd16(horizon_line_or_title_wave));
    player = rd16(player_screen_y_or_roll_line);
    rival = rd16(rival_screen_y_or_sway_x);
    c = player >= rival;
    if (below(player, rival)) {
        shown = SceneRaceShowPlayer(x, y, c);
        shown = SceneRaceShowRival(shown.x, shown.y, shown.c);
    } else {
        shown = SceneRaceShowRival(x, y, c);
        shown = SceneRaceShowPlayer(shown.x, (u8)shown.y, shown.c);
    }
    return shown.y;
}

/*
 * @routine 7E:4D4E SceneRaceTurnPlayer
 * WHAT IT DOES: Turns the player's place on the road by the view's direction: across the view, and into it.
 * HOW: The lead over the rival (after the end the value kept) and the place across the road, counted from the
 * middle, are multiplied by sine and cosine and added.
 * WAITS: no.
 * Entry: nothing. Exit: x what the last product leaves, c the last sum's carry.
 */
struct r_x8_c SceneRaceTurnPlayer(void)
{
    u16 first, second, factor;
    bool c = false;
    u8 x;

    factor = rd16(heading_sine);
    first = product(factor, lengthways(false), &x);
    factor = rd16(heading_cosine);
    second = product(factor, (u16)(rd16(whirl_wave_angle) - ROAD_CENTRE), &x);
    wr16(scene_work_46, (u16)(first + second));

    factor = rd16(heading_cosine);
    first = product(factor, lengthways(false), &x);
    factor = rd16(heading_sine_negative);
    second = product(factor, (u16)(rd16(whirl_wave_angle) - ROAD_CENTRE), &x);
    wr16(player_screen_y_or_roll_line, add16(first, second, &c));
    return (struct r_x8_c){ x, c };
}

/*
 * @routine 7E:4DA5 SceneRaceTurnRival
 * WHAT IT DOES: Turns the rival's place on the road by the view's direction: across the view, and into it.
 * HOW: As SceneRaceTurnPlayer, with the signs of the lead changed about; the value kept at the end counts
 * only in the race's other form. Nothing happens once the rival is out of the picture. Carries run from sum
 * to sum.
 * WAITS: no.
 * Entry: x is handed on, c goes into the first sum. Exit: x what the last product leaves.
 */
u8 SceneRaceTurnRival(u8 x, bool c)
{
    u16 first, second, factor;

    if (rd16(rival_gone) != 0) {
        return x;
    }
    factor = rd16(heading_sine_negative);
    first = product(factor, lengthways(true), &x);
    factor = rd16(heading_cosine);
    second = product(factor, add16(rd16(rival_side_or_light_height + 1), (u16)-ROAD_CENTRE, &c), &x);
    wr16(rival_screen_x_or_sway_strength, add16(first, second, &c));

    factor = rd16(heading_cosine_negative);
    first = product(factor, lengthways(true), &x);
    factor = rd16(heading_sine_negative);
    second = product(factor, add16(rd16(rival_side_or_light_height + 1), (u16)-ROAD_CENTRE, &c), &x);
    wr16(rival_screen_y_or_sway_x, add16(first, second, &c));
    return x;
}

/* The distance the divider has just worked out is kept; half of it, but never too little, is handed back. */
static u16 keep_distance(u32 place, bool *c)
{
    u16 distance = rd16(RDDIVL) & SIZE_MASK;

    wr16(place, distance);
    distance >>= 1;
    *c = distance >= SMALLEST;
    return *c ? distance : SMALLEST;
}

/* How large something of a given size looks from a distance. */
static u16 seen_from(u16 distance, u16 size, bool *c)
{
    wr16(scene_scratch + 2, distance);
    *c = SceneDivideHighByte(size, *c);
    return rd16(scene_scratch + 4);
}

/* A place across the view, made smaller by the distance; the whole part is left in the scratch product. */
static void shrink_across(u16 scale, u32 across, bool *c)
{
    *c = (scale & 0x8000) != 0;
    wr16(scene_scratch, (u16)(scale << 1));
    wr16(scene_scratch + 2, rd16(across));
    SceneMultiplySignedWords(0);
}

/* From the middle of a picture, which waits in the scratch word, to its left edge. */
static u16 left_edge(u32 width, bool *c)
{
    u16 value = rd16(width);

    *c = value & 1;
    wr16(scene_scratch, value >> 1);
    value = rd16(scene_scratch + 2);
    return sub16(value, rd16(scene_scratch), c);
}

/*
 * @routine 7E:4E06 SceneRaceShowPlayer
 * WHAT IT DOES: Puts the player's bike on the screen: its line, how far away it is, and the box it fills.
 * HOW: The road line it stands on gives a divisor, and that the distance. The height is $0C00 and the width
 * $1000 over half the distance. The column is the place across the view made smaller by the distance, from
 * the screen's middle, less half the width.
 * WAITS: only as long as the divider needs.
 * Entry: x and y pass through SceneRaceFindLine, c goes into its first sum. Exit: x, y and the last sum's
 * carry.
 */
struct r_x8_y16_c SceneRaceShowPlayer(u8 x, u8 y, bool c)
{
    enum { SCREEN_MIDDLE = 0x0080 };
    struct r_a16_x16_y16_c line;
    u16 sum, distance, value;

    wr16(scene_scratch, rd16(player_screen_y_or_roll_line));
    line = SceneRaceFindLine(x, y, c);
    wr16(WRDIVB, line.a);
    c = line.c;
    sum = add16(line.a, rd16(scene_scratch + 8), &c);
    wr16(player_screen_y_or_roll_line, (u16)(sum - rd16(player_height_or_figure_distance)));
    distance = keep_distance(object_b_work_00, &c);
    wr16(scene_scratch + 12, distance);
    value = seen_from(distance, 0x0C00, &c);
    wr16(player_height_or_figure_distance, value);
    c = false;
    wr16(player_foot, add16(value, rd16(player_screen_y_or_roll_line), &c));
    value = seen_from(rd16(scene_scratch + 12), 0x1000, &c);
    wr16(player_width_or_figure_angle, value & 0x00FF);
    value = seen_from(rd16(object_b_work_00), 0x8000, &c);
    shrink_across(value, scene_work_46, &c);
    wr16(scene_scratch + 2, (u16)(rd16(scene_scratch + 6) + SCREEN_MIDDLE));
    value = left_edge(player_width_or_figure_angle, &c);
    wr16(scene_work_46, value);
    c = false;
    wr16(player_right_or_figure_motion, add16(value, rd16(player_width_or_figure_angle), &c));
    return (struct r_x8_y16_c){ (u8)line.x, line.y, c };
}

/*
 * @routine 7E:4E7D SceneRaceShowRival
 * WHAT IT DOES: Puts the rival's bike on the screen: its line, how far away it is, and the box it fills.
 * HOW: As SceneRaceShowPlayer; here the picture is as wide as high. Nothing happens once the rival is out of
 * the picture. Carries run from sum to sum.
 * WAITS: only as long as the divider needs.
 * Entry: x and y pass through SceneRaceFindLine, c goes into its first sum. Exit: x, y and the last sum's
 * carry.
 */
struct r_x8_y16_c SceneRaceShowRival(u8 x, u16 y, bool c)
{
    enum { SCREEN_MIDDLE = 0x0080 };
    struct r_a16_x16_y16_c line;
    u16 sum, distance, value;

    if (rd16(rival_gone) != 0) {
        return (struct r_x8_y16_c){ x, y, c };
    }
    wr16(scene_scratch, rd16(rival_screen_y_or_sway_x));
    line = SceneRaceFindLine(x, (u8)y, c);
    wr16(WRDIVB, line.a);
    c = line.c;
    sum = add16(line.a, rd16(scene_scratch + 8), &c);
    wr16(rival_screen_y_or_sway_x, (u16)(sum - rd16(rival_height)));
    distance = keep_distance(object_b_work_0c, &c);
    value = seen_from(distance, 0x0C00, &c) & 0x00FF;
    wr16(rival_width_or_number_port, value);
    wr16(rival_height, value);
    value = seen_from(rd16(object_b_work_0c), 0x8000, &c);
    shrink_across(value, rival_screen_x_or_sway_strength, &c);
    wr16(scene_scratch + 2, add16(rd16(scene_scratch + 6), SCREEN_MIDDLE, &c));
    value = left_edge(rival_width_or_number_port, &c);
    wr16(rival_screen_x_or_sway_strength, value);
    wr16(rival_right_edge, add16(value, rd16(rival_width_or_number_port), &c));
    value = rd16(rival_screen_y_or_sway_x);
    wr16(rival_foot, add16(value, rd16(rival_height), &c));
    return (struct r_x8_y16_c){ (u8)line.x, line.y, c };
}

/*
 * @routine 7E:4EEB SceneRaceFindLine
 * WHAT IT DOES: Finds the screen line on which a place on the road shows, and the divisor that gives its
 * distance.
 * HOW: The depth into the view picks an entry of a table. An entry still empty is searched for by dividing
 * the view's length by one line number after the other, and kept. The line picked is remembered as the next
 * search's start. The divisor is the line times what lies between the horizon and the screen's foot.
 * WAITS: only as long as the divider needs.
 * Entry: the turned place in the first scratch word; x and y pass through where the table is not used; c goes
 * into the first sum. Exit: a the product's upper word, x the line, y the table's index, c the last
 * difference's carry.
 */
struct r_a16_x16_y16_c SceneRaceFindLine(u8 x, u8 y, bool c)
{
    struct r_x8_c found;
    u16 length, depth, offset;
    u8 start;

    length = rd16(view_size) & 0x00FF;
    wr16(scene_scratch + 2, length);
    wr16(WRDIVL, (u16)(length << 8));
    depth = (u16)-rd16(scene_scratch);
    depth = add16(W(depth, HI(depth)), rd16(view_scroll_y), &c) & 0x00FF;
    if (depth != 0) {
        depth = add16(depth, rd16(scene_scratch + 2), &c);
        wr16(scene_scratch + 4, depth);
        y = LO(depth);
        x = rd8(road_line_of_depth + y);
        if (x == 0) {
            start = rd8(line_searched_last);
            wr8(WRDIVB, start);
            found = SceneFindDivisor(start);
            y = rd8(scene_scratch + 4);
            x = found.x;
            c = found.c;
            wr8(road_line_of_depth + y, x);
        }
    }
    offset = rd16(horizon_line_or_title_wave);
    offset = sub16(offset, rd16(ground_nearness), &c);
    wr16(scene_scratch + 8, offset);
    wr16(scene_scratch + 14, offset);
    wr16(line_searched_last, x);
    dec16(line_searched_last);
    wr16(scene_scratch, (u16)(x << 8));
    wr16(scene_scratch + 2, sub16(0x00E0, rd16(scene_scratch + 8), &c));
    SceneMultiply(0);
    wr16(scene_scratch + 8, rd16(scene_scratch + 14));
    return (struct r_a16_x16_y16_c){ rd16(scene_scratch + 6), x, y, c };
}

/*
 * @routine 7E:4F54 SceneRaceDraw
 * WHAT IT DOES: Draws the bike race's sprites for one frame, the bike nearer to the camera in front of the
 * other.
 * HOW: The view's direction picks one of eight pictures of a bike. The bikes' markers on the course gauge
 * come first, then the numbers, then the bikes; one form of the scene has only the bikes. The multiplier is
 * given the length of the gauge.
 * WAITS: only as long as the multiplier needs.
 * Entry: y is handed on, c goes into the first sum. Exit: y the next free place in the sprite list.
 */
u16 SceneRaceDraw(u16 y, bool c)
{
    u16 view, player, rival;
    bool only_the_bikes;

    view = add16(rd16(view_angle), 0x0040, &c) >> 7;
    view = (u16)(view + rd16(matrix_c_or_turn_added));
    c = (view & 0x8000) != 0;
    wr16(scene_scratch + 14, (u16)(view << 1) & 0x000E);
    if (rd16(bike_pictures_change) == 0) {
        wr16(matrix_a_or_phase, 0);
    }
    wr16(WRMPYA, sub16(rd8(gauge_length_operand), 0x0021, &c));
    player = rd16(player_foot);
    rival = rd16(rival_foot);
    only_the_bikes = (rd16(scene_number) & ONLY_THE_BIKES) != 0;
    if (below(player, rival)) {
        if (!only_the_bikes) {
            SceneRaceMarkRival();
            SceneRaceMarkPlayer();
            y = SceneRaceDrawNumbers();
        }
        y = SceneRaceDrawRival(y);
        return SceneRaceDrawPlayer(y);
    }
    if (!only_the_bikes) {
        SceneRaceMarkPlayer();
        SceneRaceMarkRival();
        y = SceneRaceDrawNumbers();
    }
    y = SceneRaceDrawPlayer(y);
    return SceneRaceDrawRival(y);
}

/*
 * @routine 7E:4FAD SceneRaceDrawPlayer
 * WHAT IT DOES: Asks for the player's bike picture in its present size, and draws the bike's sprites.
 * HOW: While a request waits, nothing new is asked for. A finished one is told to the vertical blank, and the
 * next is made: the picture by the view's direction, by which way the bike is steered, and by two phases that
 * take turns; the size from the distance. The number of sprites drawn goes by the size too: they come from a
 * list that is cut short when the bike is small. Nothing is drawn while the bike is hidden.
 * WAITS: no.
 * Entry: y is handed on. Exit: y the next free place in the sprite list.
 */
u16 SceneRaceDrawPlayer(u16 y)
{
    u16 view, distance, picture, state;
    u8 sprites;
    bool c;

    state = rd16(flight_scroll_y);
    if (state != TO_BE_SCALED) {
        if (state == SCALED) {
            wr16(flight_scroll_y, IDLE);
            inc16(player_picture_ready);
        }
        view = rd16(scene_scratch + 14);
        wr16(scene_scratch, view);
        wr16(line_scroll_sky_x, rd16(bike_picture_sizes + view));
        wr16(line_scroll_ground_y, rd16(bike_picture_starts + view));
        distance = rd16(flight_centre_x);
        if (below(distance, 0x0080)) {
            sprites = LO(rd16(bike_sprite_counts + view));
        } else {
            sprites = below(distance, 0x0100) ? 5 : 2;
        }
        wr8(player_bike_sprites, sprites);
        distance = rd16(object_b_work_00);
        if (below(distance, 0x0080)) {
            distance = 0x0080;
            wr16(object_b_work_00, distance);
        }
        wr16(flight_centre_x, distance >> 1);
        inc16(matrix_a_or_phase);
        if (rd16(matrix_a_or_phase) & 1) {
            wr16(scene_scratch, (u16)(rd16(scene_scratch) + 0x0010));
        }
        picture = rd16(player_steers);
        c = (picture >> 11) & 1;
        picture = add16((u16)(picture << 5), rd16(scene_scratch), &c);
        wr16(line_scroll_ground_x, rd16(player_bike_pictures + picture));
        wr16(scene_buffer_two, 4);
        wr16(flight_scroll_y, TO_BE_SCALED);
    }
    if (rd16(player_hidden_or_figure_times) == 0) {
        wr16(sprite_offset_x, rd16(scene_work_46));
        wr16(sprite_offset_y, rd16(player_screen_y_or_roll_line));
        y = SceneDrawLargeParts(PTR(player_bike_sprites));
    }
    return y;
}

/*
 * @routine 7E:5047 SceneRaceDrawRival
 * WHAT IT DOES: Asks for the rival's bike picture in its present size, and draws the bike's sprites.
 * HOW: As SceneRaceDrawPlayer; the rival's picture does not change when it is steered, and its two phases are
 * the other way about.
 * WAITS: no.
 * Entry: y is handed on. Exit: y the next free place in the sprite list.
 */
u16 SceneRaceDrawRival(u16 y)
{
    u16 distance, picture, state;
    u8 sprites;

    state = rd16(flight_offset_x);
    if (state != TO_BE_SCALED) {
        if (state == SCALED) {
            wr16(flight_offset_x, IDLE);
            inc16(rival_ready_or_flyer_height);
        }
        distance = (rd16(object_b_work_0c) >> 1) & SIZE_MASK;
        if (distance < SMALLEST) {
            distance = SMALLEST;
            wr16(object_b_work_0c, distance);
        }
        wr16(roll_line + 2, distance);
        if (rd16(roll_line + 2) < 0x0080) {
            sprites = 10;
        } else {
            sprites = rd16(roll_line + 2) < 0x0100 ? 5 : 2;
        }
        wr8(rival_bike_sprites, sprites);
        picture = rd16(scene_scratch + 14);
        if (!(rd16(matrix_a_or_phase) & 1)) {
            picture = (u16)(picture + 0x0010);
        }
        wr16(flight_offset_y, rd16(rival_bike_pictures + picture));
        wr16(roll_line + 6, 0x0600);
        wr16(roll_line, 0x0030);
        wr16(rival_request_or_sky_scroll_y, 3);
        wr16(flight_offset_x, TO_BE_SCALED);
    }
    if (rd16(rival_hidden) == 0) {
        wr16(sprite_offset_x, rd16(rival_screen_x_or_sway_strength));
        wr16(sprite_offset_y, rd16(rival_screen_y_or_sway_x));
        y = SceneDrawLargeParts(PTR(rival_bike_sprites));
    }
    return y;
}

/*
 * @routine 7E:50D3 SceneRaceGaugeColumn
 * WHAT IT DOES: Works out how far along the course gauge a bike's marker stands.
 * HOW: An eighth of the place times the gauge's length, which the multiplier already has, is taken from the
 * right end.
 * WAITS: only as long as the multiplier needs.
 * Entry: place the bike's place along the course. Exit: nothing.
 */
void SceneRaceGaugeColumn(u16 place)
{
    u16 end;

    wr16(WRMPYB, place >> 3);
    end = (u16)(rd8(gauge_end_operand) + 5);
    wr16(sprite_offset_x, (u16)(end - rd16(RDMPYH)));
}

/*
 * @routine 7E:50E7 SceneRaceGaugeLine
 * WHAT IT DOES: Works out the line of a bike's marker on the course gauge from its place across the road.
 * HOW: An eighth of the place, from line 192.
 * WAITS: no.
 * Entry: place the bike's place across the road. Exit: nothing.
 */
void SceneRaceGaugeLine(u16 place)
{
    wr16(sprite_offset_y, (u16)((place >> 3) + 0x00C0));
}

/*
 * @routine 7E:50F1 SceneRaceMarkRival
 * WHAT IT DOES: Draws the rival's marker on the course gauge.
 * HOW: Finds its place, then SceneRaceDrawMarker.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceMarkRival(void)
{
    enum { RIVAL_MARKER = 0x538D };

    SceneRaceGaugeColumn(rd16(light_corner_3_height));
    SceneRaceGaugeLine(rd16(rival_side_or_light_height + 1));
    SceneRaceDrawMarker(RIVAL_MARKER);
}

/*
 * @routine 7E:5100 SceneRaceMarkPlayer
 * WHAT IT DOES: Draws the player's marker on the course gauge.
 * HOW: Finds its place, then SceneRaceDrawMarker.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void SceneRaceMarkPlayer(void)
{
    enum { PLAYER_MARKER = 0x5391 };

    SceneRaceGaugeColumn(rd16(figure_character));
    SceneRaceGaugeLine(rd16(whirl_wave_angle));
    SceneRaceDrawMarker(PLAYER_MARKER);
}

/*
 * @routine 7E:510D SceneRaceDrawMarker
 * WHAT IT DOES: Draws one marker on the course gauge while the race is running.
 * HOW: A lost race puts a return over this routine's first instruction, which switches it off for good; a won
 * one is seen by the race's step.
 * WAITS: no.
 * Entry: sprite where the marker's sprite is described. Exit: nothing.
 */
void SceneRaceDrawMarker(u16 sprite)
{
    if (rd8(marker_opcode) == RETURN_OPCODE) {
        return;
    }
    if (rd16(race_step) == 0) {
        SceneDrawPart(sprite);
    }
}

/*
 * @routine 7E:5116 SceneRaceDrawNumbers
 * WHAT IT DOES: Draws the boosts left, the race's fixed sprites, the way still to go and the points.
 * HOW: The boosts stand side by side from the right; when one alone is left it looks different as long as the
 * gauge is full. The way left is what the player lacks to the end of the course, less a number that itself
 * counts down once in 64 frames. It shows 0 when it would be 1001 or more, and after the race. Points below
 * zero are set to 0, and half of them are shown.
 * WAITS: only as long as the divider needs.
 * Entry: nothing. Exit: y the next free place in the sprite list.
 */
u16 SceneRaceDrawNumbers(void)
{
    enum {
        MOST_SHOWN = 1000,
        BOOST_READY = 0x5385,   /* the descriptions of the sprites */
        BOOST_WAITING = 0x5389,
        LARGE_SPRITES = 0x5395,
        SMALL_SPRITES = 0x53AE
    };
    u16 boosts, sprite, left, number;
    bool c;

    wr16(sprite_offset_y, 0x00D0);
    wr16(sprite_offset_x, 0x00EA);
    boosts = rd16(boosts_left);
    if (boosts != 0) {
        wr16(scene_scratch, boosts);
        do {
            sprite = BOOST_WAITING;
            if (rd16(scene_scratch) == 1 && rd16(boost_wait) == 0) {
                sprite = BOOST_READY;
            }
            SceneDrawPart(sprite);
            wr16(sprite_offset_x, (u16)(rd16(sprite_offset_x) - 8));
        } while (dec16(scene_scratch) != 0);
    }
    wr16(sprite_offset_y, 0);
    wr16(sprite_offset_x, 0);
    SceneDrawLargeParts(LARGE_SPRITES);
    SceneDrawParts(SMALL_SPRITES);

    left = 0;
    if (rd16(race_step) == 0) {
        c = true;
        wr16(scene_scratch, sub16(0, rd16(player_place_or_figure_pose), &c));
        wr16(scene_scratch + 2, sub16(8, rd16(figure_character + 1), &c));
        left = rd16(scene_scratch + 1) >> 1;
        left = (u16)(left - rd16(way_left_operand));
        if (!below(left, MOST_SHOWN + 1)) {
            left = 0;
        }
    }
    wr16(scene_scratch, left);
    wr16(sprite_offset_x, 0x0010);
    wr16(sprite_offset_y, 0x000E);
    SceneDrawNumber();
    if (((rd16(race_frames) + 1) & 0x003F) == 0) {
        number = rd16(way_left_operand);
        if (number != 0) {
            wr16(way_left_operand, (u16)(number - 1));
        }
    }
    wr16(sprite_offset_y, 0x0018);
    number = rd16(race_points);
    if (number & 0x8000) {
        number = 0;
        wr16(race_points, number);
    }
    wr16(scene_scratch, number >> 1);
    return SceneDrawNumber();
}
