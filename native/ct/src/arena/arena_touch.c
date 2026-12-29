/* arena_touch.c: the arena's and the rift's pages for the controls on a touch screen (arena_touch.h). */
#include <string.h>

#include "arena/arena_parts.h"
#include "arena/arena_touch.h"
#include "input/touch.h"
#include "rift/rift.h"

static u8 touches_seen;                 /* touch_choice().number, when it was last looked at */
static s8 finger_on = NO_TARGET;
static bool was_there;                  /* the hand, before the finger came */

void page_touch_add(PageTouch *touch, int x, int y, int wide, int high, unsigned line)
{
    if (touch->count < TOUCH_TARGETS) {
        touch->targets[touch->count] = (TouchTarget){ (s16)x, (s16)y, (s16)wide, (s16)high };
        touch->lines[touch->count++] = (u8)line;
    }
}

Touched page_touched(const PageTouch *touch, u8 chosen, u8 *line)
{
    TouchChoice choice = touch_choice();
    bool taken = choice.number != touches_seen && choice.taken >= 0 && choice.taken < touch->count;
    s8 at = taken ? choice.taken : choice.on;

    touches_seen = choice.number;
    if (at < 0 || at >= touch->count) {
        finger_on = NO_TARGET;
        return TOUCHED_NOTHING;
    }
    *line = touch->lines[at];
    if (at != finger_on) {
        was_there = *line == chosen;
        finger_on = at;
    }
    if (!taken) {
        return TOUCHED_ON;
    }
    finger_on = NO_TARGET;
    return was_there ? TOUCHED_AGAIN : TOUCHED_ONCE;
}

TouchGame ArenaTouchGame(void)
{
    TouchGame say = { .layout = TOUCH_PAGE, .leader = game.march[0] & 7 };
    PageTouch touch = { .count = 0 };

    if (!arena_shows()) {
        say.may_pass = true;
        return say;
    }
    if (rift_on()) {
        rift_page_touch(&touch, &say);
    } else {
        arena_page_touch(&touch, &say);
    }
    say.target_count = touch.count;
    memcpy(say.targets, touch.targets, sizeof say.targets);
    if (say.deed != DEED_NONE) {
        say.spots |= SPOT_BIT(SPOT_HAND);
    }
    return say;
}
