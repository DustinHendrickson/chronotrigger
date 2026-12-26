/* The steps of the tech screen: choosing a character, one of his techs, and whom to heal with it. */
#include "ct.h"

enum {
    CONFIRM = 0x80, CANCEL = 0x40,
    PAD_SIDEWAYS = 0x03, PAD_RIGHT = 0x01,
    SEND_LAYER_1 = VER(0xFBE3, 0xFCC2), SEND_BOTTOM = VER(0xFC3E, 0xFD1D),
    MEMBER_ROWS = 11,                   /* cursor places of the characters begin here */
    TARGET_ROWS = 8,                    /* and those of the ones to be healed here */
    KINDS = 3,                          /* single, dual and triple techs */
    FOR_ALL = 0x08
};

/*
 * @routine C2:B35D MenuTechsBegin
 * WHAT IT DOES: Step 0 of the tech screen: opens it.
 * HOW: A sound, then the opening; the next step is noted before.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechsBegin(void)
{
    (void)MenuCursorSound(0);
    inc8(menu_step);
    MenuTechOpen();
}

/*
 * @routine C2:B365 MenuTechsDrawWindows
 * WHAT IT DOES: Step 1: draws the windows for choosing a character.
 * HOW: Goes on into the next step at once.
 * WAITS: no.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechsDrawWindows(void)
{
    enum { WINDOWS_CHOOSE = VER(0xC042, 0xBE66) };
    u16 a = MenuCommandsRun(WINDOWS_CHOOSE);

    inc8(menu_step);
    MenuTechsChooseMember(a);
}

/*
 * @routine C2:B36D MenuTechsChooseMember
 * WHAT IT DOES: Step 2: the player goes along the characters, and between single, dual and triple techs.
 * HOW: Confirming goes into the list of techs, or makes the sound of refusal if it is empty. Cancelling goes
 * back to the first screen. A sound if the choice has changed.
 * WAITS: while the characters scroll.
 * Entry: only the high byte of A counts, and it only goes on to other calls. Exit: nothing.
 */
void MenuTechsChooseMember(u16 a)
{
    u8 buttons, now;

    now = rd8(place_and_member_before);
    wr8(member_before, now);
    a = MenuReadButtons(W(HI(a), now), 0).a;
    buttons = rd8(menu_buttons);
    if (!(buttons & CONFIRM)) {
        if (buttons & CANCEL) {
            MenuBackToMain();
            return;
        }
        MenuTechsMoveMember();
        now = rd8(place_and_member_before);
        if (now != rd8(member_before)) {
            wr8(member_before, now);
            (void)MenuCursorSound(0);
        }
        return;
    }
    if (rd8(techs_listed) == 0) {
        MenuSoundOne();
        return;
    }
    (void)MenuCursorSound(a);
    now = rd8(tech_first_cursor);
    wr8(menu_cursor, now);
    inc8(menu_step);
    dec8(help_text_part);
    MenuTechShowUser(W(HI(a), now));
    MenuTechListBar();
    (void)MenuQueueTransfer(SEND_LAYER_1);
}

/* Work out what the chosen tech does and go on to choosing whom it is for. */
static void open_targets(void)
{
    enum { WHOLE_PARTY = 0x01 };
    u16 entry = rd16(menu_work);
    u8 kind;

    wr8(effect_kind, rd8(tech_effect_kinds + entry) & 0xC0);
    wr8(effect_amount, rd8(tech_effect_amounts + entry) & 0x1F);
    entry = (u8)(rd8(tech_chosen) << 1);
    kind = (u8)(((rd8(tech_reach + entry) & WHOLE_PARTY) + 1) << 2);
    kind |= rd8(effect_kind);
    wr8(effect_kind, kind);
    wr8(menu_tasks + 32, 0);
    wr8(effect_strength, rd8(member_copy + 57));
    inc8(menu_step);
    wr8(menu_cursor, TARGET_ROWS);
    wr8(second_hand_row, TARGET_ROWS);
    wr8(target_first_row, TARGET_ROWS);
    wr8(target_row, 0);
    if (rd8(effect_kind) & FOR_ALL) {
        MenuStartAllHands();
    }
    MenuTechOpenTargets();
    inc8(menu_tasks + 17);
}

/*
 * @routine C2:B3AE MenuTechsChooseTech
 * WHAT IT DOES: Step 3: the player goes along the list of techs and uses one that heals.
 * HOW: A tech can be used if the character is in the active party, if it is one for the menu, and if he has
 * enough magic points; else there is the sound of refusal. What it does comes from the table of techs, eleven
 * bytes and one for each. Its strength is the character's magic. Cancelling goes back to step 2.
 * WAITS: while the list scrolls.
 * Entry: only the high byte of A counts, and it only goes on to other calls. Exit: nothing.
 */
