; object_poses.c: making an object's picture. A pose is a list of 8 by 8
; tiles and the distances of its sprites; the tiles are put together in a
; buffer in work RAM, sent to video RAM later, and the sprites are listed.
; There is a routine for each size of object: 4, 8, 12 and 24 sprites of 16
; by 16 dots. The large ones are made in parts, one part a call, so that the
; work fits in a frame.

; @routine C0:CBDC ObjectPoseMake4
; WHAT IT DOES: Makes the next picture of a small object, four sprites, in one go.
; HOW: The pose comes from the animation, or is a fixed one. If it is new and there is
; room in the tile buffer, its 16 tiles are copied, two blocks of 8 are listed for the
; next vertical blank, and the sprites are listed beside the shown ones. Each sprite is
; given the depth of the object's upper or lower part by its height. When there is no
; room the picture is simply not made, and the object leaves the queue.
; WAITS: no.
; Entry: X the object. Exit: carry clear: done.
    %at($C0CBDC, $C0CBDC)
ObjectPoseMake4:
    lda.w object_tiles_bank,x
    sta.b field_source_pointer_bank
    lda.b #$7F
    sta.b field_target_pointer_bank
    rep #$20
    lda.w object_tiles_address,x
    sta.b field_source_pointer
    sep #$20
    lda.b #$E4
    sta.b field_list_pointer_bank
    lda.w object_animation_kind,x
    cmp.b #$03
    bne .L1
    lda.w object_fixed_pose,x
    bra .L2
.L1:
    jsr.w ObjectPoseLookUp
    bcs .L2
    rts
.L2:
    cmp.w object_pose,x
    bne .L4
.L3:
    clc
    rts
.L4:
    sta.b direction_or_pose_wanted
    jsr.w ObjectTileRoomTake1
    bcc .L3
    lda.b direction_or_pose_wanted
    sta.w object_pose,x
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$28
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0010
    sta.b field_scratch_counter
    ldy.w #$0000
    bra .L6
.L5:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L6:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L7
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L5
    bra .L8
.L7:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L5
.L8:
    sep #$10
    ldx.b current_object
    lda.w object_first_tile,x
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    ldx.b object_upload_slot
    sta.w object_upload_place,x
    clc
    adc.w #$0100
    sta.w object_upload_place_second,x
    ldx.b current_object
    lda.w object_buffer_place,x
    ldx.b object_upload_slot
    sta.w object_upload_from,x
    clc
    adc.w #$0100
    sta.w object_upload_from_second,x
    lda.w #$0100
    sta.w object_upload_size,x
    sta.w object_upload_size_second,x
    inc.w object_upload_waiting,x
    inx
    inx
    stz.w object_upload_waiting,x
    stx.b object_upload_slot
    rep #$20
    ldx.b current_object
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$0020
    lda.b [pose_pointer],y
    sta.l next_sprite_list+2,x
    bpl .L9
    lda.b #$FF
    bra .L10
.L9:
    lda.b #$00
.L10:
    sta.l next_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+10,x
    bpl .L11
    lda.b #$FF
    bra .L12
.L11:
    lda.b #$00
.L12:
    sta.l next_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+18,x
    bpl .L13
    lda.b #$FF
    bra .L14
.L13:
    lda.b #$00
.L14:
    sta.l next_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+26,x
    bpl .L15
    lda.b #$FF
    bra .L16
.L15:
    lda.b #$00
.L16:
    sta.l next_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+28,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l next_sprite_list+6,x
    inc a
    inc a
    sta.l next_sprite_list+14,x
    inc a
    inc a
    sta.l next_sprite_list+22,x
    inc a
    inc a
    sta.l next_sprite_list+30,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    lda.l next_sprite_list+4,x
    cmp.b #$E8
    bcc .L17
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+7,x
    bra .L18
.L17:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+7,x
.L18:
    lda.l next_sprite_list+12,x
    cmp.b #$E8
    bcc .L19
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+15,x
    bra .L20
.L19:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+15,x
.L20:
    lda.l next_sprite_list+20,x
    cmp.b #$E8
    bcc .L21
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+23,x
    bra .L22
.L21:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+23,x
.L22:
    lda.l next_sprite_list+28,x
    cmp.b #$E8
    bcc .L23
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+31,x
    bra .L24
.L23:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+31,x
.L24:
    ldx.b current_object
    inc.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:CDC8 ObjectPoseRestore4
; WHAT IT DOES: Lists the four sprites of a small object again from the pose it has.
; HOW: Distances, tiles and looks go straight to the shown list, which is marked as ready.
; No tile is copied.
; WAITS: no.
; Entry: the current object. Exit: nothing.
    %at($C0CDC8, $C0CDC8)
ObjectPoseRestore4:
    ldx.b current_object
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$28
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$0020
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+2,x
    bpl .L1
    lda.b #$FF
    bra .L2
.L1:
    lda.b #$00
.L2:
    sta.l shown_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+10,x
    bpl .L3
    lda.b #$FF
    bra .L4
.L3:
    lda.b #$00
.L4:
    sta.l shown_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+18,x
    bpl .L5
    lda.b #$FF
    bra .L6
.L5:
    lda.b #$00
.L6:
    sta.l shown_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+26,x
    bpl .L7
    lda.b #$FF
    bra .L8
.L7:
    lda.b #$00
.L8:
    sta.l shown_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+28,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l shown_sprite_list+6,x
    inc a
    inc a
    sta.l shown_sprite_list+14,x
    inc a
    inc a
    sta.l shown_sprite_list+22,x
    inc a
    inc a
    sta.l shown_sprite_list+30,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    lda.l shown_sprite_list+4,x
    cmp.b #$E8
    bcc .L9
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+7,x
    bra .L10
.L9:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+7,x
.L10:
    lda.l shown_sprite_list+12,x
    cmp.b #$E8
    bcc .L11
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+15,x
    bra .L12
.L11:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+15,x
.L12:
    lda.l shown_sprite_list+20,x
    cmp.b #$E8
    bcc .L13
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+23,x
    bra .L14
