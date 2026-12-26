; How a fighter's state shows: the pose it puts him in, the way he looks, and the mark at his side or
; the run of colours that goes with it.

; @routine C1:2F22 BattleGfxFaceEnemy
; WHAT IT DOES: Turns a member of the party towards the nearest enemy.
; HOW: One member at a time: a flag byte holds whose turn it was last. If this one is not it, he
; is put down for the next time and that is all. Else, if he stands and a certain state does not
; hold him, the nearest enemy is asked for, and the angle to it gives one of the ways to look from a
; table. If it is new, that is noted for the caller.
; WAITS: no.
; Entry: the high byte of A; the member has a place of its own. Exit: the high byte of A.
    %at($C12F22, $C12FA7)
BattleGfxFaceEnemy:
    stz.b gfx_work_1
    lda.w turning_member
    and.b #$7F
    sta.b gfx_work_1+1
    lda.b gfx_work_9
    cmp.b gfx_work_1+1
    beq .L1
    lda.w turning_member
    bmi .L3
    lda.b gfx_work_9
    ora.b #$80
    sta.w turning_member
    bra .L3
.L1:
    lda.b gfx_work_1+1
    sta.w turning_member
    ldy.b battle_record_offset
    lda.w fighter_down_state,y
    bpl .L2
    bra .L3
.L2:
    lda.w fighter_ailments,y
    and.b #$02
    bne .L3
    lda.b #$02
    sta.w search_kind
    lda.b gfx_work_9
    sta.w search_fighter
    lda.b #$05
    jsr.w BattleGfxService
    ldx.b gfx_work_9
    lda.w fighter_x,x
    sta.b way_start_x
    lda.w fighter_y,x
    sta.b way_start_y
    lda.w found_fighter
    sta.w nearest_enemies,x
    tax
    lda.w fighter_x,x
    sta.b way_end_x
    lda.w fighter_y,x
    sta.b way_end_y
    stz.b gfx_work_1
    jsr.w BattleGfxAngleBetween
    tax
    lda.l facing_of_angle,x
    ldx.b gfx_work_9
    cmp.w fighter_facing,x
    beq .L3
    sta.w fighter_facing,x
    inc.b gfx_work_1
.L3:
    rts

; @routine C1:2F97 BattleGfxFindPose
; WHAT IT DOES: Finds the pose and the way of showing that a fighter's state asks for.
; HOW: One who has fallen is marked as out, and his animation begins anew. Then a table is gone
; through: a byte of his states, the bits to look for, the way it shows, and the pose; the first
; that fits counts. If none fits, his flag for being weak gives pose $12. Otherwise he waits, or
; takes pose 0 if he is barred. When the way it shows is new the animation begins anew.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: 0.
    %at($C12F97, $C1301C)
BattleGfxFindPose:
    ldx.b gfx_work_9
    lda.w fighter_sits_out,x
    beq .L1
    lda.b #$00
    bra .L2
.L1:
    lda.b #$03
.L2:
    sta.b gfx_work_3
    lda.b #$FF
    sta.w wanted_state_looks,x
    lda.b gfx_work_9
    asl a
    tax
    rep #$20
    lda.l battler_record_places,x
    tay
    sty.b battle_record_offset
    tdc
    sta.b gfx_work_1
    sep #$20
    ldx.b gfx_work_9
    lda.w member_falls,x
    bne .L3
    lda.w fighter_down_state,y
    bpl .L4
.L3:
    lda.b #$01
    sta.w fighter_is_out,x
    lda.b #$FF
    sta.w member_pose_steps,x
.L4:
    tdc
    tax
.L5:
    lda.l state_looks,x
    bmi .L11
    rep #$21
    adc.b battle_record_offset
    tay
    tdc
    sep #$20
    lda.w fighter_down_state,y
    and.l state_looks+1,x
    bne .L7
    txa
    bne .L10
    ldx.b gfx_work_9
    lda.w member_falls,x
    beq .L6
    tdc
    tax
    bra .L7
.L6:
    tdc
    tax
    bra .L10
.L7:
    lda.l state_looks+3,x
    cmp.b #$FF
    bne .L8
    lda.w no_escape
    bne .L10
    lda.b #$03
