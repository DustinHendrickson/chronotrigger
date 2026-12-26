/* A frame of walking and scrolling: from the step the pad or an event asks for to the pixels each of the
   map's three layers goes, and the bringing of the view to a whole tile. Steps are in 16ths of a pixel. */
#include "ct.h"

enum {
    ONE_PIXEL = 0x10,               /* a step of one pixel right or down */
    ONE_PIXEL_BACK = 0xF0,          /* and one left or up */
    LAYER_2_OWN = 0x02,             /* in both of the layers' switches: layer 2 */
    LAYER_3_OWN = 0x04,             /* layer 3 */
    TARGET_COLUMN_REACHED = 0x01,
    TARGET_ROW_REACHED = 0x02,
    TARGET_REACHED = 0x03,
    TILE_ALIGN_BEGIN = 1,
    TILE_ALIGN_GOING = 2
};

/*
 * @routine C0:87F1 MapDrawRightColumns
 * WHAT IT DOES: Draws the column at the right edge of each layer once, when a map is set up, so that the
 * first frame has something to send.
 * HOW: Layer 2 has two ways of being drawn, by the kind of the map. Layers 2 and 3 are left out when they
 * move on their own. Then the video addresses for the edges of all layers are worked out.
 * WAITS: no.
 * Entry: the map's layers are laid out. Exit: Y as the working out of the addresses left it.
 */
u16 MapDrawRightColumns(void)
{
    MapDrawLayer1RightColumnStrip();
    if (!(rd8(layers_drawn_whole) & LAYER_2_OWN)) {
        if (rd8(layer2_at_half_speed) & 0x80) {
            MapDrawSlowLayer2RightColumnStrip();
        } else {
            MapDrawLayer2RightColumnStrip();
        }
    }
    if (!(rd8(layers_drawn_whole) & LAYER_3_OWN)) {
        MapDrawLayer3RightColumnStrip();
    }
    return MapPlaceStrips();
}

/*
 * @routine C0:881E MapWalkAndScroll
 * WHAT IT DOES: One frame of the player's walking and the map's scrolling.
 * HOW: The step begins as the push of the ground stood on. The pad adds to it when the player has control,
 * the walls and objects around the leader change or stop it, the map's limits decide what the leader and what
 * the view gets of it, and the layers go.
 * WAITS: no.
 * Entry: the pad has been read. Exit: nothing.
 */
void MapWalkAndScroll(void)
{
    wr8(talk_object, 0x80);
    MapStepFromGround();
    wr8(pad_speed_x, 0);
    wr8(pad_speed_y, 0);
    if (rd8(choice_state) == 0 && rd8(player_control) != 0) {
        MapWalkByPad();
    }
    if (rd8(map_scrolling_on) != 0) {
        MapStepAgainstWalls();
    }
    MapLeaderStepAtEdges();
    MapViewStepAtLimits();
    MapLayerTravel();
    MapScrollLayers();
}

/*
 * @routine C0:885A MapAlignViewToTile
 * WHAT IT DOES: Scrolls the view, a pixel a frame, until its corner stands on a whole tile.
 * HOW: Three states. 0: nothing to do. 1: chooses the way for each direction that is off a tile, by which
 * half of the screen the leader stands in, moves the first pixel and goes to 2. 2: goes on, stops each
 * direction when it is on a tile, and returns to 0 when both are. Any other state is set back to 0.
 * WAITS: no.
 * Entry: the state is in its place. Exit: nothing.
 */
