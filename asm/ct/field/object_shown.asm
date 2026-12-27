; Which of the map's objects are on the screen: they are taken in when they come near its edges and let go
; when they leave, with their pictures, palettes and places in the lists the sprites are drawn from.

; @routine C0:A7E9 ObjectStatesClear
; WHAT IT DOES: Begins a map with no object on the screen.
; HOW: Two bytes for each of the map's objects, 0 and $FF, go through the work RAM port.
; WAITS: no.
; Entry: the number of objects is known. Exit: nothing.
    %at($C0A7E9, $C0A7E9)
ObjectStatesClear:
    phd
    rep #$20
    lda.w #$2100
    tcd
    sep #$20
    ldx.w #$0F00
    stx.b WMADDL
    lda.b #$00
    sta.b WMADDH
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$FF
.L1:
    stx.b WMDATA
    sty.b WMDATA
    dec a
    bne .L1
    rep #$10
    pld
    rts

; @routine C0:A810 ObjectsMoveAndShow
; WHAT IT DOES: The objects' frame: moves each, sees whether it is on the screen, and brings its picture and
; its place in the drawing order up to date.
; HOW: Goes through all objects by kind. The party's three and the others have a routine each for moving. One
; kind is only looked at, and one is left alone here. In the end the second member and then the leader are
; put at the head of their rows, but not when the last object of the map is one of the party.
;   The end of the loop is a comparison with a sign, so it holds for up to 64 objects.
; WAITS: no.
; Entry: the high byte of a is only handed through. Exit: nothing.
    %at($C0A810, $C0A810)
ObjectsMoveAndShow:
    lda.l script_object_count
    asl a
    sta.b object_loop_end
    ldx.b #$00
.L1:
    stx.b current_object
    lda.w object_type,x
    cmp.b #$03
    bcc .L6
    cmp.b #$08
    beq .L2
    cmp.b #$07
    beq .L5
    jsr.w ObjectMove
    jsr.w ObjectShownCheck
    bcc .L2
    jsr.w ObjectAnimationTick
    jsr.w ObjectRowLeave
    jsr.w ObjectScreenPlace
    jsr.w ObjectRowEnter
.L2:
    ldx.b current_object
    inx
    inx
    cpx.b object_loop_end
    bmi .L1
    lda.b second_member_object
    bmi .L3
    tax
    lda.w object_on_screen,x
    beq .L3
    stx.b current_object
    jsr.w ObjectRowLeave
    jsr.w ObjectRowEnter
.L3:
    lda.b leader_object
    bmi .L4
    tax
    lda.w object_on_screen,x
    beq .L4
    stx.b current_object
    jsr.w ObjectRowLeave
    jsr.w ObjectRowEnter
.L4:
    rts
.L5:
    jsr.w ObjectFixedShownCheck
    bra .L2
.L6:
    jsr.w ObjectMoveMember
    jsr.w ObjectShownCheck
    bcc .L7
    jsr.w ObjectAnimationTick
    jsr.w ObjectRowLeave
    jsr.w ObjectScreenPlace
    jsr.w ObjectRowEnter
.L7:
    ldx.b current_object
    inx
    inx
    cpx.b object_loop_end
    bmi .L1
    rts

; @routine C0:A88D ObjectShownCheck
; WHAT IT DOES: Tells whether an object is on the screen or near it, and does what goes with its coming and
; going.
; HOW: Only an object of a kind, whose drawing is switched on, can be there. Its tile is compared with the
; view's edges, a margin added to each. One that comes in is set up, gets a palette and a slot for its
; pictures and goes into the list of its row; one that goes out gives all of that back, and its pictures'
; room. If the one that goes was speaking and the script has asked for no place of the text window, the
; window rolls up. A counted animation of an object that is not there is held at two turns to go.
; WAITS: no.
; Entry: the object handled; the high byte of a is only handed through. Exit: c = true if it is to be
; drawn.
    %at($C0A88D, $C0A88D)