.L8:
    sta.b gfx_work_3
    ldy.b gfx_work_9
    lda.l state_looks+2,x
    bmi .L9
    sta.w wanted_state_looks,y
    cmp.w shown_state_looks,y
    beq .L9
    lda.b #$FF
    sta.w member_pose_steps,y
.L9:
    bra .L13
.L10:
    inx
    inx
    inx
    inx
    bra .L5
.L11:
    ldy.b battle_record_offset
    lda.w fighter_marks,y
    and.b #$01
    beq .L13
    ldy.b gfx_work_9
    lda.w fighter_sits_out,y
    bne .L13
    lda.b #$80
    sta.w wanted_state_looks,y
    lda.b #$12
    cmp.w shown_state_looks,y
    beq .L12
    cpy.w #$0003
    bcs .L12
    lda.b #$FF
    sta.w member_pose_steps,y
.L12:
    lda.b #$12
    bra .L14
.L13:
    lda.b gfx_work_3
.L14:
    sta.w pose_found
    rts

; @routine C1:305C BattleGfxCheckStates
; WHAT IT DOES: Looks after how the fighters' states show, outside the party's own animation.
; HOW: Each call finds the state of one fighter, the next one each time; after the last it goes
; on with the first enemy and counts the round. Then for all eleven the way
; their state shows is changed if it is new.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte of A, and the carry, always true.
    %at($C1305C, $C130E1)
BattleGfxCheckStates:
    lda.w busy_battler
    tax
    stx.b gfx_work_9
    lda.w fighter_present,x
    beq .L1
    jsr.w BattleGfxFindPose
.L1:
    inc.w busy_battler
    lda.w busy_battler
    cmp.b #$0B
    bne .L2
    inc.w poses_round_done
    lda.b #$03
    sta.w busy_battler
.L2:
    tdc
    tax
    stx.b gfx_work_9
.L3:
    jsr.w BattleGfxShowState
    inc.b gfx_work_9
    lda.b gfx_work_9
    cmp.b #$0B
    bne .L3
    rts

; @routine C1:308C BattleGfxShowState
; WHAT IT DOES: Begins the way of showing that a fighter's state asks for, if it is a new one.
; HOW: Its number is kept to compare with. What runs now is stopped, and one of 15 routines is
; called; with the top bit set, the first, which shows nothing.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: the high byte of A.
    %at($C1308C, $C13111)
BattleGfxShowState:
    ldx.b gfx_work_9
    lda.w fighter_present,x
    beq .L2
    lda.w wanted_state_looks,x
    cmp.w shown_state_looks,x
    beq .L2
    sta.w shown_state_looks,x
    stz.w state_mark_on,x
    stz.w member_glow_place,x
    stz.w fighter_is_out,x
    stz.w member_glow,x
    lda.w wanted_state_looks,x
    bpl .L1
    tdc
.L1:
    asl a
    tax
    jsr.w (BattleGfxStateLook,x)
.L2:
    rts

; @routine C1:30B6 BattleGfxStateShowsNot
; WHAT IT DOES: Way 0: a fighter shows no state.
; HOW: The mark and the run of colours are stopped. A member of the party gets his own colours
; back, 13 of them, from those kept.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C130B6, $C1313B)
BattleGfxStateShowsNot:
    ldx.b gfx_work_9
    stz.w state_look_cleared_too,x
    stz.w state_mark_on,x
    stz.w state_look_cleared,x
    stz.w member_glow,x
    stz.w state_own_colours,x
    cpx.w #$0003
    bcs .L2
    lda.w battler_palettes,x
    jsr.w BattleGfxTimes16
    tay
    ldx.w #$001A
.L1:
    lda.w sprite_palettes,y
    sta.w shown_sprite_palettes,y
    iny
    dex
    bne .L1
.L2:
    rts

; @routine C1:30E1 BattleGfxStateMark2
; WHAT IT DOES: Way 3: a fighter gets the third mark; one of the party also has two colours of
; his figure changed.
; HOW: Stops what was shown before. The two colours come from a table and take the places after
; the first three.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C130E1, $C13166)
BattleGfxStateMark2:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$20
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays+1
    sta.w state_mark_delay,x
    ldx.b gfx_work_9
    inc.w state_own_colours,x
    cpx.w #$0003
    bcs .L2
    lda.w battler_palettes,x
    jsr.w BattleGfxTimes16
    tay
    sty.b gfx_work_1
    ldx.w #$0018