.L13:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+23,x
.L14:
    lda.l shown_sprite_list+28,x
    cmp.b #$E8
    bcc .L15
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+31,x
    bra .L16
.L15:
    lda.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+31,x
.L16:
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:CEF5 ObjectPoseMake8
; WHAT IT DOES: Makes the next picture of a middle sized object, eight sprites.
; HOW: An animated one is made in two parts; the parts done so far say which is next. A
; fixed pose is made at once: 32 tiles, sent as two blocks of 16, then the sprite list,
; and both parts are counted.
; WAITS: no.
; Entry: X the object. Exit: carry set: call again for the second part.
    %at($C0CEF5, $C0CEF5)
ObjectPoseMake8:
    lda.w object_tiles_bank,x
    sta.b field_source_pointer_bank
    lda.b #$7F
    sta.b field_target_pointer_bank
    rep #$20
    lda.w object_tiles_address,x
    sta.b field_source_pointer
    sep #$20
    lda.b #$E4
    sta.b field_list_pointer_bank
    lda.w object_animation_kind,x
    cmp.b #$03
    bne .L1
    bra .L3
.L1:
    lda.w object_sprite_state,x
    and.b #$7F
    beq .L2
    brl ObjectPoseMake8Second
.L2:
    brl ObjectPoseMake8First
.L3:
    lda.w object_fixed_pose,x
    cmp.w object_pose,x
    bne .L5
.L4:
    clc
    rts
.L5:
    sta.b direction_or_pose_wanted
    jsr.w ObjectTileRoomTake2
    bcc .L4
    lda.b direction_or_pose_wanted
    sta.w object_pose,x
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$50
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$20
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0020
    sta.b field_scratch_counter
    ldy.w #$0000
    bra .L7
.L6:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L7:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L8
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L6
    bra .L9
.L8:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L6
.L9:
    sep #$10
    ldx.b current_object
    lda.w object_first_tile,x
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    ldx.b object_upload_slot
    sta.w object_upload_place,x
    clc
    adc.w #$0100
    sta.w object_upload_place_second,x
    ldx.b current_object
    lda.w object_buffer_place,x
    ldx.b object_upload_slot
    sta.w object_upload_from,x
    clc
    adc.w #$0200
    sta.w object_upload_from_second,x
    lda.w #$0200
    sta.w object_upload_size,x
    sta.w object_upload_size_second,x
    inc.w object_upload_waiting,x
    inx
    inx
    stz.w object_upload_waiting,x
    stx.b object_upload_slot
    rep #$20
    ldx.b current_object
    lda.l bank0(object_sprite_list),x
    rep #$10
    tax
    sep #$20
    ldy.w #$0040
    lda.b [pose_pointer],y
    sta.l next_sprite_list+2,x
    bpl .L10
    lda.b #$FF
    bra .L11
.L10:
    lda.b #$00
.L11:
    sta.l next_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+10,x
    bpl .L12
    lda.b #$FF
    bra .L13
.L12:
    lda.b #$00
.L13:
    sta.l next_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+18,x
    bpl .L14
    lda.b #$FF
    bra .L15
.L14:
    lda.b #$00
.L15:
    sta.l next_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+26,x
    bpl .L16
    lda.b #$FF
    bra .L17
.L16:
    lda.b #$00
.L17:
    sta.l next_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+34,x
    bpl .L18
    lda.b #$FF
    bra .L19
.L18:
    lda.b #$00
.L19:
    sta.l next_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+42,x
    bpl .L20
    lda.b #$FF
    bra .L21
.L20:
    lda.b #$00
.L21:
    sta.l next_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+50,x
    bpl .L22
    lda.b #$FF
    bra .L23
.L22:
    lda.b #$00
.L23:
    sta.l next_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+58,x
    bpl .L24
    lda.b #$FF
    bra .L25
.L24:
    lda.b #$00
.L25:
    sta.l next_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+60,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l next_sprite_list+6,x
    inc a
    inc a
    sta.l next_sprite_list+14,x
    inc a
    inc a
    sta.l next_sprite_list+22,x
    inc a
    inc a
    sta.l next_sprite_list+30,x
    inc a
    inc a
    sta.l next_sprite_list+38,x
    inc a
    inc a
    sta.l next_sprite_list+46,x
    inc a
    inc a
    sta.l next_sprite_list+54,x
    inc a
    inc a
    sta.l next_sprite_list+62,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+7,x
    sta.l next_sprite_list+15,x
    sta.l next_sprite_list+23,x
    sta.l next_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+39,x
    sta.l next_sprite_list+47,x
    sta.l next_sprite_list+55,x
    sta.l next_sprite_list+63,x
    ldx.b current_object
    inc.w object_sprite_state,x
    inc.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:D124 ObjectPoseRestore8
; WHAT IT DOES: Lists the eight sprites of a middle sized object again from the pose it has.
; HOW: As ObjectPoseRestore4; the first four sprites have the depth of the upper part.
; WAITS: no.
; Entry: X the object. Exit: nothing.
    %at($C0D124, $C0D124)
ObjectPoseRestore8:
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$50
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    rep #$20
    lda.l bank0(object_sprite_list),x
    rep #$10
    tax
    sep #$20
    ldy.w #$0040
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+2,x
    bpl .L1
    lda.b #$FF
    bra .L2
.L1:
    lda.b #$00
.L2:
    sta.l shown_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+10,x
    bpl .L3
    lda.b #$FF
    bra .L4
.L3:
    lda.b #$00
.L4:
    sta.l shown_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+18,x
    bpl .L5
    lda.b #$FF
    bra .L6
.L5:
    lda.b #$00
.L6:
    sta.l shown_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+26,x
    bpl .L7
    lda.b #$FF
    bra .L8
.L7:
    lda.b #$00
.L8:
    sta.l shown_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+34,x
    bpl .L9
    lda.b #$FF
    bra .L10
.L9:
    lda.b #$00
.L10:
    sta.l shown_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+42,x
    bpl .L11
    lda.b #$FF
    bra .L12
