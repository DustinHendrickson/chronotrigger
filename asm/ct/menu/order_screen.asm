; The screen for the party's order: taking a member and putting the member in another place.

; @routine C2:C627 MenuOrderStart
; WHAT IT DOES: First step of the screen for the party's order.
; HOW: With fewer than two members who can change places it goes back to the menu's list with the sound for
; no. Otherwise the cursor goes to the first who can.
; WAITS: no.
; Entry: the cursor's last place at $7F. Exit: nothing.
    %at($C2C627, $C2C6F9)
MenuOrderStart:
    sep #$30
    ldx.b list_scroll_first
    lda.w setting_shown_or_movable_active
    clc
    adc.w setting_shown_or_movable_reserve
    cmp.b #$02
    bcs .L1
    stz.b menu_screen
    inc.b menu_step
    jmp.w MenuSoundOne
.L1:
    jsr.w MenuOrderFindPlace
    rep #$10
    jsr.w MenuCursorSound
    jmp.w MenuOrderOpen

; @routine C2:C648 MenuOrderNextPlace
; WHAT IT DOES: Goes on to the next place of the party in the search for somebody who can be moved.
; HOW: Goes into the routine below, which comes back here for a place that will not do.
; WAITS: no.
; Entry: X is the place. Exit: nothing.
    %at($C2C648, $C2C71A)
MenuOrderNextPlace:
    inx

; @routine C2:C649 MenuOrderFindPlace
; WHAT IT DOES: Puts the cursor on the first member, from a place on, who can be moved.
; HOW: Places that are empty or whose member has to stay are left out. Nobody is taken yet, and the screen
; goes on a step.
; WAITS: no.
; Entry: X is the place to begin with. Exit: the cursor at $54.
    %at($C2C649, $C2C71B)
MenuOrderFindPlace:
    lda.w order_screen_places,x
    and.b #$C0
    bne MenuOrderNextPlace
    stx.b menu_cursor
    lda.b #$FF
    sta.w screen_work
    sta.w exchange_second_place
    inc.b menu_step
    rts

; @routine C2:C65D MenuOrderTakeStep
; WHAT IT DOES: Second step of the screen for the party's order: choosing the member to move.
; HOW: Confirm takes the member, cancel leaves the screen, all else moves the cursor.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C65D, $C2C72F)
MenuOrderTakeStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi MenuOrderTake
    bvs MenuOrderLeave
    jsr.w MenuOrderMove
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts

; @routine C2:C674 MenuOrderTake
; WHAT IT DOES: Takes the member under the cursor, to be put in another place or to be exchanged.
; HOW: The place and the list's first row are noted, a second cursor stays on the member, and one of the
; list of reserve members gets a frame of tiles copied from the maps.
; WAITS: no.
; Entry: the cursor's place at $7F, the member's at $0F0D. Exit: nothing.
    %at($C2C674, $C2C746)
MenuOrderTake:
    jsr.w MenuCursorSound
    lda.b order_list_scroll
    sta.w second_hand_list_scroll
    lda.b list_scroll_first
    sta.b menu_cursor
    sta.w second_hand_row
    sec
    sbc.b #$03
    bmi .L1
    asl a
    sta.b menu_work
    asl a
    adc.b menu_work
    inc a
    inc a
    sta.b window_command+1
    lda.b #$13
    sta.b window_command
    ldx.w #$2E00
    stx.b tile_map_place
    ldx.w #$2002
    stx.b window_command+2
    ldx.w #$060A
    stx.b window_command+4
    jsr.w MenuCommandCopy
.L1:
    lda.w gauge_chosen_or_order_place
    sta.w screen_work
    inc.b menu_step
    jmp.w MenuStartOrderHand

; @routine C2:C6B3 MenuOrderLeave
; WHAT IT DOES: Leaves the screen for the party's order; the menu's list gets the cursor again.
; HOW: Forgets what was taken, then goes to the routine all screens leave by.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C6B3, $C2C785)
MenuOrderLeave:
    jsr.w MenuOrderForget
    jmp.w MenuBackToMain

; @routine C2:C6B9 MenuOrderPutStep
; WHAT IT DOES: Third step of the screen for the party's order: choosing where the member who was taken
; goes.
; HOW: Confirm exchanges the two places, unless the member there has to stay; cancel gives up. Both go back
; to choosing a member.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C6B9, $C2C78B)
MenuOrderPutStep:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L3
    jsr.w MenuOrderMove
    lda.b cursor_before
    cmp.b menu_cursor
    beq .L1
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    bit.w gauge_chosen_or_order_place
    bvs .L3
    lda.w gauge_chosen_or_order_place
    sta.w exchange_second_place
    jsr.w MenuOrderExchange
.L3:
    jsr.w MenuCursorSound
    lda.b list_scroll_first
    sta.b menu_cursor
    dec.b menu_step

; @routine C2:C6E7 MenuOrderForget
; WHAT IT DOES: Forgets which member was taken and puts the second cursor and the lit figure away.
; HOW: Stops the second cursor's task and takes the colours back in the seven figures' slots.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2C6E7, $C2C7B9)
MenuOrderForget:
    php
    sep #$20
    lda.b #$FF
    sta.w screen_work
    sta.w exchange_second_place
    lda.b #$40
    jsr.w MenuTasksStop
    ldx.b menu_zero
.L1:
    sep #$20
    stz.w figure_pose,x
    rep #$21
    txa
    adc.w #$0040
    tax
    cmp.w #$01C0
    bcc .L1
    plp
    rts
