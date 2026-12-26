; Battle animation scripts: moving a script on, and the numbers by which scripts name a point
; of the battle field or a direction to face.

; @routine C1:75BB BattleGfxScriptAdvance
; WHAT IT DOES: Every animation command ends here: moves the script on by the number of bytes
; given, 0 to come back to the same command in the next frame.
; HOW: Adds the number to the 24-bit address of the script. The bank is added to as a word, so
; the byte after the address takes part.
; WAITS: no.
; Entry: a, the number of bytes. Exit: 0.
    %at($C175BB, $C17640)
BattleGfxScriptAdvance:
    rep #$21
    adc.b anim_script_pointer
    sta.b anim_script_pointer
    lda.b anim_script_pointer+2
    adc.w #$0000
    sta.b anim_script_pointer+2
    tdc
    sep #$20
    rts

; @routine C1:75CC BattleGfxScriptFacing
; WHAT IT DOES: Works out the direction a script's command names.
; HOW: By the table of the kinds of direction; the answer, 0 to 3, goes to the script's
; direction.
; WAITS: no.
; Entry: a, the number of the direction; the figure's place in the scratch bytes. Exit: a, only
; its high byte counts.
    %at($C175CC, $C17651)
BattleGfxScriptFacing:
    phy
    phx
    tay
    asl a
    tax
    jsr.w (BattleGfxFacingKind,x)
    plx
    ply
    rts

; @routine C1:75D7 BattleGfxFacingLikeFighter
; WHAT IT DOES: Direction 0 to 9: the same as a fighter of the action faces.
; HOW: Copies it.
; WAITS: no.
; Entry: a, its high byte is part of the index; y, the fighter's place in the action. Exit:
; nothing.
    %at($C175D7, $C1765C)
BattleGfxFacingLikeFighter:
    tyx
    lda.w action_fighters,x
    tax
    lda.w fighter_facing,x
    sta.w script_facing
    rts

; @routine C1:75E3 BattleGfxFacingTowardsFighter
; WHAT IT DOES: Direction 10 to 19: towards a fighter of the action.
; HOW: The angle from the figure to the fighter, by the table that gives a direction for each.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the number. Exit: a, only its high byte
; counts.
    %at($C175E3, $C17668)
BattleGfxFacingTowardsFighter:
    lda.b gfx_work_1
    sta.b way_start_x
    lda.b gfx_work_1+1
    sta.b way_start_y
    tya
    sec
    sbc.b #$0A
    tax
    lda.w action_fighters,x
    tax
    lda.w fighter_x,x
    sta.b way_end_x
    lda.w fighter_y,x
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    tax
    lda.l facing_of_angle,x
    sta.w script_facing
    rts

; @routine C1:760A BattleGfxFacingFixed
; WHAT IT DOES: Direction 20 to 23: one of the four directions as such.
; HOW: The number less 20.
; WAITS: no.
; Entry: y, the number. Exit: nothing.
    %at($C1760A, $C1768F)
BattleGfxFacingFixed:
    tya
    sec
    sbc.b #$14
    sta.w script_facing
    rts

; @routine C1:7612 BattleGfxFacingTowardsMiddle
; WHAT IT DOES: Direction 24: towards the middle of the battle field.
; HOW: As towards a fighter, with the point 128 across, 112 down.
; WAITS: no.
; Entry: the figure's place in the scratch bytes. Exit: a, only its high byte counts.
    %at($C17612, $C17697)
BattleGfxFacingTowardsMiddle:
    lda.b gfx_work_1
    sta.b way_start_x
    lda.b gfx_work_1+1
    sta.b way_start_y
    lda.b #$80
    sta.b way_end_x
    lda.b #$70
    sta.b way_end_y
    jsr.w BattleGfxAngleBetween
    tax
    lda.l facing_of_angle,x
    sta.w script_facing
    rts

; @routine C1:762E BattleGfxScriptPoint
; WHAT IT DOES: Works out the point of the battle field a script's command names.
; HOW: By the table of the kinds of point; the answer goes to the script's point.
; WAITS: no.
; Entry: a, the number of the point. Exit: a, only its high byte counts.
    %at($C1762E, $C176B3)
BattleGfxScriptPoint:
    phy
    phx
    tay
    asl a
    tax
    jsr.w (BattleGfxPointKind,x)
    plx
    ply
    rts