.L11:
    lda.b #$00
.L12:
    sta.l shown_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+50,x
    bpl .L13
    lda.b #$FF
    bra .L14
.L13:
    lda.b #$00
.L14:
    sta.l shown_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+58,x
    bpl .L15
    lda.b #$FF
    bra .L16
.L15:
    lda.b #$00
.L16:
    sta.l shown_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+60,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l shown_sprite_list+6,x
    inc a
    inc a
    sta.l shown_sprite_list+14,x
    inc a
    inc a
    sta.l shown_sprite_list+22,x
    inc a
    inc a
    sta.l shown_sprite_list+30,x
    inc a
    inc a
    sta.l shown_sprite_list+38,x
    inc a
    inc a
    sta.l shown_sprite_list+46,x
    inc a
    inc a
    sta.l shown_sprite_list+54,x
    inc a
    inc a
    sta.l shown_sprite_list+62,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+7,x
    sta.l shown_sprite_list+15,x
    sta.l shown_sprite_list+23,x
    sta.l shown_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+39,x
    sta.l shown_sprite_list+47,x
    sta.l shown_sprite_list+55,x
    sta.l shown_sprite_list+63,x
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:D28A ObjectPoseMake8First
; WHAT IT DOES: The first part of a middle sized object's next picture: the upper 16 tiles.
; HOW: Looks up the pose and takes room for all of it; if it is not new, or there is no
; room, nothing is done. Then one part is counted.
; WAITS: no.
; Entry: X the object. Exit: carry set: call again for the second part.
    %at($C0D28A, $C0D28A)
ObjectPoseMake8First:
    jsr.w ObjectPoseLookUp
    bcs .L1
    rts
.L1:
    cmp.w object_pose,x
    bne .L3
.L2:
    clc
    rts
.L3:
    sta.b direction_or_pose_wanted
    jsr.w ObjectTileRoomTake2
    bcc .L2
    lda.b direction_or_pose_wanted
    sta.w object_pose,x
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$50
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0010
    sta.b field_scratch_counter
    ldy.w #$0000
    bra .L5
.L4:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L5:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L6
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L4
    bra .L7
.L6:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L4
.L7:
    sep #$30
    ldx.b current_object
    inc.w object_sprite_state,x
    sec
    rts

; @routine C0:D30D ObjectPoseMake8Second
; WHAT IT DOES: The second part of a middle sized object's next picture: the lower 16
; tiles and the sprite list.
; HOW: All 32 tiles are then listed for the next vertical blank as two blocks, and the
; second part is counted, which lets the picture be shown.
; WAITS: no.
; Entry: X the object. Exit: carry clear: done.
    %at($C0D30D, $C0D30D)
ObjectPoseMake8Second:
    rep #$20
    lda.w object_buffer_place,x
    clc
    adc.w #$0200
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$50
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$20
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0010
    sta.b field_scratch_counter
    ldy.w #$0020
    bra .L2
.L1:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L2:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L3
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L1
    bra .L4
.L3:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L1
.L4:
    sep #$10
    ldx.b current_object
    lda.w object_first_tile,x
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    ldx.b object_upload_slot
    sta.w object_upload_place,x
    clc
    adc.w #$0100
    sta.w object_upload_place_second,x
    ldx.b current_object
    lda.w object_buffer_place,x
    ldx.b object_upload_slot
    sta.w object_upload_from,x
    clc
    adc.w #$0200
    sta.w object_upload_from_second,x
    lda.w #$0200
    sta.w object_upload_size,x
    sta.w object_upload_size_second,x
    inc.w object_upload_waiting,x
    inx
    inx
    stz.w object_upload_waiting,x
    stx.b object_upload_slot
    ldx.b current_object
    lda.l bank0(object_sprite_list),x
    rep #$10
    tax
    sep #$20
    ldy.w #$0040
    lda.b [pose_pointer],y
    sta.l next_sprite_list+2,x
    bpl .L5
    lda.b #$FF
    bra .L6
.L5:
    lda.b #$00
.L6:
    sta.l next_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+10,x
    bpl .L7
    lda.b #$FF
    bra .L8
.L7:
    lda.b #$00
.L8:
    sta.l next_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+18,x
    bpl .L9
    lda.b #$FF
    bra .L10
.L9:
    lda.b #$00
.L10:
    sta.l next_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+26,x
    bpl .L11
    lda.b #$FF
    bra .L12
.L11:
    lda.b #$00
.L12:
    sta.l next_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+34,x
    bpl .L13
    lda.b #$FF
    bra .L14
.L13:
    lda.b #$00
.L14:
    sta.l next_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+42,x
    bpl .L15
    lda.b #$FF
    bra .L16
.L15:
    lda.b #$00
.L16:
    sta.l next_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+50,x
    bpl .L17
    lda.b #$FF
    bra .L18
.L17:
    lda.b #$00
.L18:
    sta.l next_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+58,x
    bpl .L19
    lda.b #$FF
    bra .L20
.L19:
    lda.b #$00
.L20:
    sta.l next_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+60,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l next_sprite_list+6,x
    inc a
    inc a
    sta.l next_sprite_list+14,x
    inc a
    inc a
    sta.l next_sprite_list+22,x
    inc a
    inc a
    sta.l next_sprite_list+30,x
    inc a
    inc a
    sta.l next_sprite_list+38,x
    inc a
    inc a
    sta.l next_sprite_list+46,x
    inc a
    inc a
    sta.l next_sprite_list+54,x
    inc a
    inc a
    sta.l next_sprite_list+62,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+7,x
    sta.l next_sprite_list+15,x
    sta.l next_sprite_list+23,x
    sta.l next_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+39,x
    sta.l next_sprite_list+47,x
    sta.l next_sprite_list+55,x
    sta.l next_sprite_list+63,x
    ldx.b current_object
    inc.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:D4F7 ObjectPoseMake12