void MapAlignViewToTile(void)
{
    u8 state = rd8(view_align_step);

    if (state == 0) {
        return;
    }
    if (state == TILE_ALIGN_BEGIN) {
        u8 leader;

        wr8(frame_step_x, 0);
        wr8(frame_step_y, 0);
        wr8(leader_step_x, 0);
        wr8(leader_step_y, 0);
        leader = rd8(leader_object);
        if (rd8(layer1_pixel_x) != 0) {
            wr8(frame_step_x, rd8(object_screen_x + leader) >= 0x80 ? ONE_PIXEL : ONE_PIXEL_BACK);
        }
        if (rd8(layer1_pixel_y) != 0) {
            wr8(frame_step_y, rd8(object_screen_y + leader) >= 0x88 ? ONE_PIXEL : ONE_PIXEL_BACK);
        } else if (rd8(layer1_pixel_x) == 0) {
            wr8(view_align_step, 0);
            return;
        }
        MapLayerTravel();
        MapScrollLayers();
        inc8(view_align_step);
        return;
    }
    if (state != TILE_ALIGN_GOING) {
        wr8(view_align_step, 0);
        return;
    }
    wr8(leader_step_x, 0);
    wr8(leader_step_y, 0);
    if (rd8(layer1_pixel_x) == 0) {
        wr8(frame_step_x, 0);
    }
    if (rd8(layer1_pixel_y) == 0) {
        wr8(frame_step_y, 0);
        if (rd8(layer1_pixel_x) == 0) {
            wr8(view_align_step, 0);
            return;
        }
    }
    MapLayerTravel();
    MapScrollLayers();
}

/*
 * @routine C0:88E5 MapStepFromGround
 * WHAT IT DOES: Begins the frame's step with the push of the ground the leader stands on.
 * HOW: Copies the push, which the last tile walked on has set, in both directions.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MapStepFromGround(void)
{
    wr8(frame_step_x, rd8(ground_push_x));
    wr8(frame_step_y, rd8(ground_push_y));
}

/*
 * @routine C0:9175 MapLeaderStepAtEdges
 * WHAT IT DOES: Decides how far the leader itself goes: the step, but nothing where the map ends.
 * HOW: Each direction has its own test of the leader's tile against the map's limits.
 * WAITS: no.
 * Entry: the step after the walls have had their say. Exit: nothing; the leader's movement is stored.
 */
void MapLeaderStepAtEdges(void)
{
    u16 leader;
    u8 step;

    wr8(leader_step_x, 0);
    wr8(leader_step_y, 0);
    leader = rd8(leader_object);
    step = rd8(frame_step_x);
    if (step != 0) {
        bool at_edge = (step & 0x80) ? ObjectReachedLeftEdge(leader) : ObjectReachedRightEdge(leader);

        if (!at_edge) {
            wr8(leader_step_x, rd8(frame_step_x));
        }
    }
    step = rd8(frame_step_y);
    if (step != 0) {
        bool at_edge = (step & 0x80) ? ObjectReachedUpperEdge(leader) : ObjectReachedLowerEdge(leader);

        if (!at_edge) {
            wr8(leader_step_y, rd8(frame_step_y));
        }
    }
}

/* What a layer has to go in one direction becomes whole pixels, right or down in one place and left or up in
   the other, and the rest, less than a pixel, stays for the next frame with its sign. */
static void split_into_pixels(u32 travel, u32 forward, u32 back)
{
    u8 left = rd8(travel);

    if (left & 0x80) {
        wr8(back, (u8)(-left) >> 4);
        wr8(forward, 0);
    } else {
        wr8(forward, left >> 4);
        wr8(back, 0);
    }
    left = rd8(travel) & 0x0F;
    if (left != 0) {
        left = rd8(travel);
        left = (left & 0x80) ? left | 0xF0 : left & 0x0F;
    }
    wr8(travel, left);
}

/* A layer that moves by itself: its own drift and an event's scrolling go on top of what was left. */
static void drift_on(u32 drift, u32 travel, u32 event_scroll)
{
    u8 sum = rd8(drift);

    sum = (u8)(sum + rd8(travel));
    sum = (u8)(sum + rd8(event_scroll));
    wr8(travel, sum);
}

/* A layer that goes along with layer 1: the frame's step, its own drift, an event's scrolling and the
   shaking. */
