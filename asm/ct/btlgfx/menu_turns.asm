; The battle menu's part of each frame, and the line of party members who may choose a command.

; @routine C1:106E BattleGfxFrame
; WHAT IT DOES: Service 3: runs one round of the battle's display, two frames long: the fighters'
; animation, their places, the menus.
; HOW: If the help line was asked for something and the display is set up for it, the line is
; emptied once and the message $75 is shown. Then a frame is waited for, the effect program does
; its step, and one group of fighters is animated; the group's number goes back to what it was
; before if that changed it. After the second frame the menu takes its turn if the vertical blank
; has asked for one.
; WAITS: for the vertical blank, twice.
; Entry: the high byte of A; the carry is clear, from the doubling of the service's number.
; Exit: the high byte of A and the carry of the last sum.
    %at($C1106E, $C10FF6)
BattleGfxFrame:
    lda.w escape_not_looked_at
    bne .L1
    stz.w enemy_walks_held
    lda.w escape_held_frames
    ora.w escape_held_frames+1
    beq .L1
    lda.w battle_setup_flags
    bpl .L1
    stz.w escape_held_frames
    stz.w escape_held_frames+1
    lda.w escape_tried
    bne .L1
    inc.w escape_tried
    lda.b #$FF
    jsl BattleGfxTechHelpEntry
    lda.b #$75
    jsl BattleGfxTechHelpEntry
.L1:
    jsr.w BattleGfxWaitFrame
    jsl BattleGfxScreenWorkEntry
    lda.b figure_tile_turn
    sta.w group_before
    jsr.w BattleGfxAnimate
    lda.w group_before
    cmp.b figure_tile_turn
    beq .L2
    sta.b figure_tile_turn
.L2:
    jsr.w BattleGfxEnemiesWander
    jsr.w BattleGfxFindAllBoxes
    stz.b figure_tiles_allowed
    jsr.w BattleGfxWaitFrame
    jsl BattleGfxScreenWorkEntry
    inc.b figure_tiles_allowed
    lda.w quarter_frame_count
    beq .L3
    stz.w quarter_frame_count
    jsr.w BattleGfxOpenNextWindow
    jsr.w BattleGfxDrawMenu
    jsr.w BattleGfxMenuButtons
    jsr.w BattleGfxMenuHands
    stz.b battle_presses
.L3:
    jsr.w BattleGfxEnemiesWander
    jsr.w BattleGfxFindAllBoxes
    rts

; @routine C1:10E3 BattleGfxMenuStep
; WHAT IT DOES: Gives the battle menu its turn while an effect is running.
; HOW: Only if the vertical blank has asked for one.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the same two as the menu leaves them, or as
; they came.
    %at($C110E3, $C1106B)
BattleGfxMenuStep:
    lda.w quarter_frame_count
    beq .L1
    stz.w quarter_frame_count
    stz.b figure_tiles_allowed
    jsr.w BattleGfxOpenNextWindow
    jsr.w BattleGfxDrawMenu
    jsr.w BattleGfxMenuButtons
    jsr.w BattleGfxMenuHands
.L1:
    rtl

; @routine C1:10FA BattleGfxMenuAndEffectStep
; WHAT IT DOES: Gives the battle menu its turn while an action is being played, and lets the
; effect program do its step.
; HOW: The menu only if the vertical blank has asked for it, the effect always.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte of A.
    %at($C110FA, $C11082)
BattleGfxMenuAndEffectStep:
    lda.w quarter_frame_count
    beq .L1
    stz.w quarter_frame_count
    stz.b figure_tiles_allowed
    jsr.w BattleGfxOpenNextWindow
    jsr.w BattleGfxDrawMenu
    jsr.w BattleGfxMenuButtons
    jsr.w BattleGfxMenuHands
.L1:
    jsl BattleGfxScreenWorkEntry
    rts

; @routine C1:1B19 BattleGfxQueueMember
; WHAT IT DOES: Service 1: a member's gauge is full, so he joins the line of those who may choose.
; HOW: Nothing if his window is open already. His flag for a turn is set, he goes to the end of
; the line, his hand goes to the command he chose last, and a sound is played.
; WAITS: for the sound program.
; Entry: the high byte of A; the member has a place of its own. Exit: nothing.
    %at($C11B19, $C11B9E)
