; Event commands that put an object somewhere, say how fast it moves and how it stands in other objects'
; way, and show or hide it.

; @routine C0:4867 EventSetSolidity
; WHAT IT DOES: Event command $84: says how the object stands in others' way.
; HOW: The byte is kept as it is: bit 0 stops others from walking through it, with bit 1 the leader can
; push it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C04867, $C04867)
EventSetSolidity:
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_solidity,x
    iny
    tyx
    sec
    rts

; @routine C0:4876 EventSetScriptSpeed
; WHAT IT DOES: Event command $87: sets how often the object's script gets a turn.
; HOW: One more than the byte is the number of frames from turn to turn. The bit that switches the script
; off is kept, and the countdown that is running starts at the new number, with that bit.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04876, $C04876)
EventSetScriptSpeed:
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    inc a
    sta.b field_scratch_word
    lda.w object_script_delay,x
    and.b #$80
    ora.b field_scratch_word
    sta.w object_script_delay,x
    sta.w object_script_countdown,x
    tyx
    inx
    sec
    rts

; @routine C0:4B49 EventSetWalkSpeed
; WHAT IT DOES: Event command $89: sets how fast the object walks.
; HOW: Keeps the byte of the command with the object.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04B49, $C04B49)
EventSetWalkSpeed:
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_speed,x
    tyx
    inx
    sec
    rts

; @routine C0:4B58 EventSetWalkSpeedByVariable
; WHAT IT DOES: Event command $8A: sets how fast the object walks from one of the script's variables.
; HOW: The command's byte is the variable's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04B58, $C04B58)
EventSetWalkSpeedByVariable:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    ldx.b current_object
    sta.w object_speed,x
    tyx
    inx
    sec
    rts

; @routine C0:4B74 EventPlaceOnTile
; WHAT IT DOES: Event command $8B: puts the object on a tile.
; HOW: It stands in the middle of the tile's lower edge. If the ground decides which layers it stands
; before, that is looked up for the tile.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04B74, $C04B74)
EventPlaceOnTile:
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_map_column,x
    sta.b field_scratch_word
    lda.b #$80
    sta.w object_map_x,x
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_map_row,x
    sta.b field_scratch_word+1
    lda.b #$FF
    sta.w object_map_y,x
    lda.w object_depth_rule,x
    bpl .L1
    ldx.b field_scratch_word
    lda.l map_properties,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.b field_scratch_word
    lda.l map_properties_second,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_upper_depth,x
    lda.b field_scratch_word
    sta.w object_lower_depth,x
.L1:
    tyx
    inx
    sec
    rts

; @routine C0:4BC3 EventPlaceOnTileByVariables
; WHAT IT DOES: Event command $8C: puts the object on the tile that two of the script's variables name.
; HOW: Like $8B, except that the place within the tile from left to right stays as it was.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04BC3, $C04BC3)
EventPlaceOnTileByVariables:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    ldx.b current_object
    sta.w object_map_column,x
    sta.b field_scratch_word
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    ldx.b current_object
    sta.w object_map_row,x
    sta.b field_scratch_word+1
    lda.b #$FF
    sta.w object_map_y,x
    lda.w object_depth_rule,x
    bpl .L1
    ldx.b field_scratch_word
    lda.l map_properties,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.b field_scratch_word
    lda.l map_properties_second,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_upper_depth,x
    lda.b field_scratch_word
    sta.w object_lower_depth,x
.L1:
    tyx
    inx
    sec
    rts

; @routine C0:4C27 EventPlaceExactly
; WHAT IT DOES: Event command $8D: puts the object at a position that is exact to the pixel.
; HOW: Two words, whose high bytes are the tile and whose low bytes are the place in it. If the ground
; decides which layers the object stands before, that is looked up for the tile.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04C27, $C04C27)
EventPlaceExactly:
    iny
    tyx
    rep #$20
    lda.l script_data,x
    ldx.b current_object
    sta.w object_map_x,x
    iny
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_map_y,x
    sep #$20
    lda.w object_depth_rule,x
    bpl .L1
    lda.w object_map_row,x
    xba
    lda.w object_map_column,x
    tax
    lda.l map_properties,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.b field_scratch_word
    lda.l map_properties_second,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_upper_depth,x
    lda.b field_scratch_word
    sta.w object_lower_depth,x
.L1:
    tyx
    inx
    inx
    sec
    rts

; @routine C0:4C74 EventSetPriority
; WHAT IT DOES: Event command $8E: says which layers of the map the object stands before.
; HOW: With the top bit set the ground decides from now on, beginning with the tile it stands on.
; Otherwise bits 4 and 5 are the lower half's priority and bits 0 and 1 the upper half's. The sprite is
; drawn anew in either case.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry set.
    %at($C04C74, $C04C74)
EventSetPriority:
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_depth_rule,x
    bit.b #$80
    beq .L1
    lda.w object_map_row,x
    xba
    lda.w object_map_column,x
    tax
    lda.l map_properties,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    sta.b field_scratch_word
    lda.l map_properties_second,x
    and.b #$40
    lsr a
    lsr a
    ora.b #$20
    ldx.b current_object
    sta.w object_upper_depth,x
    lda.b field_scratch_word
    sta.w object_lower_depth,x
    lda.b #$FF
    sta.w object_pose,x
    stz.w object_pose_ticks,x
    tyx
    inx
    sec
    rts
.L1:
    sta.b field_scratch_word
    and.b #$30
    sta.w object_lower_depth,x
    lda.b field_scratch_word
    asl a
    asl a
    asl a
    asl a
    and.b #$30
    sta.w object_upper_depth,x
    lda.b #$FF
    sta.w object_pose,x
    stz.w object_pose_ticks,x
    tyx
    inx
    sec
    rts

; @routine C0:4CD5 EventShowObject
; WHAT IT DOES: Event command $90: shows the object.
; HOW: The common part with the value 1.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C04CD5, $C04CD5)
EventShowObject:
    ldx.b current_object
    lda.b #$01

; @routine C0:4CD9 EventSetShown
; WHAT IT DOES: Shows or hides an object; the common part of five commands.
; HOW: Keeps the value with the object; the parts that draw go by it.
; WAITS: no.
; Entry: a = the value, x = the object, y = the command's last byte. Exit: x = the next command, carry
; clear: the object is done for this frame.
    %at($C04CD9, $C04CD9)
EventSetShown:
    sta.w object_drawing_state,x
    tyx
    inx
    clc
    rts

; @routine C0:4CE0 EventHideObject
; WHAT IT DOES: Event command $91: hides the object.
; HOW: The common part with the value 0.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C04CE0, $C04CE0)
EventHideObject:
    ldx.b current_object
    lda.b #$00
    bra EventSetShown

; @routine C0:4CE6 EventHideObject80
; WHAT IT DOES: Event command $7E: hides the object in the second way.
; HOW: The common part with the value $80 instead of 0.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C04CE6, $C04CE6)
EventHideObject80:
    ldx.b current_object
    lda.b #$80
    bra EventSetShown

; @routine C0:4CEC EventShowOther
; WHAT IT DOES: Event command $7C: shows another object.
; HOW: The command's byte is twice the object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C04CEC, $C04CEC)
EventShowOther:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$01
    bra EventSetShown

; @routine C0:4CF9 EventHideOther
; WHAT IT DOES: Event command $7D: hides another object.
; HOW: The command's byte is twice the object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C04CF9, $C04CF9)
EventHideOther:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$00
    bra EventSetShown
