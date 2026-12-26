; What the scripts and the player ask of the field, done between two frames: leaving the place, menus,
; doors and treasure chests, moved pieces of the map, and battles.

; @routine C0:0C76 FieldDoRequests
; WHAT IT DOES: Goes on with fades and does what scripts and the player have asked for: go to another
; place, open a menu, open a door, open a chest, move a piece of the map, start a battle.
; HOW: Each wish is a bit in one byte, and most are noted as done in the next one, where the scripts look
; for it. Leaving and menus come first and nothing else is done in that turn. An open door or chest is
; the map tile's number plus 1; the vertical blank draws it from the list of video addresses written
; here. A door can be one tile wide or two, and two tiles high or three. Before a piece of the map
; changes, the view is moved to a whole tile. If layers 1 and 2 change together, the first is built in a
; spare tile map and shown from there until both are done.
; WAITS: the vertical blank in some of them: once for each step of a fade, for a changed map three times
; and more; and as long as a menu or a battle goes on.
; Entry: nothing. Exit: nothing. Leaving a place does not come back.
    %at($C00C76, $C00C76)
FieldDoRequests:
    lda.b field_requests_done
    beq .L2
    bit.b #$02
    beq .L1
    jsr.w FieldFadeBrightness
    lda.b field_requests_done
.L1:
    bit.b #$08
    beq .L2
    jsr.w FieldFadeColour
.L2:
    lda.b field_requests
    bne .L3
    rts
.L3:
    bpl .L5
    lda.b field_brightness
    beq .L4
    bmi .L4
    dec.b field_brightness
    rts
.L4:
    jsr.w FieldDarkenScreen
    ldx.b place_number
    stx.b left_place_number
    ldy.b leader_object
    lda.w object_map_column,y
    sta.b left_x
    lda.w object_map_row,y
    sta.b left_y
    lda.w object_facing,y
    eor.b #$01
    sta.b left_facing
    ldx.b exit_place_number
    stx.b place_number
    ldx.b exit_position
    stx.b arrival_column
    lda.b exit_facing
    sta.b entry_facing
    ldx.w #$06FF
    txs
    brl FieldEnter
.L5:
    bit.b #$40
    bne .L6
    brl .L12
.L6:
    lda.b field_brightness
    beq .L7
    bmi .L7
    dec.b field_brightness
    lda.b player_control
    pha
    stz.b player_control
    jsr.w MapWalkAndScroll
    pla
    sta.b player_control
    jsl FieldMoveColoursEntry
    jsr.w FieldWaitForBlank
    bra .L6
.L7:
    jsr.w FieldDarkenScreen
    jsr.w FieldLeaveForMenu
    tdc
    xba
    lda.b script_menu_wanted
    beq .L9
    bmi .L10
    bit.b #$01
    bne .L8
    lda.b #$06
    bra .L11
.L8:
    lda.b #$00
    bra .L11
.L9:
    lda.b #$05
    brl FieldOpenExchange
.L10:
    rep #$20
    and.w #$003F
    tax
    sep #$20
    lda.b script_menu_wanted
    rol a
    rol a
    rol a
    and.b #$03
.L11:
    jsl MenuOpenEntry
    jsr.w FieldDarkenScreen
    jsr.w FieldHookBlank
    jsr.w FieldHookLine
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    jsr.w FieldComeBackFromMenu
    jsr.w ObjectSpritesClear
    lda.b #$40
    trb.b field_requests
    lda.b #$40
    tsb.b field_requests_done
    brl FieldShowAgain
.L12:
    bit.b #$10
    bne .L13
    brl .L24
.L13:
    lda.b #$10
    trb.b field_requests
    jsr.w FieldRememberDoor
    ldx.b door_x
    lda.l layer1_map,x
    cmp.b #$E6
    bne .L14
    brl .L19
.L14:
    cmp.b #$EC
    bne .L15
    brl .L20
.L15:
    cmp.b #$EE
    bne .L16
    brl .L21
.L16:
    cmp.b #$FA
    bne .L17
    brl .L22
.L17:
    cmp.b #$FC
    bne .L18
    brl .L23
.L18:
    brl .L24