; @routine C1:7639 BattleGfxPointFighter
; WHAT IT DOES: Point 0 to 8: where a fighter of the action stands.
; HOW: Copies its place.
; WAITS: no.
; Entry: a, its high byte is part of the index; y, the fighter's place in the action. Exit:
; nothing.
    %at($C17639, $C176BE)
BattleGfxPointFighter:
    lda.w action_fighters,y
    tax
    lda.w fighter_x,x
    sta.w script_point_x
    lda.w fighter_y,x
    sta.w script_point_y
    rts

; @routine C1:764A BattleGfxPointFighterBody
; WHAT IT DOES: Point 9 to 17: the middle of the body of a fighter of the action.
; HOW: Its place with the fighter's own distances from it added; down is held between 0 and
; 255, across is not.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the number. Exit: a, only its high byte
; counts.
    %at($C1764A, $C176CF)
BattleGfxPointFighterBody:
    tya
    sec
    sbc.b #$09
    tay
    lda.w action_fighters,y
    tax
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sta.w script_point_x
    lda.w fighter_body_dy,x
    bpl .L1
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    bcs .L2
    tdc
    bra .L2
.L1:
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    bcc .L2
    lda.b #$FF
.L2:
    sta.w script_point_y
    rts

; @routine C1:767D BattleGfxPointUnchanged
; WHAT IT DOES: Point 18: the script's point stays what it is.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1767D, $C17702)
BattleGfxPointUnchanged:
    rts

; @routine C1:767E BattleGfxPointHalfWayTarget
; WHAT IT DOES: Point 19: half way between the one who acts and the first target.
; HOW: Names the second fighter by its place in the action, 3, and goes on with the shared part.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: 0.
    %at($C1767E, $C17703)
BattleGfxPointHalfWayTarget:
    ldy.w #$0003
    sty.b gfx_work_3
    jmp.w BattleGfxPointHalfWayActor

; @routine C1:7686 BattleGfxPointHalfWayHelper1
; WHAT IT DOES: Point 20: half way between the one who acts and the first helper.
; HOW: Names the second fighter by its place in the action, 1, and goes on with the shared part.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: 0.
    %at($C17686, $C1770B)
BattleGfxPointHalfWayHelper1:
    ldy.w #$0001
    sty.b gfx_work_3
    jmp.w BattleGfxPointHalfWayActor

; @routine C1:768E BattleGfxPointHalfWayHelper2
; WHAT IT DOES: Point 21: half way between the one who acts and the second helper.
; HOW: Names the second fighter by its place in the action, 2, and goes on with the shared part.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: 0.
    %at($C1768E, $C17713)
BattleGfxPointHalfWayHelper2:
    ldy.w #$0002
    sty.b gfx_work_3

; @routine C1:7693 BattleGfxPointHalfWayActor
; WHAT IT DOES: The point half way between the one who acts and another fighter of the action.
; HOW: Looks up who acts and goes on with the point half way between any two.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; the other's place in the action in the
; scratch word. Exit: 0.
    %at($C17693, $C17718)
BattleGfxPointHalfWayActor:
    lda.w action_fighters
    tax

; @routine C1:7697 BattleGfxPointHalfWay
; WHAT IT DOES: The point half way between two fighters.
; HOW: Half the sum of their places, across and down.
; WAITS: no.
; Entry: a, its high byte is part of the index; x, the first fighter; the other's place in the
; action in the scratch word. Exit: 0.
    %at($C17697, $C1771C)
BattleGfxPointHalfWay:
    lda.w fighter_x,x
    sta.b gfx_work_1
    stz.b gfx_work_1+1
    lda.w fighter_y,x
    sta.b gfx_work_2
    stz.b gfx_work_2+1
    ldy.b gfx_work_3
    lda.w action_fighters,y
    tax
    lda.w fighter_x,x
    sta.b gfx_work_3
    stz.b gfx_work_3+1
    lda.w fighter_y,x
    sta.b gfx_work_4
    stz.b gfx_work_4+1
    rep #$21
    lda.b gfx_work_1
    adc.b gfx_work_3
    lsr a
    sta.b gfx_work_1
    clc
    lda.b gfx_work_2
    adc.b gfx_work_4
    lsr a
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b gfx_work_1
    sta.w script_point_x
    lda.b gfx_work_2
    sta.w script_point_y
    rts