; WHAT IT DOES: Makes the next picture of a large object, twelve sprites, in three parts.
; HOW: Each part copies 16 of the 48 tiles; the last one also lists two blocks for the
; next vertical blank and the sprites. The buffer is laid out so that two blocks are
; enough: in video RAM the object's tiles go on in the next pair of tile rows after eight
; sprites, or, from tile $68 on, after four, and the parts put their tiles where that
; asks for. An object that holds a fixed pose gets no picture here.
; WAITS: no.
; Entry: X the object. Exit: carry set: call again. With a fixed pose it is always set, so
; the queue never gets past such an object.
    %at($C0D4F7, $C0D4F7)
ObjectPoseMake12:
    lda.w object_tiles_bank,x
    sta.b field_source_pointer_bank
    lda.b #$7F
    sta.b field_target_pointer_bank
    rep #$20
    lda.w object_tiles_address,x
    sta.b field_source_pointer
    sep #$20
    lda.b #$E4
    sta.b field_list_pointer_bank
    lda.w object_animation_kind,x
    cmp.b #$03
    bne .L1
    rts
.L1:
    lda.w object_sprite_state,x
    and.b #$7F
    beq .L3
    cmp.b #$01
    beq .L5
    lda.w object_first_tile,x
    cmp.b #$68
    beq .L2
    brl .L45
.L2:
    brl .L74
.L3:
    lda.w object_first_tile,x
    cmp.b #$68
    beq .L4
    bra .L7
.L4:
    brl .L19
.L5:
    lda.w object_first_tile,x
    cmp.b #$68
    beq .L6
    brl .L27
.L6:
    brl .L36
.L7:
    jsr.w ObjectPoseLookUp
    bcs .L8
    rts
.L8:
    cmp.w object_pose,x
    bne .L10
.L9:
    clc
    rts
.L10:
    sta.b direction_or_pose_wanted
    jsr.w ObjectTileRoomTake3
    bcc .L9
    lda.b direction_or_pose_wanted
    sta.w object_pose,x
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0000
    bra .L12
.L11:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L12:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L13
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L11
    bra .L14
.L13:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L11
.L14:
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    clc
    adc.w #$0200
    sta.b field_target_pointer
    sta.w WMADDL
    rep #$10
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0010
    bra .L16
.L15:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L16:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L17
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L15
    bra .L18
.L17:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L15
.L18:
    sep #$30
    ldx.b current_object
    inc.w object_sprite_state,x
    sec
    rts
.L19:
    jsr.w ObjectPoseLookUp
    bcs .L20
    rts
.L20:
    cmp.w object_pose,x
    bne .L22
.L21:
    clc
    rts
.L22:
    sta.b direction_or_pose_wanted
    jsr.w ObjectTileRoomTake3
    bcc .L21
    lda.b direction_or_pose_wanted
    sta.w object_pose,x
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0010
    sta.b field_scratch_counter
    ldy.w #$0000
    bra .L24
.L23:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L24:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L25
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L23
    bra .L26
.L25:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L23
.L26:
    sep #$30
    ldx.b current_object
    inc.w object_sprite_state,x
    sec
    rts
.L27:
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    clc
    adc.w #$0100
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0020
    bra .L29
.L28:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L29:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L30
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L28
    bra .L31
.L30:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L28
.L31:
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    clc
    adc.w #$0300
    sta.b field_target_pointer
    sta.w WMADDL
    rep #$10
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0030
    bra .L33
.L32:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L33:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L34
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L32
    bra .L35
.L34:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L32
.L35:
    sep #$30
    ldx.b current_object
    inc.w object_sprite_state,x
    sec
    rts
.L36:
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    clc
    adc.w #$0200
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0020
    bra .L38
.L37:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L38:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L39
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L37
    bra .L40
.L39:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L37
.L40:
    rep #$20
    ldx.b current_object
    lda.w object_buffer_place,x
    clc
    adc.w #$0400
    sta.b field_target_pointer
    sta.w WMADDL
    rep #$10
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0030
    bra .L42
.L41:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L42:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L43
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L41
    bra .L44
.L43:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L41
.L44:
    sep #$30
    ldx.b current_object
    inc.w object_sprite_state,x
    sec
    rts
.L45:
    rep #$20
    lda.w object_buffer_place,x
    clc
    adc.w #$0400
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$20
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0010
    sta.b field_scratch_counter
    ldy.w #$0040
    bra .L47
.L46:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L47:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L48
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L46
    bra .L49
.L48:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L46
.L49:
    sep #$10
    ldx.b current_object
    lda.w object_first_tile,x
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    ldx.b object_upload_slot
    sta.w object_upload_place,x
    clc
    adc.w #$0300
    sta.w object_upload_place_second,x
    ldx.b current_object
    lda.w object_buffer_place,x
    ldx.b object_upload_slot
    sta.w object_upload_from,x
    clc
    adc.w #$0500
    sta.w object_upload_from_second,x
    lda.w #$0500
    sta.w object_upload_size,x
    lda.w #$0100
    sta.w object_upload_size_second,x
    inc.w object_upload_waiting,x
    inx
    inx
    stz.w object_upload_waiting,x
    stx.b object_upload_slot
    ldx.b current_object
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$0060
    lda.b [pose_pointer],y
    sta.l next_sprite_list+2,x
    bpl .L50
    lda.b #$FF
    bra .L51
.L50:
    lda.b #$00
.L51:
    sta.l next_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+10,x
    bpl .L52
    lda.b #$FF
    bra .L53
.L52:
    lda.b #$00
.L53:
    sta.l next_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+18,x
    bpl .L54
    lda.b #$FF
    bra .L55
.L54:
    lda.b #$00
.L55:
    sta.l next_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+26,x
    bpl .L56
    lda.b #$FF
    bra .L57
.L56:
    lda.b #$00
.L57:
    sta.l next_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+34,x
    bpl .L58
    lda.b #$FF
    bra .L59
.L58:
    lda.b #$00
.L59:
    sta.l next_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+42,x
    bpl .L60
    lda.b #$FF
    bra .L61
.L60:
    lda.b #$00