ObjectShownCheck:
    ldx.b current_object
    lda.w object_type,x
    bmi .L6
    lda.w object_drawing_state,x
    beq .L6
    bmi .L6
    lda.w view_left
    sec
    sbc.b #$04
    bcs .L1
    lda.b #$00
.L1:
    sta.b field_scratch_c3
    lda.w view_right
    clc
    adc.b #$04
    bcc .L2
    lda.b #$FF
.L2:
    sta.b shown_right_edge
    lda.w view_top
    sec
    sbc.b #$02
    bcs .L3
    lda.b #$00
.L3:
    sta.b field_scratch_c5
    lda.w view_bottom
    clc
    adc.b #$05
    bcc .L4
    lda.b #$FF
.L4:
    sta.b shown_lower_edge
    ldx.b current_object
    lda.w object_map_column,x
    asl a
    cmp.b field_scratch_c3
    bcc .L6
    cmp.b shown_right_edge
    bcs .L6
    lda.w object_map_row,x
    asl a
    cmp.b field_scratch_c5
    bcc .L6
    cmp.b shown_lower_edge
    bcs .L6
    lda.w object_on_screen,x
    bmi .L5
    lda.b #$80
    sta.w object_before_in_row,x
    sta.w object_after_in_row,x
    sta.w object_on_screen,x
    lda.b #$00
    sta.w object_animation_step,x
    stz.w object_pose_ticks,x
    stz.w object_sprite_state,x
    lda.b #$FF
    sta.w object_pose,x
    jsr.w ObjectTakePalette
    jsr.w SpriteSlotTake
    jsr.w ObjectRowEnter
.L5:
    sec
    rts
.L6:
    lda.w object_on_screen,x
    bpl .L7
    stz.w object_on_screen,x
    jsr.w ObjectTileRoomFreeAll
    jsr.w ObjectReleasePalette
    jsr.w SpriteSlotGiveBack
    jsr.w ObjectRowLeave
    ldx.b current_object
    lda.l object_text_shown,x
    beq .L7
    lda.b dialogue_place_wanted
    bne .L7
    lda.b #$0D
    sta.b dialogue_step
.L7:
    lda.l object_animation_turns,x
    beq .L8
    lda.b #$02
    sta.l object_animation_turns,x
.L8:
    clc
    rts

; @routine C0:A942 ObjectPaletteLetGo
; WHAT IT DOES: Gives an object's palette back, and says no in the carry. Nothing calls it.
; HOW: One call.
; WAITS: no.
; Entry: the object handled. Exit: nothing.
    %at($C0A942, $C0A942)
ObjectPaletteLetGo:
    jsr.w ObjectReleasePalette
    clc
    rts

; @routine C0:A947 ObjectFixedShownCheck
; WHAT IT DOES: Marks an object of the fixed kind as on the screen or not; nothing else goes with it.
; HOW: The edges get a margin, but none above, and are not held between 0 and 255. The comparisons look at
; the sign of the differences.
; WAITS: no.
; Entry: the object handled. Exit: nothing.
    %at($C0A947, $C0A947)
ObjectFixedShownCheck:
    lda.w view_left
    sec
    sbc.b #$04
    sta.b field_scratch_c3
    lda.w view_right
    clc
    adc.b #$04
    sta.b shown_right_edge
    lda.w view_top
    sta.b field_scratch_c5
    lda.w view_bottom
    clc
    adc.b #$05
    sta.b shown_lower_edge
    ldx.b current_object
    lda.w object_map_column,x
    asl a
    cmp.b field_scratch_c3
    bmi .L1
    cmp.b shown_right_edge
    bpl .L1
    lda.w object_map_row,x
    asl a
    cmp.b field_scratch_c5
    bmi .L1
    cmp.b shown_lower_edge
    bpl .L1
    lda.b #$80
    sta.w object_on_screen,x
    sec
    rts