; @routine C1:76D8 BattleGfxPointBetweenThree
; WHAT IT DOES: Point 22: the middle between the one who acts and both helpers, as far as
; across goes. Down gets the same number, a slip of the original.
; HOW: The three places are added up, across and down, and the sum divided by 3; but the sum
; across is divided both times.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, only its high byte counts.
    %at($C176D8, $C1775D)
BattleGfxPointBetweenThree:
    lda.w action_fighters
    tax
    lda.w fighter_x,x
    sta.b gfx_work_1
    stz.b gfx_work_1+1
    lda.w fighter_y,x
    sta.b gfx_work_2
    stz.b gfx_work_2+1
    lda.w action_fighters+1
    tax
    lda.w fighter_x,x
    sta.b gfx_work_3
    stz.b gfx_work_3+1
    lda.w fighter_y,x
    sta.b gfx_work_4
    stz.b gfx_work_4+1
    lda.w action_fighters+2
    tax
    lda.w fighter_x,x
    sta.b gfx_work_5
    stz.b gfx_work_5+1
    lda.w fighter_y,x
    sta.b gfx_work_6
    stz.b gfx_work_6+1
    rep #$21
    lda.b gfx_work_1
    adc.b gfx_work_3
    clc
    adc.b gfx_work_5
    sta.b gfx_work_1
    lda.b gfx_work_2
    adc.b gfx_work_4
    clc
    adc.b gfx_work_6
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b gfx_work_1
    sta.b dividend
    lda.b gfx_work_1+1
    sta.b dividend+1
    lda.b #$03
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w script_point_x
    lda.b gfx_work_1
    sta.b dividend
    lda.b gfx_work_1+1
    sta.b dividend+1
    lda.b #$03
    sta.b division_divisor
    jsr.w BattleGfxDivide
    lda.b division_quotient
    sta.w script_point_y
    rts

; @routine C1:774E BattleGfxPointInFront
; WHAT IT DOES: Point 23: 24 dots in front of the figure itself, the way it is heading.
; HOW: The sine of the heading gives how far down, of the heading and a quarter turn how far
; across. A fighter's place is a byte each way, an effect sprite's a word; for the sprite the
; steps are added as numbers without a sign, so to the left and upwards the point is a whole
; field further on, which only the high byte shows.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: a, only its high byte counts.
    %at($C1774E, $C177D3)
BattleGfxPointInFront:
    lda.w anim_script_slot
    cmp.b #$08
    bcs .L1
    tax
    lda.w action_fighters,x
    tax
    stx.b gfx_work_1
    lda.b #$18
    sta.b byte_factor_2
    lda.w fighter_walk_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    ldx.b gfx_work_1
    lda.b #$18
    sta.b byte_factor_2
    clc
    lda.w fighter_walk_heading,x
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2+1
    ldx.b gfx_work_1
    clc
    lda.w fighter_y,x
    adc.b gfx_work_2
    sta.w script_point_y
    clc
    lda.w fighter_x,x
    adc.b gfx_work_2+1
    sta.w script_point_x
    bra .L2
.L1:
    sec
    sbc.b #$08
    tax
    stx.b gfx_work_1
    lda.b #$18
    sta.b byte_factor_2
    lda.w sprite_walk_heading,x
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_2
    stz.b gfx_work_2+1
    ldx.b gfx_work_1
    lda.b #$18
    sta.b byte_factor_2
    clc
    lda.w sprite_walk_heading,x
    adc.b #$40
    jsr.w BattleGfxSineTimes
    sta.b gfx_work_3
    stz.b gfx_work_3+1
    lda.b gfx_work_1
    asl a
    tax
    rep #$21
    lda.w sprite_y,x
    adc.b gfx_work_2
    sta.w script_point_y
    clc
    lda.w sprite_x,x
    adc.b gfx_work_3
    sta.w script_point_x
    tdc
    sep #$20
.L2:
    rts

; @routine C1:77D1 BattleGfxPointMiddle
; WHAT IT DOES: Point 24: the middle of the field, 128 across and 128 down.
; HOW: Writes it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C177D1, $C17856)
BattleGfxPointMiddle:
    lda.b #$80
    sta.w script_point_x
    sta.w script_point_y
    rts