.L61:
    sta.l next_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+50,x
    bpl .L62
    lda.b #$FF
    bra .L63
.L62:
    lda.b #$00
.L63:
    sta.l next_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+58,x
    bpl .L64
    lda.b #$FF
    bra .L65
.L64:
    lda.b #$00
.L65:
    sta.l next_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+60,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+66,x
    bpl .L66
    lda.b #$FF
    bra .L67
.L66:
    lda.b #$00
.L67:
    sta.l next_sprite_list+67,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+68,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+74,x
    bpl .L68
    lda.b #$FF
    bra .L69
.L68:
    lda.b #$00
.L69:
    sta.l next_sprite_list+75,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+76,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+82,x
    bpl .L70
    lda.b #$FF
    bra .L71
.L70:
    lda.b #$00
.L71:
    sta.l next_sprite_list+83,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+84,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+90,x
    bpl .L72
    lda.b #$FF
    bra .L73
.L72:
    lda.b #$00
.L73:
    sta.l next_sprite_list+91,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+92,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l next_sprite_list+6,x
    inc a
    inc a
    sta.l next_sprite_list+14,x
    inc a
    inc a
    sta.l next_sprite_list+22,x
    inc a
    inc a
    sta.l next_sprite_list+30,x
    inc a
    inc a
    sta.l next_sprite_list+38,x
    inc a
    inc a
    sta.l next_sprite_list+46,x
    inc a
    inc a
    sta.l next_sprite_list+54,x
    inc a
    inc a
    sta.l next_sprite_list+62,x
    inc a
    inc a
    clc
    adc.b #$10
    sta.l next_sprite_list+70,x
    inc a
    inc a
    sta.l next_sprite_list+78,x
    inc a
    inc a
    sta.l next_sprite_list+86,x
    inc a
    inc a
    sta.l next_sprite_list+94,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+7,x
    sta.l next_sprite_list+15,x
    sta.l next_sprite_list+23,x
    sta.l next_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+39,x
    sta.l next_sprite_list+47,x
    sta.l next_sprite_list+55,x
    sta.l next_sprite_list+63,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+71,x
    sta.l next_sprite_list+79,x
    sta.l next_sprite_list+87,x
    sta.l next_sprite_list+95,x
    ldx.b current_object
    inc.w object_sprite_state,x
    sep #$10
    clc
    rts
.L74:
    rep #$20
    lda.w object_buffer_place,x
    clc
    adc.w #$0300
    sta.b field_target_pointer
    sep #$20
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    sep #$20
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0040
    bra .L76
.L75:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L76:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L77
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L75
    bra .L78
.L77:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L75
.L78:
    ldx.b current_object
    lda.w object_buffer_place,x
    clc
    adc.w #$0500
    sta.b field_target_pointer
    sta.w WMADDL
    lda.w #$0008
    sta.b field_scratch_counter
    ldy.w #$0050
    bra .L80
.L79:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L80:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L81
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L79
    bra .L82
.L81:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L79
.L82:
    sep #$10
    ldx.b current_object
    lda.w object_first_tile,x
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    ldx.b object_upload_slot
    sta.w object_upload_place,x
    clc
    adc.w #$0100
    sta.w object_upload_place_second,x
    ldx.b current_object
    lda.w object_buffer_place,x
    ldx.b object_upload_slot
    sta.w object_upload_from,x
    clc
    adc.w #$0100
    sta.w object_upload_from_second,x
    lda.w #$0100
    sta.w object_upload_size,x
    lda.w #$0500
    sta.w object_upload_size_second,x
    inc.w object_upload_waiting,x
    inx
    inx
    stz.w object_upload_waiting,x
    stx.b object_upload_slot
    ldx.b current_object
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$0060
    lda.b [pose_pointer],y
    sta.l next_sprite_list+2,x
    bpl .L83
    lda.b #$FF
    bra .L84
.L83:
    lda.b #$00
.L84:
    sta.l next_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+10,x
    bpl .L85
    lda.b #$FF
    bra .L86
.L85:
    lda.b #$00
.L86:
    sta.l next_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+18,x
    bpl .L87
    lda.b #$FF
    bra .L88
.L87:
    lda.b #$00
.L88:
    sta.l next_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+26,x
    bpl .L89
    lda.b #$FF
    bra .L90
.L89:
    lda.b #$00
.L90:
    sta.l next_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+34,x
    bpl .L91
    lda.b #$FF
    bra .L92
.L91:
    lda.b #$00
.L92:
    sta.l next_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+42,x
    bpl .L93
    lda.b #$FF
    bra .L94
.L93:
    lda.b #$00
.L94:
    sta.l next_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+50,x
    bpl .L95
    lda.b #$FF
    bra .L96
.L95:
    lda.b #$00
.L96:
    sta.l next_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+58,x
    bpl .L97
    lda.b #$FF
    bra .L98
.L97:
    lda.b #$00
.L98:
    sta.l next_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+60,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+66,x
    bpl .L99
    lda.b #$FF
    bra .L100
.L99:
    lda.b #$00
.L100:
    sta.l next_sprite_list+67,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+68,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+74,x
    bpl .L101
    lda.b #$FF
    bra .L102
.L101:
    lda.b #$00
.L102:
    sta.l next_sprite_list+75,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+76,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+82,x
    bpl .L103
    lda.b #$FF
    bra .L104
.L103:
    lda.b #$00
.L104:
    sta.l next_sprite_list+83,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+84,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+90,x
    bpl .L105
    lda.b #$FF
    bra .L106
.L105:
    lda.b #$00