static void follow_on(u32 step, u32 drift, u32 travel, u32 event_scroll, u32 shake)
{
    u8 sum = rd8(step);

    sum = (u8)(sum + rd8(drift));
    sum = (u8)(sum + rd8(travel));
    sum = (u8)(sum + rd8(event_scroll));
    sum = (u8)(sum + rd8(shake));
    wr8(travel, sum);
}

/* Layer 1: as above, but it has no drift. */
static void lead_on(u32 step, u32 travel, u32 event_scroll, u32 shake)
{
    u8 sum = rd8(step);

    sum = (u8)(sum + rd8(travel));
    sum = (u8)(sum + rd8(event_scroll));
    sum = (u8)(sum + rd8(shake));
    wr8(travel, sum);
}

/* An event moves the view to a tile, a pixel a frame. The step of each direction points at the target; the
   last pixels, when the tile is the right one, always go left and up. */
static void step_to_target(void)
{
    u8 target = rd8(scroll_goal_column);
    u8 now = rd8(view_left);

    if (target == now) {
        if ((rd8(bg1_scroll_across) & 0x0F) != 0) {
            wr8(frame_step_x, ONE_PIXEL_BACK);
        } else {
            set8(scroll_goal_reached, TARGET_COLUMN_REACHED);
        }
    } else {
        wr8(frame_step_x, target > now ? ONE_PIXEL : ONE_PIXEL_BACK);
    }

    target = rd8(scroll_goal_row);
    now = rd8(view_top);
    if (target != now) {
        wr8(frame_step_y, target > now ? ONE_PIXEL : ONE_PIXEL_BACK);
        return;
    }
    if ((rd8(bg1_scroll_down) & 0x0F) != 0) {
        wr8(frame_step_y, ONE_PIXEL_BACK);
        return;
    }
    set8(scroll_goal_reached, TARGET_ROW_REACHED);
    if (rd8(scroll_goal_reached) == TARGET_REACHED) {
        wr8(scroll_command_state, 2);
        wr8(scroll_goal_reached, 0);
    }
}

/* The shaking of the screen: a pixel back and forth, each direction in a rhythm of its own, and none in a
   direction where the view stands at the map's beginning. */
static void shake_view(void)
{
    u8 frame = rd8(play_time_frames);

    if (frame & 0x01) {
        wr8(shake_x, (u8)(-((frame & 0x04) << 2)));
        wr8(shake_y, (u8)(-((rd8(play_time_frames) & 0x02) << 3)));
    } else {
        wr8(shake_x, (u8)((frame & 0x04) << 2));
        wr8(shake_y, (u8)((rd8(play_time_frames) & 0x02) << 3));
    }
    if (rd8(view_left) == 0) {
        wr8(shake_x, 0);
    }
    if (rd8(view_top) == 0) {
        wr8(shake_y, 0);
    }
}

/*
 * @routine C0:91AC MapLayerTravel
 * WHAT IT DOES: Works out how many pixels each of the three layers scrolls this frame.
 * HOW: While an event sends the view to a tile, the step is replaced by one towards it. Shaking is worked out
 * if it is on. Layer 1 goes by the step; layers 2 and 3 go with it or on their own, each with its own drift,
 * and an event can scroll any of them on top of that for a counted number of frames. The sums are 16ths of a
 * pixel; whole pixels are taken out and what is left stays for the next frame. The shaking does not reach a
 * layer that is on its own. An event's scrolling is cleared when its frames are over.
 * WAITS: no.
 * Entry: the frame's step. Exit: nothing; the pixels are stored as right, left, down and up for each layer.
 */