; @routine C1:77DA BattleGfxPointStartPlace
; WHAT IT DOES: Point 25 to 27: where the one who acts, or one of the helpers, stood when the
; action began.
; HOW: Copies the place noted then.
; WAITS: no.
; Entry: a, its high byte is part of the index; y, the number. Exit: nothing.
    %at($C177DA, $C1785F)
BattleGfxPointStartPlace:
    tya
    sec
    sbc.b #$19
    tax
    lda.w action_start_x,x
    sta.w script_point_x
    lda.w action_start_y,x
    sta.w script_point_y
    rts

; @routine C1:77EC BattleGfxPointSprite
; WHAT IT DOES: Point 28 to 35: where one of the eight effect sprites is.
; HOW: Its place and its shift, added as words.
; WAITS: no.
; Entry: a, its high byte is part of the index; y, the number. Exit: 0.
    %at($C177EC, $C17871)
BattleGfxPointSprite:
    tya
    sec
    sbc.b #$1C
    asl a
    tax
    rep #$21
    lda.w sprite_shift_x,x
    adc.w sprite_x,x
    sta.w script_point_x
    clc
    lda.w sprite_shift_y,x
    adc.w sprite_y,x
    sta.w script_point_y
    tdc
    sep #$20
    rts

; @routine C1:780B BattleGfxPointBetween
; WHAT IT DOES: Point 36 to 41, 50 to 56 and 57 to 63: a point part of the way from a fighter to
; the first target. The one who acts is the fighter, or for 50 to 56 the first helper; from 57
; on it is the middles of the bodies that count.
; HOW: A table gives, by the number, the shares of the two in eighths; each place is taken by
; its share, and the sum divided by 8.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the number. Exit: 0.
    %at($C1780B, $C17890)
BattleGfxPointBetween:
    lda.w action_fighters
    sta.b gfx_work_2
    cpy.w #$0032
    bcc .L2
    cpy.w #$0039
    bcc .L1
    tya
    sec
    sbc.b #$39
    bra .L3
.L1:
    lda.w action_fighters+1
    sta.b gfx_work_2
    tya
    sec
    sbc.b #$32
    bra .L3
.L2:
    tya
    sec
    sbc.b #$24
.L3:
    asl a
    tax
    lda.l point_shares,x
    sta.b gfx_work_1
    sta.b byte_factor_2
    lda.l point_shares+1,x
    sta.b gfx_work_1+1
    lda.b gfx_work_2
    tax
    cpy.w #$0039
    bcc .L5
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sta.b byte_factor_1
    lda.w fighter_body_dy,x
    bpl .L4
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    bcs .L6
    tdc
    bra .L6
.L4:
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    bcc .L6
    lda.b #$FF
    bra .L6
.L5:
    lda.w fighter_x,x
    sta.b byte_factor_1
    lda.w fighter_y,x
.L6:
    sta.b gfx_work_3
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_2
    lda.w first_two_targets
    tax
    cpy.w #$0039
    bcc .L8
    clc
    lda.w fighter_x,x
    adc.w fighter_body_dx,x
    sta.b byte_factor_1
    lda.w fighter_body_dy,x
    bpl .L7
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    bcs .L9
    tdc
    bra .L9
.L7:
    clc
    lda.w fighter_y,x
    adc.w fighter_body_dy,x
    bcc .L9
    lda.b #$FF
    bra .L9
.L8:
    lda.w fighter_x,x
    sta.b byte_factor_1
    lda.w fighter_y,x
.L9:
    sta.b gfx_work_3+1
    lda.b gfx_work_1+1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b byte_product
    adc.b gfx_work_2
    jsr.w BattleGfxOver8
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b gfx_work_2
    sta.w script_point_x
    lda.b gfx_work_3
    sta.b byte_factor_1
    lda.b gfx_work_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_2
    lda.b gfx_work_3+1
    sta.b byte_factor_1
    lda.b gfx_work_1+1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b byte_product
    adc.b gfx_work_2
    jsr.w BattleGfxOver8
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b gfx_work_2
    sta.w script_point_y
    rts

; @routine C1:7901 BattleGfxPointStored
; WHAT IT DOES: Point 42 to 49: one of the eight pairs of numbers that scripts can set.
; HOW: Copies the pair.
; WAITS: no.
; Entry: a, its high byte is part of the index; y, the number. Exit: nothing.
    %at($C17901, $C17986)
