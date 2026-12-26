; Small services world scripts call for the places of their objects:
; put them somewhere by chance, or ask whether they show.

; @routine C2:754D WorldPlaceBelowScreen
; WHAT IT DOES: Puts the running object just under the screen, somewhere in the middle half of it.
; HOW: The map's column in tiles times 8, plus 64, plus 0 to 127 by chance; the row is 32 tiles
; under the map's.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, the last bit shifted out of the row.
    %at($C2754D, $C274A1)
WorldPlaceBelowScreen:
    jsr.w WorldChanceNumber
    and.b #$7F
    sta.b world_look_x
    stz.b world_object_script_bank
    ldx.b world_current_object
    rep #$20
    lda.b world_layer2_column
    asl a
    asl a
    asl a
    adc.b world_look_x
    clc
    adc.w #$0040
    sta.w world_object_x,x
    lda.b world_layer2_row
    clc
    adc.w #$0020
    asl a
    asl a
    asl a
    sta.w world_object_y,x
    rts

; @routine C2:7575 WorldPlaceBelowAtSpot
; WHAT IT DOES: Puts the running object just under the screen, near one fixed column of the world.
; HOW: Column 47 times 8, plus 0 to 255 by chance.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, the last bit shifted out of the row.
    %at($C27575, $C274C9)
WorldPlaceBelowAtSpot:
    jsr.w WorldChanceNumber
    sta.b world_look_x
    stz.b world_object_script_bank
    ldx.b world_current_object
    rep #$20
    lda.w #$002F
    asl a
    asl a
    asl a
    adc.b world_look_x
    sta.w world_object_x,x
    lda.b world_layer2_row
    clc
    adc.w #$0020
    asl a
    asl a
    asl a
    sta.w world_object_y,x
    rts

; @routine C2:7598 WorldPickSpeed
; WHAT IT DOES: Gives the running object one of 16 speeds by chance.
; HOW: A table has eight bytes for each: across and down, a word of fraction and a word of dots.
; WAITS: no.
; Entry: nothing. Exit: X, the place in the table; carry clear.
    %at($C27598, $C274EC)
WorldPickSpeed:
    jsr.w WorldChanceNumber
    ldy.b world_current_object
    rep #$20
    and.w #$000F
    asl a
    asl a
    asl a
    tax
    lda.l world_chance_speeds,x
    sta.w world_object_x_speed_fraction,y
    lda.l world_chance_speeds_across,x
    sta.w world_object_x_speed,y
    lda.l world_chance_speeds_down_fraction,x
    sta.w world_object_y_speed_fraction,y
    lda.l world_chance_speeds_down,x
    sta.w world_object_y_speed,y
    rts

; @routine C2:78A1 WorldIsOnScreen
; WHAT IT DOES: Tells a script whether the running object is on the screen or not far from it.
; HOW: Its place less the map's scroll must lie within 16 dots of the screen: the world is 1536
; dots across and 1024 down and goes round at its edges.
; WAITS: no.
; Entry: nothing. Exit: the answer, 1 or 0, at $0000; X, the object; carry clear if it is.
    %at($C278A1, $C277F5)
WorldIsOnScreen:
    ldx.b world_current_object
    rep #$20
    lda.w world_object_x,x
    sec
    sbc.b world_object_tiles_above
    clc
    adc.w #$0010
    bpl .L1
    clc
    adc.w #$0600
.L1:
    sta.b world_look_x
    lda.w world_object_y,x
    sec
    sbc.b world_object_way
    clc
    adc.w #$0010
    bpl .L2
    clc
    adc.w #$0400
.L2:
    sta.b world_look_y_or_script_wait
    lda.b world_look_x
    cmp.w #$0120
    bcs .L3
    lda.b world_look_y_or_script_wait
    cmp.w #$0110
    bcs .L3
    sep #$20
    lda.b #$01
    sta.b world_argument_1
    rts
.L3:
    sep #$20
    stz.b world_argument_1
    rts

; @routine C2:79C8 WorldSpeedUpDown
; WHAT IT DOES: Makes the running object faster downwards, by an eighth of a dot a frame.
; Nothing is known to call it.
; HOW: A 32-bit sum: the fraction and the whole dots of its speed.
; WAITS: no.
; Entry: nothing. Exit: nothing anybody reads.
    %at($C279C8, $C2791C)
WorldSpeedUpDown:
    rep #$20
    ldx.b world_current_object
    clc
    lda.w world_object_y_speed_fraction,x
    adc.w #$2000
    sta.w world_object_y_speed_fraction,x
    lda.w world_object_y_speed,x
    adc.w #$0000
    sta.w world_object_y_speed,x
    rts

; @routine C2:79E0 WorldNudgeRight
; WHAT IT DOES: Moves the running object 0 to 48 dots to the right by chance.
; HOW: The chance byte times 48, divided by 256 and rounded.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry, whether the place went past 65535.
    %at($C279E0, $C27934)
WorldNudgeRight:
    jsr.w WorldChanceNumber
    sta.w WRMPYA
    lda.b #$30
    sta.w WRMPYB
    nop
    nop
    nop
    nop
    lda.w RDMPYL
    bmi .L1
    lda.w RDMPYH
    bra .L2
.L1:
    lda.w RDMPYH
    inc a
.L2:
    rep #$20
    ldx.b world_current_object
    and.w #$00FF
    clc
    adc.w world_object_x,x
    sta.w world_object_x,x
    rts

; @routine C2:7A0C WorldPlaceInFirstSquare
; WHAT IT DOES: Puts the running object somewhere by chance in a square of the world 256 dots wide.
; HOW: The square's corner is 544 dots across and 56 down.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry clear.
    %at($C27A0C, $C27960)
WorldPlaceInFirstSquare:
    jsr.w WorldChanceNumber
    rep #$20
    ldx.b world_current_object
    and.w #$00FF
    clc
    adc.w #$0220
    sta.w world_object_x,x
    sep #$20
    jsr.w WorldChanceNumber
    rep #$20
    ldx.b world_current_object
    and.w #$00FF
    clc
    adc.w #$0038
    sta.w world_object_y,x
    rts

; @routine C2:7A31 WorldPlaceInSecondSquare
; WHAT IT DOES: Puts the running object somewhere by chance in another square,
; which reaches over the world's top.
; HOW: Its corner is 224 dots across and 72 above the top.
; WAITS: no.
; Entry: nothing. Exit: X, the object; carry set if it comes to lie below the top.
    %at($C27A31, $C27985)
WorldPlaceInSecondSquare:
    jsr.w WorldChanceNumber
    rep #$20
    ldx.b world_current_object
    and.w #$00FF
    clc
    adc.w #$00E0
    sta.w world_object_x,x
    sep #$20
    jsr.w WorldChanceNumber
    rep #$20
    ldx.b world_current_object
    and.w #$00FF
    clc
    adc.w #$FFB8
    sta.w world_object_y,x
    rts
