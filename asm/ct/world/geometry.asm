; Sums for the world map: sines, the direction between two places, chance numbers, and whether two
; things touch.

; @routine C2:225A WorldCosineFine
; WHAT IT DOES: The cosine of an angle, with 1024 steps to a full turn.
; HOW: The sine a quarter of a turn on.
; WAITS: no.
; Entry: a, the angle. Exit: a, the cosine, -255 to 255.
    %at($C2225A, $C2225A)
WorldCosineFine:
    clc
    adc.w #$0100

; @routine C2:225E WorldSineFine
; WHAT IT DOES: The sine of an angle, with 1024 steps to a full turn.
; HOW: A table of bytes; in the second half of the turn the value is made negative.
; WAITS: no.
; Entry: a, the angle. Exit: a, the sine, -255 to 255; carry set in the second half.
    %at($C2225E, $C2225E)
WorldSineFine:
    and.w #$03FF
    tax
    lda.l fine_sine_table,x
    and.w #$00FF
    cpx.w #$0200
    bcc .L1
    eor.w #$FFFF
    inc a
.L1:
    rtl

; @routine C2:2273 WorldCosine
; WHAT IT DOES: The cosine of an angle, with 256 steps to a full turn.
; HOW: The sine a quarter of a turn on.
; WAITS: no.
; Entry: a, the angle. Exit: a, the cosine, -128 to 128.
    %at($C22273, $C22273)
WorldCosine:
    clc
    adc.w #$0040

; @routine C2:2277 WorldSine
; WHAT IT DOES: The sine of an angle, with 256 steps to a full turn.
; HOW: A table of signed bytes. The two ends, 128 and -128, do not both fit in one and are
; given apart.
; WAITS: no.
; Entry: a, the angle. Exit: a, the sine, -128 to 128.
    %at($C22277, $C22277)
WorldSine:
    and.w #$00FF
    cmp.w #$0040
    beq .L2
    cmp.w #$00C0
    beq .L3
    tax
    lda.w sine_table,x
    bit.w #$0080
    bne .L1
    and.w #$00FF
    rtl
.L1:
    ora.w #$FF00
    rtl
.L2:
    lda.w #$0080
    rtl
.L3:
    lda.w #$FF80
    rtl

; @routine C2:229D WorldDirectionBetween
; WHAT IT DOES: The direction from one place of the map to another, with 256 steps to a full
; turn, the short way round the map.
; HOW: Both distances, a quarter as fine, are the row and the column in a table of angles
; inside a quarter turn. The signs of the distances then say which quarter it is. The table is read
; through bank 0.
; WAITS: no.
; Entry: one place at $08 (x) and $0A (y), the other at $0C and $0E. Exit: a, the direction, 0
; to $100; x, the offset in the table.
    %at($C2229D, $C2229D)
WorldDirectionBetween:
    sec
    lda.b world_look_y_or_script_wait
    sbc.b world_other_y_or_animation_wait
    sta.b world_argument_1
    bpl .L1
    eor.w #$FFFF
    inc a
.L1:
    sta.b world_object_state
    cmp.w #$0200
    bcc .L2
    sec
    sbc.w #$0400
    eor.w #$FFFF
    inc a
    sta.b world_object_state
    lda.b world_argument_1
    eor.w #$FFFF
    inc a
    sta.b world_argument_1
.L2:
    sec
    lda.b world_look_x
    sbc.b world_other_x
    sta.b world_sprite_x_or_work_word
    bpl .L3
    eor.w #$FFFF
    inc a
.L3:
    sta.b world_try_y
    cmp.w #$0300
    bcc .L4
    sec
    sbc.w #$0600
    eor.w #$FFFF
    inc a
    sta.b world_try_y
    lda.b world_sprite_x_or_work_word
    eor.w #$FFFF
    inc a
    sta.b world_sprite_x_or_work_word
.L4:
    lda.b world_try_y
    lsr a
    lsr a
    sta.b world_try_y
    lda.b world_object_state
    and.w #$FFFC
    asl a
    asl a
    asl a
    clc
    adc.b world_try_y
    tax
    sep #$20
    lda.w quarter_directions,x
    sta.b world_try_y
    rep #$20
    lda.b world_argument_1
    eor.b world_sprite_x_or_work_word
    bmi .L6
    lda.b world_sprite_x_or_work_word
    bmi .L5
    clc
    lda.w #$0080
    adc.b world_try_y
    rts