.L1:
    stz.w object_on_screen,x
    clc
    rts

; @routine C0:B0E6 ObjectsShowAtStart
; WHAT IT DOES: Shows the objects that are on the screen when a map begins, before its first picture.
; HOW: Each object with a kind, except the fixed ones, is tested. For one that came in follow its place on
; the screen and in the lists, all of its picture's transfers sent at once, and its entry in a short list
; cleared. Then the list of sprites is built.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C0B0E6, $C0B0E6)
ObjectsShowAtStart:
    sep #$10
    lda.l script_object_count
    asl a
    sta.b object_loop_end
    ldx.b #$00
.L1:
    stx.b current_object
    lda.w object_type,x
    bmi .L3
    cmp.b #$07
    beq .L3
    jsr.w ObjectTakeInAtStart
    bcc .L3
    jsr.w ObjectScreenPlace
    jsr.w ObjectRowEnter
    stz.b object_upload_slot
.L2:
    jsr.w ObjectPoseMake
    bcs .L2
    phd
    rep #$10
    jsr.w ObjectPicturesUpload
    sep #$10
    pld
    jsr.w ObjectTileRoomFreeAll
.L3:
    ldx.b current_object
    inx
    inx
    cpx.b object_loop_end
    bcc .L1
    rep #$10
    brl SpriteListBuild

; @routine C0:B127 ObjectTakeInAtStart
; WHAT IT DOES: Sets an object up if it is on the screen when a map begins.
; HOW: As the check of every frame, with other margins: none above, and the left edge is held at 0 by its
; sign. It is set up whether it was on the screen before or not, and is in no list yet.
; WAITS: no.
; Entry: x = the object. Exit: true if it is on the screen.
    %at($C0B127, $C0B127)
ObjectTakeInAtStart:
    lda.w object_drawing_state,x
    beq .L3
    bmi .L3
    lda.w view_left
    sec
    sbc.b #$04
    bpl .L1
    lda.b #$00
.L1:
    sta.b field_scratch_c3
    lda.w view_right
    clc
    adc.b #$04
    sta.b shown_right_edge
    lda.w view_top
    bpl .L2
    lda.b #$00
.L2:
    sta.b field_scratch_c5
    lda.w view_bottom
    clc
    adc.b #$05
    sta.b shown_lower_edge
    ldx.b current_object
    lda.w object_map_column,x
    asl a
    cmp.b field_scratch_c3
    bcc .L3
    cmp.b shown_right_edge
    bcs .L3
    lda.w object_map_row,x
    asl a
    cmp.b field_scratch_c5
    bcc .L3
    cmp.b shown_lower_edge
    bcs .L3
    lda.b #$80
    sta.w object_before_in_row,x
    sta.w object_after_in_row,x
    sta.w object_on_screen,x
    lda.b #$00
    sta.w object_animation_step,x
    stz.w object_pose_ticks,x
    stz.w object_sprite_state,x
    lda.b #$FF
    sta.w object_pose,x
    jsr.w ObjectTakePalette
    jsr.w SpriteSlotTake
    sec
    rts
.L3:
    clc
    rts

; @routine C0:B192 ObjectSpritesClear
; WHAT IT DOES: Marks every object as having no sprites built yet, and empties a list of four objects.
; HOW: A byte of every object is set to 0, then the routine for the list goes on.
; WAITS: no.
; Entry: the number of objects is known. Exit: nothing.
    %at($C0B192, $C0B192)
ObjectSpritesClear:
    phd
    rep #$20
    lda.w #$1B00
    tcd
    sep #$20
    sep #$10
    lda.l script_object_count
    ldx.b #$00
    ldy.b #$00
.L1:
    stx.b object_sprite_state,y
    iny
    iny
    dec a
    bne .L1
    rep #$10
    pld
    brl ObjectTileRoomClear