BattleGfxPointStored:
    tya
    sec
    sbc.b #$2A
    asl a
    tax
    lda.w script_variables,x
    sta.w script_point_x
    lda.w script_variables+1,x
    sta.w script_point_y
    rts

; @routine C1:7914 BattleGfxPointHalfWayHelpers
; WHAT IT DOES: Point 64: half way between the two helpers.
; HOW: Names them and goes on with the point half way between any two.
; WAITS: no.
; Entry: a, its high byte is part of the indexes. Exit: 0.
    %at($C17914, $C17999)
BattleGfxPointHalfWayHelpers:
    ldy.w #$0002
    sty.b gfx_work_3
    lda.w action_fighters+1
    tax
    jmp.w BattleGfxPointHalfWay

; @routine C1:7920 BattleGfxPointBetweenSprite
; WHAT IT DOES: Point 65 to 71: a point part of the way from the one who acts to the first
; effect sprite.
; HOW: As between two fighters, with the same table of shares. A scratch word the command may
; still need is put back at the end.
; WAITS: no.
; Entry: a, its high byte is part of the indexes; y, the number. Exit: 0.
    %at($C17920, $C179A5)
BattleGfxPointBetweenSprite:
    ldx.b gfx_work_4
    phx
    tya
    sec
    sbc.b #$41
    asl a
    tax
    lda.l point_shares,x
    sta.b gfx_work_1
    sta.b byte_factor_2
    lda.l point_shares+1,x
    sta.b gfx_work_1+1
    lda.w action_fighters
    tax
    lda.w fighter_x,x
    sta.b byte_factor_1
    lda.w fighter_y,x
    sta.b gfx_work_3
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_2
    lda.w sprite_x
    sta.b byte_factor_1
    lda.w sprite_y
    sta.b gfx_work_3+1
    lda.b gfx_work_1+1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b byte_product
    adc.b gfx_work_2
    jsr.w BattleGfxOver8
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b gfx_work_2
    sta.w script_point_x
    lda.b gfx_work_3
    sta.b byte_factor_1
    lda.b gfx_work_1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    ldx.b byte_product
    stx.b gfx_work_2
    lda.b gfx_work_3+1
    sta.b byte_factor_1
    lda.b gfx_work_1+1
    sta.b byte_factor_2
    jsr.w BattleGfxMultiply
    rep #$21
    lda.b byte_product
    adc.b gfx_work_2
    jsr.w BattleGfxOver8
    sta.b gfx_work_2
    tdc
    sep #$20
    lda.b gfx_work_2
    sta.w script_point_y
    plx
    stx.b gfx_work_4
    rts

; The jump table of BattleGfxScriptFacing.
    %at($C179A1, $C17A26)
BattleGfxFacingKind:
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingLikeFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingTowardsFighter)
    dw lo16(BattleGfxFacingFixed)
    dw lo16(BattleGfxFacingFixed)
    dw lo16(BattleGfxFacingFixed)
    dw lo16(BattleGfxFacingFixed)
    dw lo16(BattleGfxFacingTowardsMiddle)

; The jump table of BattleGfxScriptPoint.
    %at($C179D3, $C17A58)
BattleGfxPointKind:
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighter)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointFighterBody)
    dw lo16(BattleGfxPointUnchanged)
    dw lo16(BattleGfxPointHalfWayTarget)
    dw lo16(BattleGfxPointHalfWayHelper1)
    dw lo16(BattleGfxPointHalfWayHelper2)
    dw lo16(BattleGfxPointBetweenThree)
    dw lo16(BattleGfxPointInFront)
    dw lo16(BattleGfxPointMiddle)
    dw lo16(BattleGfxPointStartPlace)
    dw lo16(BattleGfxPointStartPlace)
    dw lo16(BattleGfxPointStartPlace)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointSprite)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointStored)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointBetween)
    dw lo16(BattleGfxPointHalfWayHelpers)
    dw lo16(BattleGfxPointBetweenSprite)
    dw lo16(BattleGfxPointBetweenSprite)
    dw lo16(BattleGfxPointBetweenSprite)
    dw lo16(BattleGfxPointBetweenSprite)
    dw lo16(BattleGfxPointBetweenSprite)
    dw lo16(BattleGfxPointBetweenSprite)
    dw lo16(BattleGfxPointBetweenSprite)