.L1:
    lda.w sprite_palettes+2,y
    sta.w shown_sprite_palettes+2,y
    iny
    dex
    bne .L1
    ldy.b gfx_work_1
    lda.l state_figure_colours
    sta.w shown_sprite_palettes+6,y
    lda.l state_figure_colours+1
    sta.w shown_sprite_palettes+7,y
    lda.l state_figure_colours+2
    sta.w shown_sprite_palettes+8,y
    lda.l state_figure_colours+3
    sta.w shown_sprite_palettes+9,y
.L2:
    rts

; @routine C1:3141 BattleGfxStateMark7
; WHAT IT DOES: Way 14: a fighter gets the eighth mark.
; HOW: Stops what was shown before.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C13141, $C131C6)
BattleGfxStateMark7:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$70
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays+6
    sta.w state_mark_delay,x
    rts

; @routine C1:3163 BattleGfxStateMark6
; WHAT IT DOES: Way 9: a fighter gets the seventh mark.
; HOW: Stops what was shown before.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C13163, $C131E8)
BattleGfxStateMark6:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$60
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays+5
    sta.w state_mark_delay,x
    rts

; @routine C1:3185 BattleGfxStateColours
; WHAT IT DOES: Ways 6, 7, 11, 12 and 13: a fighter's colours begin to run through a list.
; HOW: Stops what was shown before, raises the flag for the colours and begins at the front of
; the list. Which list it is goes by the number of the way.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C13185, $C1320A)
BattleGfxStateColours:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w member_glow,x
    stz.w member_glow_place,x
    rts

; @routine C1:3191 BattleGfxStateMark1
; WHAT IT DOES: Ways 1, 2 and 10: a fighter gets the second mark.
; HOW: Unlike the others it does not stop what was shown before.
; WAITS: no.
; Entry: the fighter has a place of its own. Exit: nothing.
    %at($C13191, $C13216)
BattleGfxStateMark1:
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$10
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays
    sta.w state_mark_delay,x
    rts

; @routine C1:31B0 BattleGfxStateMark3
; WHAT IT DOES: Way 4: a fighter gets the fourth mark.
; HOW: Stops what was shown before.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C131B0, $C13235)
BattleGfxStateMark3:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$30
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays+2
    sta.w state_mark_delay,x
    rts

; @routine C1:31D2 BattleGfxStateMark4
; WHAT IT DOES: Way 5: a fighter gets the fifth mark.
; HOW: Stops what was shown before.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C131D2, $C13257)
BattleGfxStateMark4:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$40
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays+3
    sta.w state_mark_delay,x
    rts

; @routine C1:31F4 BattleGfxStateMark5
; WHAT IT DOES: Way 8: a fighter gets the sixth mark.
; HOW: Stops what was shown before.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: nothing.
    %at($C131F4, $C13279)
BattleGfxStateMark5:
    jsr.w BattleGfxStateShowsNot
    ldx.b gfx_work_9
    inc.w state_mark_on,x
    stz.w member_glow_place,x
    lda.b #$FF
    sta.w state_mark_picture,x
    lda.b #$50
    sta.w state_mark_kind,x
    lda.b #$01
    sta.w state_mark_countdown,x
    lda.l state_mark_delays+4
    sta.w state_mark_delay,x
    rts

; The jump table of BattleGfxShowState.
    %at($C13216, $C1329B)
BattleGfxStateLook:
    dw lo16(BattleGfxStateShowsNot)
    dw lo16(BattleGfxStateMark1)
    dw lo16(BattleGfxStateMark1)
    dw lo16(BattleGfxStateMark2)
    dw lo16(BattleGfxStateMark3)
    dw lo16(BattleGfxStateMark4)
    dw lo16(BattleGfxStateColours)
    dw lo16(BattleGfxStateColours)
    dw lo16(BattleGfxStateMark5)
    dw lo16(BattleGfxStateMark6)
    dw lo16(BattleGfxStateMark1)
    dw lo16(BattleGfxStateColours)
    dw lo16(BattleGfxStateColours)
    dw lo16(BattleGfxStateColours)
    dw lo16(BattleGfxStateMark7)