.L19:
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    sep #$20
    stz.b tall_change_width
    jsr.w FieldPlayDoorSound
    rep #$20
    lda.w view_left
    sta.b field_scratch_count
    lda.w view_top
    sta.b field_scratch_row
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+2
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+4
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+6
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+8
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+10
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+12
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+14
    sep #$20
    lda.b #$10
    tsb.b tile_changes_wanted
    brl .L24
.L20:
    inc a
    sta.l layer1_map,x
    inx
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    dex
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    lda.b #$01
    sta.b tall_change_width
    jsr.w FieldPlayDoorSound
    rep #$20
    lda.w view_left
    sta.b field_scratch_count
    lda.w view_top
    sta.b field_scratch_row
    ldx.b door_x
    txa
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+2
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+4
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+6
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+8
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+10
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+12
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+14
    lda.b door_x
    inc a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+16
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+18
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+20
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+22
    lda.b door_x
    inc a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+24
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+26
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+28
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+30
    sep #$20
    lda.b #$10
    tsb.b tile_changes_wanted
    brl .L24
.L21:
    inc a
    sta.l layer1_map,x
    dex
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    inx
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    jsr.w FieldPlayDoorSound
    lda.b #$01
    sta.b tall_change_width
    rep #$20
    lda.w view_left
    sta.b field_scratch_count
    lda.w view_top
    sta.b field_scratch_row
    ldx.b door_x
    txa
    dec a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+2
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+4
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+6
    lda.b door_x
    dec a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+8
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+10
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+12
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+14
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+16
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+18
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+20
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+22
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+24
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+26
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+28
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+30
    sep #$20
    lda.b #$10
    tsb.b tile_changes_wanted
    brl .L24
.L22:
    inc a
    sta.l layer1_map,x
    inx
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    dex
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    inx
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    jsr.w FieldPlayDoorSound
    lda.b #$02
    sta.b tall_change_width
    rep #$20
    lda.w view_left
    sta.b field_scratch_count
    lda.w view_top
    sta.b field_scratch_row
    ldx.b door_x
    txa
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+2
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+4
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+6
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+8
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+10
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+12
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+14
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+16
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+18
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+20
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+22
    lda.b door_x
    inc a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+24
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+26
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+28
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+30
    lda.b door_x
    inc a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+32
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+34
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+36
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+38
    lda.b door_x
    inc a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+40
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+42
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+44
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+46
    sep #$20
    lda.b #$10
    tsb.b tile_changes_wanted
    brl .L24
.L23:
    inc a
    sta.l layer1_map,x
    dex
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    inx
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    dex
    lda.l layer1_map,x
    inc a
    sta.l layer1_map,x
    jsr.w FieldPlayDoorSound
    lda.b #$02
    sta.b tall_change_width
    rep #$20
    lda.w view_left
    sta.b field_scratch_count
    lda.w view_top
    sta.b field_scratch_row
    ldx.b door_x
    txa
    dec a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+2
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+4
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+6
    lda.b door_x
    dec a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+8
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+10
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+12
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+14
    lda.b door_x
    dec a
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+16
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+18
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+20
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+22
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+24
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+26
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+28
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+30
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+32
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+34
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+36
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+38
    lda.b door_x
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b door_y
    dec a
    dec a
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+40
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+42
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+44
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w tall_change_places+46
    sep #$20
    lda.b #$10
    tsb.b tile_changes_wanted
.L24:
    lda.b field_requests
    bit.b #$02
    bne .L25
    brl .L27
.L25:
    stz.b single_change_kind
    lda.b #$02
    trb.b field_requests
    jsr.w FieldPlayChestSound
    ldx.b chest_x
    lda.l layer1_map,x
    cmp.b #$FE
    beq .L26
    inc.b single_change_kind
    cmp.b #$E0
    beq .L26
    bra .L27
.L26:
    inc a
    sta.l layer1_map,x
    rep #$20
    lda.w view_left
    sta.b field_scratch_count
    lda.w view_top
    sta.b field_scratch_row
    txa
    asl a
    sec
    sbc.b field_scratch_count
    clc
    adc.w layer1_map_column
    and.w #$003F
    tay
    lda.b chest_y
    asl a
    sec
    sbc.b field_scratch_row
    clc
    adc.w layer1_map_row
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w single_change_places
    tya
    pha
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w single_change_places+2
    ply
    txa
    inc a
    and.w #$001F
    tax
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w single_change_places+4
    tya
    inc a
    and.w #$003F
    tay
    txa
    jsr.w MapFindCell
    clc
    adc.w background_map_places
    sta.w single_change_places+6
    sep #$20
    lda.b #$02
    tsb.b tile_changes_wanted