void MapLayerTravel(void)
{
    if (rd8(scroll_command_state) != 0) {
        step_to_target();
    }
    if (rd8(map_shaking) != 0) {
        shake_view();
    }

    lead_on(frame_step_x, layer1_travel_x, event_scroll_1_x, shake_x);
    lead_on(frame_step_y, layer1_travel_y, event_scroll_1_y, shake_y);
    if (rd8(layers_on_their_own) & LAYER_2_OWN) {
        drift_on(layer2_drift_x, layer2_travel_x, event_scroll_2_x);
        drift_on(layer2_drift_y, layer2_travel_y, event_scroll_2_y);
    } else {
        follow_on(frame_step_x, layer2_drift_x, layer2_travel_x, event_scroll_2_x, shake_x);
        follow_on(frame_step_y, layer2_drift_y, layer2_travel_y, event_scroll_2_y, shake_y);
    }
    if (rd8(layers_on_their_own) & LAYER_3_OWN) {
        drift_on(layer3_drift_x, layer3_travel_x, event_scroll_3_x);
        drift_on(layer3_drift_y, layer3_travel_y, event_scroll_3_y);
    } else {
        follow_on(frame_step_x, layer3_drift_x, layer3_travel_x, event_scroll_3_x, shake_x);
        follow_on(frame_step_y, layer3_drift_y, layer3_travel_y, event_scroll_3_y, shake_y);
    }

    split_into_pixels(layer1_travel_x, layer1_pixels_right, layer1_pixels_left);
    split_into_pixels(layer1_travel_y, layer1_pixels_down, layer1_pixels_up);
    split_into_pixels(layer2_travel_x, layer2_pixels_right, layer2_pixels_left);
    split_into_pixels(layer2_travel_y, layer2_pixels_down, layer2_pixels_up);
    split_into_pixels(layer3_travel_x, layer3_pixels_right, layer3_pixels_left);
    split_into_pixels(layer3_travel_y, layer3_pixels_down, layer3_pixels_up);

    if (rd8(event_scroll_frames) != 0 && dec8(event_scroll_frames) == 0) {
        wr8(event_scroll_1_x, 0);
        wr8(event_scroll_1_y, 0);
        wr8(event_scroll_2_x, 0);
        wr8(event_scroll_2_y, 0);
        wr8(event_scroll_3_x, 0);
        wr8(event_scroll_3_y, 0);
    }
}

/*
 * @routine C0:93E1 MapScrollLayers
 * WHAT IT DOES: Scrolls the three layers by the pixels worked out for them, and draws every row and column of
 * tiles that comes into view.
 * HOW: First each layer goes right, left, up and down, which notes the edges where a new row or column is
 * needed. Then the four edges are drawn: upper, lower, left, right. Layer 2 has other routines on the maps
 * where it goes at half the speed. At last the video addresses for the edges are worked out anew.
 * WAITS: no.
 * Entry: the pixels of the frame are set. Exit: nothing.
 */
void MapScrollLayers(void)
{
    wr8(right_edge_new, 0);
    wr8(left_edge_new, 0);
    wr8(lower_edge_new, 0);
    wr8(upper_edge_new, 0);
    MapLayer1Right();
    MapLayer1Left();
    MapLayer1Up();
    MapLayer1Down();
    if (rd8(layer2_at_half_speed) & 0x80) {
        MapLayer2SlowRight();
        MapLayer2SlowLeft();
        MapLayer2SlowUp();
        MapLayer2SlowDown();
    } else {
        MapLayer2Right();
        MapLayer2Left();
        MapLayer2Up();
        MapLayer2Down();
    }
    MapLayer3Right();
    MapLayer3Left();
    MapLayer3Up();
    MapLayer3Down();

    wr8(lower_rows_wanted, 0);
    wr8(upper_rows_wanted, 0);
    wr8(right_columns_wanted, 0);
    wr8(left_columns_wanted, 0);
    if (rd8(layer2_at_half_speed) & 0x80) {
        MapDrawUpperEdgeSlow();
        MapDrawLowerEdgeSlow();
        MapDrawLeftEdgeSlow();
        MapDrawRightEdgeSlow();
    } else {
        MapDrawUpperEdge();
        MapDrawLowerEdge();
        MapDrawLeftEdge();
        MapDrawRightEdge();
    }
    (void)MapPlaceStrips();
}