.L106:
    sta.l next_sprite_list+91,x
    iny
    lda.b [pose_pointer],y
    sta.l next_sprite_list+92,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l next_sprite_list+6,x
    inc a
    inc a
    sta.l next_sprite_list+14,x
    inc a
    inc a
    sta.l next_sprite_list+22,x
    inc a
    inc a
    sta.l next_sprite_list+30,x
    inc a
    inc a
    clc
    adc.b #$10
    sta.l next_sprite_list+38,x
    inc a
    inc a
    sta.l next_sprite_list+46,x
    inc a
    inc a
    sta.l next_sprite_list+54,x
    inc a
    inc a
    sta.l next_sprite_list+62,x
    inc a
    inc a
    sta.l next_sprite_list+70,x
    inc a
    inc a
    sta.l next_sprite_list+78,x
    inc a
    inc a
    sta.l next_sprite_list+86,x
    inc a
    inc a
    sta.l next_sprite_list+94,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l next_sprite_list+7,x
    sta.l next_sprite_list+15,x
    sta.l next_sprite_list+23,x
    sta.l next_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+39,x
    sta.l next_sprite_list+47,x
    sta.l next_sprite_list+55,x
    sta.l next_sprite_list+63,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l next_sprite_list+71,x
    sta.l next_sprite_list+79,x
    sta.l next_sprite_list+87,x
    sta.l next_sprite_list+95,x
    ldx.b current_object
    inc.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:DD28 ObjectPoseRestore12
; WHAT IT DOES: Lists the twelve sprites of a large object again from the pose it has.
; HOW: As ObjectPoseRestore4. The tiles go on in the next pair of tile rows after eight
; sprites, or after four when the object's first tile is $68.
; WAITS: no.
; Entry: X the object. Exit: nothing.
    %at($C0DD28, $C0DD28)
ObjectPoseRestore12:
    lda.w object_first_tile,x
    cmp.b #$68
    beq .L1
    bra .L2
.L1:
    brl .L27
.L2:
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$0060
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+2,x
    bpl .L3
    lda.b #$FF
    bra .L4
.L3:
    lda.b #$00
.L4:
    sta.l shown_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+10,x
    bpl .L5
    lda.b #$FF
    bra .L6
.L5:
    lda.b #$00
.L6:
    sta.l shown_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+18,x
    bpl .L7
    lda.b #$FF
    bra .L8
.L7:
    lda.b #$00
.L8:
    sta.l shown_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+26,x
    bpl .L9
    lda.b #$FF
    bra .L10
.L9:
    lda.b #$00
.L10:
    sta.l shown_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+34,x
    bpl .L11
    lda.b #$FF
    bra .L12
.L11:
    lda.b #$00
.L12:
    sta.l shown_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+42,x
    bpl .L13
    lda.b #$FF
    bra .L14
.L13:
    lda.b #$00
.L14:
    sta.l shown_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+50,x
    bpl .L15
    lda.b #$FF
    bra .L16
.L15:
    lda.b #$00
.L16:
    sta.l shown_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+58,x
    bpl .L17
    lda.b #$FF
    bra .L18
.L17:
    lda.b #$00
.L18:
    sta.l shown_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+60,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+66,x
    bpl .L19
    lda.b #$FF
    bra .L20
.L19:
    lda.b #$00
.L20:
    sta.l shown_sprite_list+67,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+68,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+74,x
    bpl .L21
    lda.b #$FF
    bra .L22
.L21:
    lda.b #$00
.L22:
    sta.l shown_sprite_list+75,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+76,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+82,x
    bpl .L23
    lda.b #$FF
    bra .L24
.L23:
    lda.b #$00
.L24:
    sta.l shown_sprite_list+83,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+84,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+90,x
    bpl .L25
    lda.b #$FF
    bra .L26
.L25:
    lda.b #$00
.L26:
    sta.l shown_sprite_list+91,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+92,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l shown_sprite_list+6,x
    inc a
    inc a
    sta.l shown_sprite_list+14,x
    inc a
    inc a
    sta.l shown_sprite_list+22,x
    inc a
    inc a
    sta.l shown_sprite_list+30,x
    inc a
    inc a
    sta.l shown_sprite_list+38,x
    inc a
    inc a
    sta.l shown_sprite_list+46,x
    inc a
    inc a
    sta.l shown_sprite_list+54,x
    inc a
    inc a
    sta.l shown_sprite_list+62,x
    inc a
    inc a
    clc
    adc.b #$10
    sta.l shown_sprite_list+70,x
    inc a
    inc a
    sta.l shown_sprite_list+78,x
    inc a
    inc a
    sta.l shown_sprite_list+86,x
    inc a
    inc a
    sta.l shown_sprite_list+94,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+7,x
    sta.l shown_sprite_list+15,x
    sta.l shown_sprite_list+23,x
    sta.l shown_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+39,x
    sta.l shown_sprite_list+47,x
    sta.l shown_sprite_list+55,x
    sta.l shown_sprite_list+63,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+71,x
    sta.l shown_sprite_list+79,x
    sta.l shown_sprite_list+87,x
    sta.l shown_sprite_list+95,x
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    sep #$10
    clc
    rts
.L27:
    lda.w object_pose,x
    sta.w WRMPYA
    lda.b #$78
    sta.w WRMPYB
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w RDMPYL
    clc
    adc.w object_poses_address,x
    sta.b pose_pointer
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$0060
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+2,x
    bpl .L28
    lda.b #$FF
    bra .L29
.L28:
    lda.b #$00
.L29:
    sta.l shown_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+10,x
    bpl .L30
    lda.b #$FF
    bra .L31
.L30:
    lda.b #$00
.L31:
    sta.l shown_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+18,x
    bpl .L32
    lda.b #$FF
    bra .L33
.L32:
    lda.b #$00
.L33:
    sta.l shown_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+26,x
    bpl .L34
    lda.b #$FF
    bra .L35
.L34:
    lda.b #$00
.L35:
    sta.l shown_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+34,x
    bpl .L36
    lda.b #$FF
    bra .L37
.L36:
    lda.b #$00
.L37:
    sta.l shown_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+42,x
    bpl .L38
    lda.b #$FF
    bra .L39
.L38:
    lda.b #$00
.L39:
    sta.l shown_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+50,x
    bpl .L40
    lda.b #$FF
    bra .L41
.L40:
    lda.b #$00
.L41:
    sta.l shown_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+58,x
    bpl .L42
    lda.b #$FF
    bra .L43
.L42:
    lda.b #$00