.L5:
    lda.b world_try_y
    rts
.L6:
    lda.b world_sprite_x_or_work_word
    bmi .L7
    sec
    lda.w #$0080
    sbc.b world_try_y
    rts
.L7:
    sec
    lda.w #$0100
    sbc.b world_try_y
    rts

; @routine C2:232A WorldLoadAngleUnused
; WHAT IT DOES: Reads the angle the routine before it worked out. Nothing is known to call it.
; HOW: Loads the byte and returns.
; WAITS: no.
; Entry: nothing. Exit: nothing anybody reads.
    %at($C2232A, $C2232A)
WorldLoadAngleUnused:
    lda.b world_try_y
    rts

; @routine C2:232D WorldSeedChance
; WHAT IT DOES: Sets the world map's chance numbers to their start, so they are the same after
; every opening of the map.
; HOW: Clears the place in the table and the byte behind it.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2232D, $C2232D)
WorldSeedChance:
    sep #$20
    stz.w world_chance_place
    stz.w world_chance_spare
    rts

; @routine C2:2336 WorldChanceNumber
; WHAT IT DOES: Gives a chance number from 0 to 255.
; HOW: The next byte of a table of 256, round and round.
; WAITS: no.
; Entry: nothing. Exit: a, the number.
    %at($C22336, $C22336)
WorldChanceNumber:
    sep #$30
    ldx.w world_chance_place
    lda.l random_numbers,x
    inc.w world_chance_place
    rep #$10
    rts

; @routine C2:2345 WorldThingsTouch
; WHAT IT DOES: Says whether two things on the map touch, such as the leader and the Epoch.
; HOW: Each has a place and a box around it: how far it reaches to the left, to the right, up and
; down. They touch if they do both across and down. The map's edges are not thought of.
; WAITS: no.
; Entry: the first place at $08 and $0A, its box pointed at from $10; the second at $0C and
; $0E, its box from $13. Exit: carry set if they touch.
    %at($C22345, $C22345)
WorldThingsTouch:
    rep #$20
    jsr.w WorldThingsTouchAcross
    bcc .L1
    jsr.w WorldThingsTouchDown
    bcc .L1
    sec
.L1:
    rts

; @routine C2:2353 WorldThingsTouchAcross
; WHAT IT DOES: Says whether two things on the map touch sideways.
; HOW: The distance less the reach of each towards the other has to be negative; at the same
; x they always touch.
; WAITS: no.
; Entry: the places and boxes as for both ways. Exit: carry set if so.
    %at($C22353, $C22353)
WorldThingsTouchAcross:
    ldy.w #$0002
    lda.b world_other_x
    sec
    sbc.b world_look_x
    beq .L2
    bcc .L1
    sec
    sbc.b [world_object_tiles],y
    sec
    sbc.b [world_tile_kinds_pointer]
    bmi .L2
    clc
    rts
.L1:
    eor.w #$FFFF
    inc a
    sec
    sbc.b [world_tile_kinds_pointer],y
    sec
    sbc.b [world_object_tiles]
    bmi .L2
    clc
    rts
.L2:
    sec
    rts

; @routine C2:2379 WorldThingsTouchDown
; WHAT IT DOES: Says whether two things on the map touch up or down.
; HOW: As sideways, with the reach up and down.
; WAITS: no.
; Entry: the places and boxes as for both ways. Exit: carry set if so.
    %at($C22379, $C22379)
WorldThingsTouchDown:
    sec
    lda.b world_other_y_or_animation_wait
    sbc.b world_look_y_or_script_wait
    beq .L2
    bcc .L1
    ldy.w #$0006
    sec
    sbc.b [world_object_tiles],y
    ldy.w #$0004
    sec
    sbc.b [world_tile_kinds_pointer],y
    bmi .L2
    clc
    rts
.L1:
    eor.w #$FFFF
    inc a
    ldy.w #$0006
    sec
    sbc.b [world_tile_kinds_pointer],y
    ldy.w #$0004
    sec
    sbc.b [world_object_tiles],y
    bmi .L2
    clc
    rts
.L2:
    sec
    rts