.L27:
    lda.b field_requests
    bit.b #$20
    bne .L28
    brl .L36
.L28:
    lda.b #$20
    trb.b field_requests
    lda.b #$01
    sta.b view_align_step
.L29:
    jsr.w MapAlignViewToTile
    jsr.w FieldRunObjects
    lda.b view_align_step
    beq .L30
    jsr.w FieldWaitForBlank
    bra .L29
.L30:
    jsr.w MapCopyBlock
    jsl FieldMoveColoursEntry
    jsr.w FieldWaitForBlank
    lda.b layers_to_redraw
    cmp.b #$01
    bne .L31
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer1
    pld
    jsr.w MapRestartLayer1
    jsr.w FieldBuildLines
    lda.b #$01
    sta.b map_uploads_wanted
    stz.b layers_to_redraw
    jsr.w FieldWaitForBlank
    jsr.w FieldBuildLines
    jsr.w MapDrawRightColumns
    brl FieldWaitForBlank+ver(-65536,-65536)
.L31:
    cmp.b #$02
    bne .L32
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer2
    pld
    jsr.w MapRestartLayer2
    jsr.w FieldBuildLines
    lda.b #$02
    sta.b map_uploads_wanted
    stz.b layers_to_redraw
    jsr.w FieldWaitForBlank
    jsr.w FieldBuildLines
    jsr.w MapDrawRightColumns
    brl FieldWaitForBlank+ver(-65536,-65536)
.L32:
    cmp.b #$03
    beq .L33
    brl .L34
.L33:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer1
    pld
    jsr.w FieldBuildLines
    lda.b #$03
    sta.b map_uploads_wanted
    stz.b layers_to_redraw
    jsr.w FieldWaitForBlank
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer2
    ldx.b background_map_places
    phx
    ldx.b background_map_places+6
    stx.b background_map_places
    plx
    stx.b background_map_places+6
    pld
    jsr.w MapRestartLayer1
    jsr.w MapRestartLayer2
    jsr.w FieldBuildLines
    lda.b #$02
    sta.b map_uploads_wanted
    jsr.w FieldWaitForBlank
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer1
    ldx.b background_map_places
    phx
    ldx.b background_map_places+6
    stx.b background_map_places
    plx
    stx.b background_map_places+6
    pld
    jsr.w MapRestartLayer1
    jsr.w FieldBuildLines
    lda.b #$01
    sta.b map_uploads_wanted
    jsr.w FieldWaitForBlank
    jsr.w FieldBuildLines
    jsr.w MapDrawRightColumns
    brl FieldWaitForBlank+ver(-65536,-65536)
.L34:
    cmp.b #$04
    bne .L35
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer3
    pld
    jsr.w MapRestartLayer3
    jsr.w FieldBuildLines
    lda.b #$04
    sta.b map_uploads_wanted
    stz.b layers_to_redraw
    jsr.w FieldWaitForBlank
    jsr.w FieldBuildLines
    jsr.w MapDrawRightColumns
    jsr.w FieldWaitForBlank
.L35:
    rts
.L36:
    bit.b #$01
    beq .L37
    jsr.w FieldPrepareBattle
    bcs .L38
    jsl FieldDriftLayers
    lda.b #$80
    tsb.b line_table_state
    jsr.w FieldBuildLines
    lda.b #$80
    trb.b line_table_state
    jsr.w FieldWaitForBlank
    jsl BattleGfxStartEntry
    jsr.w FieldHookBlank
    jsr.w FieldHookLine
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    lda.b #$01
    trb.b field_requests
    lda.b #$01
    tsb.b field_requests_done
    jsr.w FieldReturnFromBattle
    jsr.w FieldReopenDoors
    jsr.w ObjectTileRoomClear
    jsr.w FieldStandStillFrame
.L37:
    rts
.L38:
    lda.b #$01
    trb.b field_requests
    lda.b #$01
    tsb.b field_requests_done
    brl FieldStandStillFrame