.L43:
    sta.l shown_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+60,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+66,x
    bpl .L44
    lda.b #$FF
    bra .L45
.L44:
    lda.b #$00
.L45:
    sta.l shown_sprite_list+67,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+68,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+74,x
    bpl .L46
    lda.b #$FF
    bra .L47
.L46:
    lda.b #$00
.L47:
    sta.l shown_sprite_list+75,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+76,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+82,x
    bpl .L48
    lda.b #$FF
    bra .L49
.L48:
    lda.b #$00
.L49:
    sta.l shown_sprite_list+83,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+84,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+90,x
    bpl .L50
    lda.b #$FF
    bra .L51
.L50:
    lda.b #$00
.L51:
    sta.l shown_sprite_list+91,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+92,x
    ldy.b current_object
    lda.w object_first_tile,y
    sta.l shown_sprite_list+6,x
    inc a
    inc a
    sta.l shown_sprite_list+14,x
    inc a
    inc a
    sta.l shown_sprite_list+22,x
    inc a
    inc a
    sta.l shown_sprite_list+30,x
    inc a
    inc a
    clc
    adc.b #$10
    sta.l shown_sprite_list+38,x
    inc a
    inc a
    sta.l shown_sprite_list+46,x
    inc a
    inc a
    sta.l shown_sprite_list+54,x
    inc a
    inc a
    sta.l shown_sprite_list+62,x
    inc a
    inc a
    sta.l shown_sprite_list+70,x
    inc a
    inc a
    sta.l shown_sprite_list+78,x
    inc a
    inc a
    sta.l shown_sprite_list+86,x
    inc a
    inc a
    sta.l shown_sprite_list+94,x
    lda.w object_palette,y
    ora.w object_first_tile_high,y
    sta.b field_scratch_word
    ora.w object_upper_depth,y
    sta.l shown_sprite_list+7,x
    sta.l shown_sprite_list+15,x
    sta.l shown_sprite_list+23,x
    sta.l shown_sprite_list+31,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+39,x
    sta.l shown_sprite_list+47,x
    sta.l shown_sprite_list+55,x
    sta.l shown_sprite_list+63,x
    lda.b field_scratch_word
    ora.w object_lower_depth,y
    sta.l shown_sprite_list+71,x
    sta.l shown_sprite_list+79,x
    sta.l shown_sprite_list+87,x
    sta.l shown_sprite_list+95,x
    ldx.b current_object
    lda.b #$80
    sta.w object_sprite_state,x
    sep #$10
    clc
    rts

; @routine C0:E12A ObjectPoseMake24
; WHAT IT DOES: Makes the one picture of a very large object, twenty-four sprites, when
; it is put on the map or the map comes back.
; HOW: Its 96 tiles are put together in the buffer from the start and sent to video RAM
; at once, so the screen must be off. The sprites take tiles $40 to $8F in three double
; rows of eight, all with the same look, and go straight into the shown list. Entered
; with 16-bit index registers it takes the current object's number as a word.
; WAITS: no.
; Entry: X the object. Exit: Y the low byte of the place of the last distance in the pose.
    %at($C0E12A, $C0E12A)
ObjectPoseMake24:
    lda.w object_tiles_bank,x
    sta.b field_source_pointer_bank
    lda.b #$7F
    sta.b field_target_pointer_bank
    rep #$20
    lda.w object_tiles_address,x
    sta.b field_source_pointer
    sep #$20
    rep #$20
    ldx.b current_object
    lda.w #$3800
    sta.w object_buffer_place,x
    sta.b field_target_pointer
    sep #$20
    lda.b #$00
    sta.w object_pose,x
    lda.w object_poses_bank,x
    sta.b pose_pointer+2
    rep #$20
    lda.w object_poses_address,x
    sta.b pose_pointer
    sep #$30
    lda.b #$01
    sta.w WMADDH
    rep #$30
    lda.b field_target_pointer
    sta.w WMADDL
    lda.w #$0060
    sta.b field_scratch_counter
    ldy.w #$0000
    bra .L2
.L1:
    lda.b field_target_pointer
    clc
    adc.w #$0020
    sta.b field_target_pointer
.L2:
    lda.b [pose_pointer],y
    bit.w #$4000
    bne .L3
    jsr.w ObjectTileCopy
    iny
    iny
    dec.b field_scratch_counter
    bne .L1
    bra .L4
.L3:
    jsr.w ObjectTileCopyFlipped
    iny
    iny
    dec.b field_scratch_counter
    bne .L1
.L4:
    sep #$20
    lda.b #$80
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD7
    lda.b #$01
    sta.w DMAP7
    lda.b #$7F
    sta.w A1B7
    ldy.w #$0400
    sty.w VMADDL
    ldy.w #$3800
    sty.w A1T7L
    ldy.w #$0C00
    sty.w DAS7L
    lda.b #$80
    sta.w MDMAEN
    rep #$20
    ldx.b current_object
    lda.w object_sprite_list,x
    rep #$10
    tax
    sep #$20
    ldy.w #$00C0
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+2,x
    bpl .L5
    lda.b #$FF
    bra .L6
.L5:
    lda.b #$00
.L6:
    sta.l shown_sprite_list+3,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+4,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+10,x
    bpl .L7
    lda.b #$FF
    bra .L8
.L7:
    lda.b #$00
.L8:
    sta.l shown_sprite_list+11,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+12,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+18,x
    bpl .L9
    lda.b #$FF
    bra .L10
.L9:
    lda.b #$00
.L10:
    sta.l shown_sprite_list+19,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+20,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+26,x
    bpl .L11
    lda.b #$FF
    bra .L12
.L11:
    lda.b #$00
.L12:
    sta.l shown_sprite_list+27,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+28,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+34,x
    bpl .L13
    lda.b #$FF
    bra .L14
.L13:
    lda.b #$00
.L14:
    sta.l shown_sprite_list+35,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+36,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+42,x
    bpl .L15
    lda.b #$FF
    bra .L16
.L15:
    lda.b #$00