BattleGfxQueueMember:
    lda.b menu_member_or_priority
    tax
    lda.w command_window_members,x
    bpl .L1
    lda.l member_order_starts,x
    tax
    lda.w member_menu_entries,x
    ora.b #$80
    sta.w member_menu_entries,x
    lda.w members_in_line_count
    tax
    lda.b menu_member_or_priority
    sta.w members_in_line,x
    tax
    lda.w recalled_command_cursors,x
    sta.w command_hands,x
    inc.w members_in_line_count
    lda.b #$42
    sta.w sound_value_1
    lda.b #$19
    sta.w sound_command
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
.L1:
    rts

; @routine C1:1B55 BattleGfxHandSound
; WHAT IT DOES: Plays the sound of the moving hand.
; HOW: Sound 0 in the sound program's order.
; WAITS: for the sound program.
; Entry: nothing. Exit: nothing.
    %at($C11B55, $C11BDA)
BattleGfxHandSound:
    stz.w sound_value_1
    lda.b #$19
    sta.w sound_command
    lda.b #$80
    sta.w sound_value_2
    jsl SoundDoorRequest
    rts

; @routine C1:1B67 BattleGfxOpenNextWindow
; WHAT IT DOES: Opens the command window of the first member in line.
; HOW: His tech window goes back to where it stood when he last chose. The line moves up; its
; last place is filled from the one before it, not the other way round, so with three in line the
; third stays where he is. The new window becomes the active one if there was none.
; WAITS: no.
; Entry: the high byte of A. Exit: nothing.
    %at($C11B67, $C11BEC)
BattleGfxOpenNextWindow:
    lda.w members_in_line
    bmi .L1
    tax
    stz.w order_partner_bits,x
    lda.w recalled_tech_rows,x
    sta.w tech_window_hands,x
    lda.w recalled_tech_scrolls,x
    sta.w tech_list_tops,x
    lda.w members_in_line
    tax
    sta.w command_window_members,x
    lda.b #$FE
    sta.w drawn_window
    lda.w members_in_line+1
    sta.w members_in_line
    lda.w members_in_line+2
    sta.w members_in_line+1
    lda.w members_in_line+2
    sta.w members_in_line+3
    dec.w members_in_line_count
    inc.w open_window_count
    lda.w active_window
    bpl .L1
    txa
    sta.w active_window
.L1:
    rts

; @routine C1:1BAA BattleGfxRemoveMember
; WHAT IT DOES: Service 2: a member can no longer choose (he has fallen, or cannot act), so his
; window is closed, or he leaves the line.
; HOW: In the line, those behind him move up. If his window is open but not the active one, only
; the panel is asked for anew. If it is the active one, whatever was open in it is given up, the
; menu goes back to the commands and the first open window becomes active, if there is one.
; WAITS: no.
; Entry: the member has a place of its own. Exit: 0, and the carry, always true.
    %at($C11BAA, $C11C2F)
BattleGfxRemoveMember:
    tdc
    tax
    lda.b menu_member_or_priority
    sta.b gfx_work_1
    tax
    lda.w command_window_members,x
    bpl .L3
    tdc
    tax
    lda.b gfx_work_1
.L1:
    cmp.w members_in_line,x
    beq .L2
    inx
    cpx.w #$0003
    bne .L1
    rts
.L2:
    lda.w members_in_line+1,x
    sta.w members_in_line,x
    inx
    cpx.w #$0003
    bcc .L2
    dec.w members_in_line_count
    rts
.L3:
    dec.w open_window_count
    cmp.w active_menu_member
    beq .L4
    lda.b menu_member_or_priority
    tax
    lda.b #$FF
    sta.w command_window_members,x
    lda.b #$FE
    sta.w drawn_window
    bra .L7
.L4:
    lda.w menu_to_return_to
    beq .L5
    dec a
    sta.w open_window_kind
    stz.w menu_to_return_to
    stz.w panel_held
.L5:
    stz.w picking_target
    stz.w target_pick_unused
    stz.w target_hand
    stz.w open_window_kind
    stz.w battle_waits
    lda.b #$FE
    sta.w drawn_window
    lda.b menu_member_or_priority
    tax
    lda.b #$FF
    sta.w command_window_members,x
    tdc
    tax
.L6:
    lda.w command_window_members,x
    sta.w active_window
    sta.w active_menu_member
    bpl .L7
    inx
    cpx.w #$0003
    bne .L6
    lda.b #$FF
    sta.w active_window
    sta.w active_menu_member
.L7:
    jsr.w BattleGfxClearWindowLayer
    stz.w tech_list_being_made
    rts