void MenuTechsChooseTech(u16 a)
{
    enum { TECH_BYTES = 12, IN_MENU = 0x80, NOBODY = 0xFF, HAND_TASK_BIT = 0x04 };
    u8 buttons, tech, member, cost, points;

    wr8(line_table_marks, 0x6D);
#if JP
    if (rd8(tech_kind) != 0) {
        wr8(line_table_marks, 0x75);
    }
#endif
    a = MenuReadButtons(a, 0).a;
    buttons = rd8(menu_buttons);
    if (!(buttons & CONFIRM) && !(buttons & CANCEL)) {
        MenuTechListStep(a);
        return;
    }
    if (!(buttons & CONFIRM)) {
        (void)MenuTasksStop(HAND_TASK_BIT, 0);
        (void)MenuCursorSound(a);
        dec8(menu_step);
        (void)MenuCharactersHide();
        wr8(tech_figure_hidden, NOBODY);
        wr8(menu_cursor, (u8)(rd8(tech_member_cursor) + MEMBER_ROWS));
        wr8(tech_chosen, 0);
        MenuTechDrawMembers();
        (void)MenuQueueTransfer(SEND_LAYER_1);
        return;
    }

    wr8(menu_cursor, rd8(tech_first_cursor));
    if (rd8(member_is_waiting) & 0x80) {
        MenuSoundOne();
        return;
    }
    wr8(WRMPYA, TECH_BYTES);
    tech = rd8(tech_chosen);
    wr8(WRMPYB, tech);
    if (!(rd8(item_or_tech_flags + tech) & IN_MENU)) {
        MenuSoundOne();
        return;
    }
    wr16(menu_work, rd16(RDMPYL));
    member = rd8(tech_member_cursor);
    member = (u8)(member + rd8(tech_member_scroll));
    wr8(tech_user_row, member);
    wr8(member_row, member);
    (void)MenuCopyChosenMember(member);
    wr8(tech_second_user, NOBODY);
    cost = MenuTechCost().a;
    wr8(tech_cost, cost);
    points = rd8(member_copy + 7);
    if (points < rd8(tech_cost)) {
        MenuSoundOne();
        return;
    }
    (void)MenuCursorSound(0);
    open_targets();
}

/* Back from the ones to be healed to the list of techs. */
static void close_targets(void)
{
    enum { HAND_TASK_BIT = 0x40, TWO_PICTURES = 2 };
    u16 a;
    u8 member;

    (void)MenuCursorSound(0);
    wr8(menu_cursor, rd8(tech_first_cursor));
    dec8(menu_step);
    a = MenuCharactersHide();
    member = rd8(tech_member_cursor);
    member = (u8)(member + rd8(tech_member_scroll));
    wr8(member_row, member);
    (void)MenuCopyChosenMember_x16(W(HI(a), member));
    wr8(figure_tiles_limit, TWO_PICTURES);
    inc8(menu_tasks + 32);
    (void)MenuTasksStop(HAND_TASK_BIT, 0);
    wr16(tech_info_line, 0);
    move_up(tech_info_line + 2, tech_info_line, 0x0016);
    (void)MenuQueueTransfer(SEND_LAYER_1);
    (void)MenuQueueTransfer(SEND_BOTTOM);
}

/*
 * @routine C2:B48E MenuTechsChooseTarget
 * WHAT IT DOES: Step 4: the player chooses whom the tech is for, and it is used.
 * HOW: The figure in the first place takes the pose for using a tech, held at a picture that is his own, for
 * ten frames; then the healing is shown, and the cost is taken from his magic points. Cancelling goes back to
 * step 3.
 * WAITS: ten frames and until the numbers have gone, if it is used.
 * Entry: only the high byte of A counts, and it only goes on to other calls. Exit: nothing.
 */
void MenuTechsChooseTarget(u16 a)
{
    enum { CASTING_POSE = 0x90, POSE_FRAMES = 10 };
    u16 who, record;
    u8 buttons, points;

    a = MenuReadButtons(a, 0).a;
    (void)MenuTechCheckTarget(a);
    buttons = rd8(menu_buttons);
    if (!(buttons & CONFIRM)) {
        if (buttons & CANCEL) {
            close_targets();
        }
        return;
    }
    if (rd8(target_can_use) == 0) {
        MenuSoundOne();
        return;
    }
    wr8(casting_figure_pose, CASTING_POSE);
    who = rd8(casting_figure);
    wr8(casting_figure_picture, rd8(casting_pictures + who));
    MenuTaskPauseFrames(POSE_FRAMES, who);
    (void)MenuHealAndShow();
    wr8(casting_figure_pose, 0);
    points = rd8(tech_user_row);
    wr8(member_row, points);
    (void)MenuCopyChosenMember_x16(points);
    record = rd16(member_record_place);
    points = rd8(menu_work + 7 + record);
    wr8(menu_work + 7 + record, (u8)(points - rd8(tech_cost)));
    MenuTechOpenTargets();
}

/*
 * @routine C2:B520 MenuTechsMoveMember
 * WHAT IT DOES: Moves the cursor along the characters and chooses single, dual or triple techs with left and
 * right.
 * HOW: The kind goes round. The characters scroll if there are more than fit. Then the list of the one under
 * the cursor is made and drawn, with the kind's word marked.
 * WAITS: while the characters scroll.
 * Entry: nothing. Exit: nothing.
 */
void MenuTechsMoveMember(void)
{
    u8 kind = rd8(tech_kind);
    u8 sideways = rd8(pressed_directions) & PAD_SIDEWAYS;
    bool scrolls;

    if (sideways != 0) {
        if (sideways & PAD_RIGHT) {
            kind += 2;
        }
        kind--;
        if (kind >= KINDS) {
            kind = (u8)(kind - KINDS) & 0x80 ? KINDS - 1 : 0;
        }
        wr8(tech_kind, kind);
    }
    scrolls = MenuListEdge(sideways).n;
    wr8(repeat_afresh, 0);
    if (scrolls) {
        MenuTechScrollMembers();
    }
    wr8(tech_member_cursor, (u8)(rd8(menu_cursor) - MEMBER_ROWS));
    MenuTechListChoose();
    MenuTechMarkKind();
    MenuTechNameKind();
    (void)MenuQueueTransfer(SEND_LAYER_1);
}