.L16:
    sta.l shown_sprite_list+43,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+44,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+50,x
    bpl .L17
    lda.b #$FF
    bra .L18
.L17:
    lda.b #$00
.L18:
    sta.l shown_sprite_list+51,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+52,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+58,x
    bpl .L19
    lda.b #$FF
    bra .L20
.L19:
    lda.b #$00
.L20:
    sta.l shown_sprite_list+59,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+60,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+66,x
    bpl .L21
    lda.b #$FF
    bra .L22
.L21:
    lda.b #$00
.L22:
    sta.l shown_sprite_list+67,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+68,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+74,x
    bpl .L23
    lda.b #$FF
    bra .L24
.L23:
    lda.b #$00
.L24:
    sta.l shown_sprite_list+75,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+76,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+82,x
    bpl .L25
    lda.b #$FF
    bra .L26
.L25:
    lda.b #$00
.L26:
    sta.l shown_sprite_list+83,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+84,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+90,x
    bpl .L27
    lda.b #$FF
    bra .L28
.L27:
    lda.b #$00
.L28:
    sta.l shown_sprite_list+91,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+92,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+98,x
    bpl .L29
    lda.b #$FF
    bra .L30
.L29:
    lda.b #$00
.L30:
    sta.l shown_sprite_list+99,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+100,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+106,x
    bpl .L31
    lda.b #$FF
    bra .L32
.L31:
    lda.b #$00
.L32:
    sta.l shown_sprite_list+107,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+108,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+114,x
    bpl .L33
    lda.b #$FF
    bra .L34
.L33:
    lda.b #$00
.L34:
    sta.l shown_sprite_list+115,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+116,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+122,x
    bpl .L35
    lda.b #$FF
    bra .L36
.L35:
    lda.b #$00
.L36:
    sta.l shown_sprite_list+123,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+124,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+130,x
    bpl .L37
    lda.b #$FF
    bra .L38
.L37:
    lda.b #$00
.L38:
    sta.l shown_sprite_list+131,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+132,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+138,x
    bpl .L39
    lda.b #$FF
    bra .L40
.L39:
    lda.b #$00
.L40:
    sta.l shown_sprite_list+139,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+140,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+146,x
    bpl .L41
    lda.b #$FF
    bra .L42
.L41:
    lda.b #$00
.L42:
    sta.l shown_sprite_list+147,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+148,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+154,x
    bpl .L43
    lda.b #$FF
    bra .L44
.L43:
    lda.b #$00
.L44:
    sta.l shown_sprite_list+155,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+156,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+162,x
    bpl .L45
    lda.b #$FF
    bra .L46
.L45:
    lda.b #$00
.L46:
    sta.l shown_sprite_list+163,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+164,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+170,x
    bpl .L47
    lda.b #$FF
    bra .L48
.L47:
    lda.b #$00
.L48:
    sta.l shown_sprite_list+171,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+172,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+178,x
    bpl .L49
    lda.b #$FF
    bra .L50
.L49:
    lda.b #$00
.L50:
    sta.l shown_sprite_list+179,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+180,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+186,x
    bpl .L51
    lda.b #$FF
    bra .L52
.L51:
    lda.b #$00
.L52:
    sta.l shown_sprite_list+187,x
    iny
    lda.b [pose_pointer],y
    sta.l shown_sprite_list+188,x
    lda.b #$40
    sta.l shown_sprite_list+6,x
    lda.b #$42
    sta.l shown_sprite_list+14,x
    lda.b #$44
    sta.l shown_sprite_list+22,x
    lda.b #$46
    sta.l shown_sprite_list+30,x
    lda.b #$48
    sta.l shown_sprite_list+38,x
    lda.b #$4A
    sta.l shown_sprite_list+46,x
    lda.b #$4C
    sta.l shown_sprite_list+54,x
    lda.b #$4E
    sta.l shown_sprite_list+62,x
    lda.b #$60
    sta.l shown_sprite_list+70,x
    lda.b #$62
    sta.l shown_sprite_list+78,x
    lda.b #$64
    sta.l shown_sprite_list+86,x
    lda.b #$66
    sta.l shown_sprite_list+94,x
    lda.b #$68
    sta.l shown_sprite_list+102,x
    lda.b #$6A
    sta.l shown_sprite_list+110,x
    lda.b #$6C
    sta.l shown_sprite_list+118,x
    lda.b #$6E
    sta.l shown_sprite_list+126,x
    lda.b #$80
    sta.l shown_sprite_list+134,x
    lda.b #$82
    sta.l shown_sprite_list+142,x
    lda.b #$84
    sta.l shown_sprite_list+150,x
    lda.b #$86
    sta.l shown_sprite_list+158,x
    lda.b #$88
    sta.l shown_sprite_list+166,x
    lda.b #$8A
    sta.l shown_sprite_list+174,x
    lda.b #$8C
    sta.l shown_sprite_list+182,x
    lda.b #$8E
    sta.l shown_sprite_list+190,x
    lda.b #$22
    sta.l shown_sprite_list+7,x
    sta.l shown_sprite_list+15,x
    sta.l shown_sprite_list+23,x
    sta.l shown_sprite_list+31,x
    sta.l shown_sprite_list+39,x
    sta.l shown_sprite_list+47,x
    sta.l shown_sprite_list+55,x
    sta.l shown_sprite_list+63,x
    sta.l shown_sprite_list+71,x
    sta.l shown_sprite_list+79,x
    sta.l shown_sprite_list+87,x
    sta.l shown_sprite_list+95,x
    sta.l shown_sprite_list+103,x
    sta.l shown_sprite_list+111,x
    sta.l shown_sprite_list+119,x
    sta.l shown_sprite_list+127,x
    sta.l shown_sprite_list+135,x
    sta.l shown_sprite_list+143,x
    sta.l shown_sprite_list+151,x
    sta.l shown_sprite_list+159,x
    sta.l shown_sprite_list+167,x
    sta.l shown_sprite_list+175,x
    sta.l shown_sprite_list+183,x
    sta.l shown_sprite_list+191,x
    rts
