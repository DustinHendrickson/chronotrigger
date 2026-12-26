; Event commands that turn an object: to one of the four sides, or towards another object.

; @routine C0:5535 EventFaceUp
; WHAT IT DOES: Event command $0F: the object turns to face up.
; HOW: The common part with the side.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C05535, $C05535)
EventFaceUp:
    lda.b #$00
    bra EventFaceSide

; @routine C0:5539 EventFaceDown
; WHAT IT DOES: Event command $17: the object turns to face down.
; HOW: The common part with the side.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C05539, $C05539)
EventFaceDown:
    lda.b #$01
    bra EventFaceSide

; @routine C0:553D EventFaceLeft
; WHAT IT DOES: Event command $1B: the object turns to face left.
; HOW: The common part with the side.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C0553D, $C0553D)
EventFaceLeft:
    lda.b #$02
    bra EventFaceSide

; @routine C0:5541 EventFaceRight
; WHAT IT DOES: Event command $1D: the object turns to face right.
; HOW: The common part with the side.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, carry clear: the object is done for this frame.
    %at($C05541, $C05541)
EventFaceRight:
    lda.b #$03
    bra EventFaceSide

; @routine C0:5545 EventFace
; WHAT IT DOES: Event command $A6: the object turns to the side the command gives.
; HOW: The byte is the side, 0 up, 1 down, 2 left, 3 right.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C05545, $C05545)
EventFace:
    iny
    tyx
    lda.l script_data,x

; @routine C0:554B EventFaceSide
; WHAT IT DOES: Turns the object at work.
; HOW: Fetches the object and goes on to the part for any object.
; WAITS: no.
; Entry: a = the side, y = the command's last byte. Exit: x = the next command, carry clear: the object
; is done for this frame.
    %at($C0554B, $C0554B)
EventFaceSide:
    ldx.b current_object

; @routine C0:554D EventTurnObject
; WHAT IT DOES: Turns an object to one of the four sides.
; HOW: Sets the side, and the animation's countdown to 0 so that the new picture comes at once.
; WAITS: no.
; Entry: a = the side, x = the object, y = the command's last byte. Exit: x = the next command, carry
; clear: the object at work is done for this frame.
    %at($C0554D, $C0554D)
EventTurnObject:
    sta.w object_facing,x
    stz.w object_pose_ticks,x
    tyx
    inx
    clc
    rts

; @routine C0:5557 EventFaceByVariable
; WHAT IT DOES: Event command $A7: the object turns to the side that one of the script's variables gives.
; HOW: The command's byte is the variable's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C05557, $C05557)
EventFaceByVariable:
    iny
    tyx
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.l event_script_variables,x
    bra EventFaceSide

; @routine C0:556C EventFaceOtherUp
; WHAT IT DOES: Event command $1E: turns another object to face up.
; HOW: The command's byte is twice the object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C0556C, $C0556C)
EventFaceOtherUp:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$00
    bra EventTurnObject

; @routine C0:5579 EventFaceOtherDown
; WHAT IT DOES: Event command $1F: turns another object to face down.
; HOW: The command's byte is twice the object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C05579, $C05579)
EventFaceOtherDown:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$01
    bra EventTurnObject

; @routine C0:5586 EventFaceOtherLeft
; WHAT IT DOES: Event command $25: turns another object to face left.
; HOW: The command's byte is twice the object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C05586, $C05586)
EventFaceOtherLeft:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$02
    bra EventTurnObject

; @routine C0:5593 EventFaceOtherRight
; WHAT IT DOES: Event command $26: turns another object to face right.
; HOW: The command's byte is twice the object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte, carry clear: the object is done for
; this frame.
    %at($C05593, $C05593)
EventFaceOtherRight:
    iny
    tyx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b #$03
    bra EventTurnObject

; @routine C0:55A0 EventFaceObject
; WHAT IT DOES: Event command $A8: the object turns towards another object.
; HOW: The command's byte is twice the other object's number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command; carry clear: the object is done for this frame; set
; if the other is out of play.
    %at($C055A0, $C055A0)
EventFaceObject:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax

; @routine C0:55A9 EventTurnTowards
; WHAT IT DOES: Turns the object at work towards another one.
; HOW: The direction is worked out from tile to tile, or from their places within the tile if both stand
; on the same one, and a table makes one of the four sides out of the 256 directions. Nothing happens if
; the other object is out of play.
; WAITS: no.
; Entry: x = the other object, y = the command, of two bytes. Exit: x = the next command; carry clear:
; the object is done for this frame; set if the other is out of play.
    %at($C055A9, $C055A9)
EventTurnTowards:
    lda.w object_type,x
    bmi .L2
    lda.w object_map_column,x
    sta.b way_to_column
    lda.w object_map_row,x
    sta.b way_to_row
    stx.b field_scratch_word
    ldx.b current_object
    lda.w object_map_column,x
    sta.b way_from_column
    lda.w object_map_row,x
    sta.b way_from_row
    cmp.b way_to_row
    bne .L1
    lda.b way_from_column
    cmp.b way_to_column
    bne .L1
    lda.w object_map_x,x
    sta.b way_from_column
    lda.w object_map_y,x
    sta.b way_from_row
    ldx.b field_scratch_word
    lda.w object_map_x,x
    sta.b way_to_column
    lda.w object_map_y,x
    sta.b way_to_row
.L1:
    jsr.w ObjectDirectionTo
    rep #$20
    lda.b direction_or_pose_wanted
    tax
    sep #$20
    lda.w facing_of_angle,x
    ldx.b current_object
    sta.w object_facing,x
    stz.w object_pose_ticks,x
    tyx
    inx
    inx
    clc
    rts
.L2:
    tyx
    inx
    inx
    sec
    rts

; @routine C0:5605 EventFaceMember
; WHAT IT DOES: Event command $A9: the object turns towards a member of the party.
; HOW: The command's byte is twice the member's place in the party, which gives the object.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command; carry clear: the object is done for this frame; set
; if the place is that of an object out of play.
    %at($C05605, $C05605)
EventFaceMember:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    tax
    lda.b leader_object,x
    tax
    brl EventTurnTowards
