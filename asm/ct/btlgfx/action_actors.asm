; The start of an action in battle: clears what the last one left, marks the squares that are taken and notes
; who acts on whom.

; @routine CC:F06B BattleGfxClearAction
; WHAT IT DOES: Clears the variables of an action's animation before the next one starts.
; HOW: Sets whole ranges to 0, the target list and the eight enemies' marks to $FF, and 88 bytes of sprite
; places to $F0, which is below the picture.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($CCF06B, $CCF080)
BattleGfxClearAction:
    ldx.w #$008C
.L1:
    stz.w script_variables,x
    dex
    bpl .L1
    ldx.w #$003F
.L2:
    stz.w sprite_x,x
    dex
    bpl .L2
    ldx.w #$0083
.L3:
    stz.w fighter_animation,x
    dex
    bpl .L3
    ldx.w #$000A
    lda.b #$FF
.L4:
    sta.w action_fighters,x
    stz.w number_sprite_marks,x
    stz.w fighter_shift_x,x
    stz.w fighter_shift_y,x
    stz.w shadow_off,x
    dex
    bpl .L4
    ldx.w #$003F
.L5:
    stz.w sprite_animation,x
    dex
    bpl .L5
    ldx.w #$0071
.L6:
    stz.w fighter_moving,x
    dex
    bpl .L6
    ldx.w #$0003
.L7:
    stz.w colour_loop_on,x
    stz.w colour_loop_steps,x
    stz.w effect_point_ties,x
    dex
    bpl .L7
    stz.w effect_point_ties+4
    stz.w effect_point_ties+5
    ldx.w #$0057
.L8:
    stz.w sprite_order_marks,x
    dex
    bpl .L8
    ldx.w #$0007
    lda.b #$FF
.L9:
    sta.w sprite_leader,x
    dex
    bpl .L9
    ldx.w #$0057
    lda.b #$F0
.L10:
    sta.w after_image_1_x,x
    dex
    bpl .L10
    stz.w numbers_shown
    stz.w action_frame_count
    stz.w action_ended
    stz.w animation_turn
    stz.w picture_send_state
    stz.w turn_speed_high
    stz.w leap_wait
    stz.w leap_wait+1
    stz.w numbers_bounce
    stz.w part_script_mark
    rtl

; @routine CC:F102 BattleGfxForgetPicturesSent
; WHAT IT DOES: Makes the game send every battler's picture again: the number of the pose last sent becomes
; one that no pose has.
; HOW: Eleven bytes, one for each battler, are set to $55.
; WAITS: no.
; Entry: nothing. Exit: A's high byte is 0.
    %at($CCF102, $CCF117)
BattleGfxForgetPicturesSent:
    tdc
    tax
    lda.b #$55
.L1:
    sta.w shown_state_looks,x
    inx
    cpx.w #$000B
    bne .L1
    rtl

; @routine CC:F110 BattleGfxMarkTakenSquares
; WHAT IT DOES: Makes a fresh map of the battle field's 16 by 16 squares and marks those a battler stands on.
; HOW: Copies the field's own map and sets the square of everybody present to $40. When bit 2 of a battle
; setting is set it begins after the party, but it still looks at eleven entries, so three past the last
; enemy are read too.
; WAITS: no.
; Entry: nothing. Exit: A's high byte is 0.
    %at($CCF110, $CCF125)
BattleGfxMarkTakenSquares:
    rep #$20
    ldx.w #$7BFD
    ldy.w #$7CFD
    lda.w #$00FF
    mvn $7E,$7E
    tdc
    sep #$20
    stz.b gfx_work_1
    lda.w battle_setup_flags
    and.b #$04
    beq .L1
    lda.b #$03
    sta.b gfx_work_1
.L1:
    lda.b #$0B
    sta.b gfx_work_2
    lda.b gfx_work_1
    tay
.L2:
    lda.w fighter_present,y
    beq .L3
    lda.w fighter_y,y
    and.b #$F0
    sta.b gfx_work_3
    lda.w fighter_x,y
    lsr a
    lsr a
    lsr a
    lsr a
    ora.b gfx_work_3
    tax
    lda.b #$40
    sta.w taken_squares,x
.L3:
    iny
    dec.b gfx_work_2
    bne .L2
    rtl

; @routine CC:F156 BattleGfxSetActors
; WHAT IT DOES: Notes who acts and who is aimed at, as battler numbers, and where the first three of them
; stand.
; HOW: The acting battler and up to two partners come from the action's record. If a party member acts, a
; partner left open is one of the other two members. The targets come as two words with a bit for each
; battler, the highest bit first: the first word gives the main target, the second all of them; the numbers
; form a list ended by $FF, kept twice.
; WAITS: no.
; Entry: a, of which only the high byte goes into the table's index. Exit: A's high byte is 0.
    %at($CCF156, $CCF16B)
BattleGfxSetActors:
    lda.w number_records+251
    sta.w action_fighters+1
    lda.w number_records+252
    sta.w action_fighters+2
    lda.w number_records+245
    sta.w action_fighters
    cmp.b #$03
    bcs .L2
    asl a
    tax
    lda.w action_fighters+1
    bpl .L1
    lda.l other_members,x
    sta.w action_fighters+1
.L1:
    lda.w action_fighters+2
    bpl .L2
    lda.l other_members+1,x
    sta.w action_fighters+2
.L2:
    tdc
    tax
    rep #$20
    lda.w number_records+249
    sta.b gfx_work_1
    beq .L4
.L3:
    asl.b gfx_work_1
    bcs .L4
    inx
    bra .L3
.L4:
    stx.w first_two_targets
    stx.w kept_action_targets
    lda.w first_two_targets
    ora.w #$FF00
    sta.w first_two_targets
    sta.w kept_action_targets
    tdc
    tax
    tay
    lda.w number_records+253
    sta.b gfx_work_1
    beq .L7
.L5:
    asl.b gfx_work_1
    bcc .L6
    txa
    ora.w #$FF00
    sta.w action_targets,y
    sta.w kept_action_targets+1,y
    iny
.L6:
    inx
    cpx.w #$000B
    bne .L5
.L7:
    tdc
    sep #$20
    tdc
    tax
.L8:
    lda.w action_fighters,x
    bmi .L9
    tay
    lda.w fighter_x,y
    sta.w action_start_x,x
    lda.w fighter_y,y
    sta.w action_start_y,x
    inx
    cpx.w #$0003
    bne .L8
.L9:
    rtl