; @routine C0:1B36 MapFindCell
; WHAT IT DOES: Says where a small tile lies in a layer's tile map, which is 64 tiles wide and 32 high.
; HOW: The tile map is two screens of 32 by 32 beside each other; the right one starts 1024 entries on.
; WAITS: no.
; Entry: a: the row; y: the column, 0 to 63. Exit: a: the entry's number.
    %at($C01B36, $C01B36)
MapFindCell:
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    tya
    cmp.w #$0020
    bcs .L1
    clc
    adc.b field_scratch_word
    rts
.L1:
    sec
    sbc.w #$0020
    clc
    adc.b field_scratch_word
    clc
    adc.w #$0400
    rts

; @routine C0:28AA FieldForgetDoors
; WHAT IT DOES: Empties the list of doors opened in this place.
; HOW: 16 words, one for each door, are set to $8080.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C028AA, $C028AA)
FieldForgetDoors:
    rep #$20
    lda.w #$8080
    ldx.w #$0000
.L1:
    sta.l doors_opened,x
    inx
    inx
    cpx.w #$0020
    bcc .L1
    sep #$20
    rts

; @routine C0:28C0 FieldRememberDoor
; WHAT IT DOES: Notes a door as opened, so that it is open again when the map is loaded after a menu or a
; battle.
; HOW: Goes through the list to the first empty entry, or stops where the door already stands. With 16
; doors in the list nothing is noted.
; WAITS: no.
; Entry: the door's place, in work RAM. Exit: nothing.
    %at($C028C0, $C028C0)
FieldRememberDoor:
    rep #$20
    ldx.w #$0000
.L1:
    lda.l doors_opened,x
    bmi .L3
    cmp.b door_x
    beq .L2
    inx
    inx
    cpx.w #$0020
    bcc .L1
.L2:
    sep #$20
    rts
.L3:
    lda.b door_x
    sta.l doors_opened,x
    bra .L2

; @routine C0:28E1 FieldReopenDoors
; WHAT IT DOES: Opens all noted doors again on a map that was just loaded.
; HOW: One call for each entry, up to the first empty one.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C028E1, $C028E1)
FieldReopenDoors:
    rep #$20
    ldx.w #$0000
.L1:
    lda.l doors_opened,x
    bmi .L2
    jsr.w FieldReopenDoor
    inx
    inx
    cpx.w #$0020
    bcc .L1
.L2:
    sep #$20
    rts

; @routine C0:28F9 FieldReopenDoor
; WHAT IT DOES: Puts the open door's tiles on the map where the closed ones are, without sound or
; drawing.
; HOW: The tile at the door's foot says which kind it is; all its tiles have fixed numbers. Any other
; tile there is left alone.
; WAITS: no.
; Entry: a: the door's place, column in the low byte and row in the high. Exit: nothing.
    %at($C028F9, $C028F9)
FieldReopenDoor:
    phx
    tax
    sep #$20
    lda.l layer1_map,x
    cmp.b #$E6
    beq .L2
    cmp.b #$EC
    beq .L3
    cmp.b #$EE
    beq .L4
    cmp.b #$FA
    beq .L5
    cmp.b #$FC
    bne .L1
    brl .L6
.L1:
    rep #$20
    plx
    rts
.L2:
    inc a
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$E7
    sta.l layer1_map,x
    bra .L1
.L3:
    inc a
    sta.l layer1_map,x
    inx
    lda.b #$EF
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$EB
    sta.l layer1_map,x
    lda.b #$E9
    dex
    sta.l layer1_map,x
    bra .L1
.L4:
    inc a
    sta.l layer1_map,x
    dex
    lda.b #$ED
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$E9
    sta.l layer1_map,x
    lda.b #$EB
    inx
    sta.l layer1_map,x
    bra .L1
.L5:
    inc a
    sta.l layer1_map,x
    inx
    lda.b #$FD
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$F9
    sta.l layer1_map,x
    lda.b #$F7
    dex
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$F3
    sta.l layer1_map,x
    lda.b #$F5
    inx
    sta.l layer1_map,x
    brl .L1
.L6:
    inc a
    sta.l layer1_map,x
    dex
    lda.b #$FB
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$F7
    sta.l layer1_map,x
    lda.b #$F9
    inx
    sta.l layer1_map,x
    rep #$20
    txa
    sec
    sbc.w #$0100
    tax
    sep #$20
    lda.b #$F5
    sta.l layer1_map,x
    lda.b #$F3
    dex
    sta.l layer1_map,x
    brl .L1
