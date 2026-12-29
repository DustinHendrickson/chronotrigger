/* rift_touch.c: what can be touched on each page of the rift (arena/arena_touch.h), where the page has drawn it. */
#include "arena/arena_touch.h"
#include "rift/rift_file.h"
#include "rift/rift_help.h"
#include "rift/rift_pages.h"

/* The lines of a page that stand one below the other, as rift_home.c, rift_scene.c, rift_finds.c and rift_screen.c draw
   them. */
typedef struct Rows { u8 x, end, y, down; } Rows;

static void add_rows(PageTouch *touch, Rows rows, unsigned first, unsigned count)
{
    for (unsigned n = 0; n < count; n++) {
        if (rift_line_there(first + n)) {
            page_touch_add(touch, rows.x, rows.y + (int)n * rows.down, rows.end - rows.x, rows.down, first + n);
        }
    }
}

static void add_map(PageTouch *touch)
{
    enum { BUTTONS_X = 18, APART = 80, WIDE = 72, BUTTONS_Y = 199, HIGH = 17, LOOK_Y = 120, LOOK_HIGH = 18,
           LOOK_BACK_X = 144, LOOK_AHEAD_X = 164, LOOK_END = 244 };
    bool more = rift_first_seen() < RIFT_ROWS - MAP_SEEN;

    if (rift.ahead == 0) {              /* else the next step may be out of sight */
        for (unsigned column = 0; column < RIFT_COLUMNS; column++) {
            int x, y;

            if (rift_line_there(column)) {
                rift_node_at(rift.run.rows_done, column, &x, &y);
                page_touch_add(touch, x, y, NODE_WIDE, NODE_WIDE, column);
            }
        }
    }
    for (unsigned n = 0; n < MAP_LINES - RIFT_COLUMNS; n++) {
        page_touch_add(touch, BUTTONS_X + (int)n * APART, BUTTONS_Y, WIDE, HIGH, RIFT_COLUMNS + n);
    }
    if (more) {
        page_touch_add(touch, LOOK_AHEAD_X, LOOK_Y, LOOK_END - LOOK_AHEAD_X, LOOK_HIGH, TOUCH_AFTER);
    }
    if (rift.ahead > 0) {
        int end = more ? LOOK_AHEAD_X - 4 : LOOK_END;

        page_touch_add(touch, LOOK_BACK_X, LOOK_Y, end - LOOK_BACK_X, LOOK_HIGH, TOUCH_BEFORE);
    }
}

static void add_cards(PageTouch *touch)
{
    int x[MOST_CARDS], wide[MOST_CARDS];

    rift_card_places(x, wide);
    for (unsigned n = 0; n < rift.card_count; n++) {
        page_touch_add(touch, x[n], CARD_TOP, wide[n], CARD_HIGH, n);
    }
    add_rows(touch, (Rows){ 24, 232, 181, 16 }, rift_line_redraw(), 2);
}

/* The arrows at both sides of the stage, and the skills or the powers. */
static void add_members(PageTouch *touch)
{
    enum { ARROWS_Y = 10, HIGH = 58, WIDE = 26, LEFT = 10, RIGHT = 220 };
    bool powers = rift.member >= rift_members();
    int half = powers ? 6 : OWN_SKILLS / 2, y = powers ? 79 : 147, down = powers ? 15 : 13, column = powers ? 106 : 108;

    page_touch_add(touch, LEFT, ARROWS_Y, WIDE, HIGH, TOUCH_BEFORE);
    page_touch_add(touch, RIGHT, ARROWS_Y, WIDE, HIGH, TOUCH_AFTER);
    if (!powers) {
        page_touch_add(touch, 24, y - down, 208, down, TRAIT_LINE);
    }
    for (unsigned n = 0; n < (powers ? rift_lines() : OWN_SKILLS); n++) {
        if (rift_line_there(n)) {
            page_touch_add(touch, 24 + (int)n / half * column, y + (int)n % half * down, column - 8, down, n);
        }
    }
}

static TouchDeed deed_now(void)
{
    if (!rift_line_there(rift.chosen)) {
        return DEED_NONE;
    }
    switch ((RiftPage)rift.page) {
    case PAGE_MAP:
        return rift.chosen < RIFT_COLUMNS && rift.ahead == 0 ? DEED_GO : DEED_NONE;
    case PAGE_CARDS:
        return rift.chosen < rift.card_count ? DEED_TAKE : DEED_CHOOSE;
    case PAGE_UNLOCKS: {
        unsigned line = rift_unlock_line(rift.chosen);
        u32 price = rift_unlock_price(line);

        return price != 0 && rift_unlock_open(line) && price <= rift_stays()->crystals ? DEED_BUY : DEED_NONE;
    }
    case PAGE_EVENT:
    case PAGE_CAMP:
    case PAGE_SHOP:
        return DEED_CHOOSE;
    default:
        return DEED_NONE;
    }
}

bool rift_shows_first(void)
{
    return rift.page == PAGE_UNLOCKS || deed_now() != DEED_NONE;
}

void rift_page_touch(PageTouch *touch, TouchGame *say)
{
    static const Rows wearers = { 24, 232, 120, 16 }, more = { 48, 208, 62, 16 };

    switch ((RiftPage)rift.page) {
    case PAGE_LOBBY:
        add_rows(touch, (Rows){ 24, 136, 112, 15 }, 0, RIFT_LOBBY_LINES);
        break;
    case PAGE_UNLOCKS:
        add_rows(touch, (Rows){ 24, 232, 72, 16 }, rift.top, UNLOCKS_SEEN);
        say->spots |= SPOT_BIT(SPOT_BACK) | (rift.chosen > 0 ? SPOT_BIT(SPOT_PAGE_UP) : 0)
            | (rift.chosen + 1u < rift_lines() ? SPOT_BIT(SPOT_PAGE_DOWN) : 0);
        break;
    case PAGE_TEAM:
        for (unsigned number = 0; number < CHARACTERS; number++) {
            page_touch_add(touch, 23 + (int)number * 30, 34, 30, 70, number);
        }
        page_touch_add(touch, 24, 170, 208, 18, TEAM_GO);
        say->spots |= SPOT_BIT(SPOT_BACK);
        break;
    case PAGE_MAP:
        add_map(touch);
        break;
    case PAGE_MORE:
        add_rows(touch, more, 0, MORE_LINES);
        say->spots |= SPOT_BIT(SPOT_BACK);
        break;
    case PAGE_MEMBERS:
        add_members(touch);
        say->spots |= SPOT_BIT(SPOT_BACK);
        break;
    case PAGE_CARDS:
        add_cards(touch);
        break;
    case PAGE_EVENT:
        add_rows(touch, (Rows){ 24, 232, 136, 16 }, 0, EVENT_CHOICES);
        break;
    case PAGE_CAMP:
        add_rows(touch, (Rows){ 24, 232, 120, 16 }, 0, CAMP_LINES);
        break;
    case PAGE_SHOP:
        add_rows(touch, (Rows){ 24, 232, 95, 18 }, 0, SHOP_LINES);
        break;
    case PAGE_WEAR:
        add_rows(touch, wearers, 0, rift_lines());
        break;
    case PAGE_HELP:
        help_touch(touch, say);
        break;
    case PAGE_TOLD:
    case PAGE_RETURN:
    case PAGE_END:
        say->layout = TOUCH_TALK;       /* a touch anywhere goes on */
        say->spots |= SPOT_BIT(SPOT_NEXT);
        break;
    default:
        break;
    }
    say->deed = deed_now();
}
