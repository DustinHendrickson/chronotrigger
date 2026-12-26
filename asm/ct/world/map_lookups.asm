; Looking things up on the world map: what an exit or an event place holds,
; and what lies at a spot of the map.

; @routine C2:6263 WorldReadExitName
; WHAT IT DOES: Notes which place name the exit under the leader shows.
; HOW: A byte of the exit's record.
; WAITS: no.
; Entry: the record's offset is noted. Exit: nothing.
    %at($C26263, $C261B7)
WorldReadExitName:
    ldx.w world_exit_found
    lda.l world_exit_names,x
    sta.w world_place_name
    rts

; @routine C2:626E WorldReadEventScript
; WHAT IT DOES: Notes the script that the event place under the leader starts.
; HOW: The place's record has a number; a table of the world has the script's address.
; WAITS: no.
; Entry: the record's offset is noted. The high byte of A takes part in the index; it is 0 in
; the game. Exit: nothing.
    %at($C2626E, $C261C2)
WorldReadEventScript:
    ldx.w world_event_found
    lda.l world_event_numbers,x
    asl a
    tax
    lda.l world_event_scripts,x
    sta.w world_event_script
    lda.l world_event_scripts_high,x
    sta.w world_event_script_high
    rts

; @routine C2:6286 WorldReadThirdRecord
; WHAT IT DOES: Notes the byte that the third kind of place under the leader holds.
; HOW: A byte of the place's record.
; WAITS: no.
; Entry: the record's offset is noted. Exit: nothing.
    %at($C26286, $C261DA)
WorldReadThirdRecord:
    ldx.w world_mark_found
    lda.l world_mark_values,x
    sta.w world_mark_value
    rts

; @routine C2:6291 WorldReadBlock
; WHAT IT DOES: Reads the map at a block, and does nothing with it. Nothing is known to call it.
; HOW: Row times 96 plus column, through a pointer. Two bytes are read; they stay in A.
; WAITS: no.
; Entry: the column, the row and the map's place are noted. Exit: nothing anybody reads.
    %at($C26291, $C261E5)
WorldReadBlock:
    sep #$20
    lda.b world_argument_2
    sta.w WRMPYA
    lda.b #$60
    sta.w WRMPYB
    rep #$20
    clc
    lda.b world_argument_1
    and.w #$00FF
    adc.w RDMPYL
    tay
    lda.b [world_object_tiles],y
    sep #$20
    rts

; @routine C2:62AE WorldReadGround
; WHAT IT DOES: Says what kind of ground a spot of the map has: whether one can walk, land or stand there.
; HOW: The spot counts half blocks. The halves of its column and row are the block, whose number
; picks two bytes of a table, one for its upper and one for its lower half. Each half byte
; is a corner: the high one the left, the low one the right.
; WAITS: no.
; Entry: the spot's column and row; the places of the map and the table. Exit: A, the ground, 0 to 15.
    %at($C262AE, $C26202)
WorldReadGround:
    sep #$20
    stz.b world_object_state
    stz.b world_object_frames
    stz.b world_sprite_x_or_work_word
    lsr.b world_argument_1
    rol.b world_object_state
    lsr.b world_argument_2
    rol.b world_object_frames
    lda.b world_argument_2
    sta.w WRMPYA
    lda.b #$60
    sta.w WRMPYB
    rep #$20
    clc
    lda.b world_argument_1
    and.w #$00FF
    adc.w RDMPYL
    tay
    lda.b [world_object_tiles],y
    and.w #$00FF
    asl a
    adc.b world_object_frames
    tay
    sep #$20
    lda.b [world_tile_kinds_pointer],y
    lsr.b world_object_state
    bcs .L1
    lsr a
    lsr a
    lsr a
    lsr a
    rts
.L1:
    and.b #$0F
    rts

; @routine C2:62ED WorldReadArea
; WHAT IT DOES: Reads the number, 0 to 15, that a spot has in a second map laid over the world.
; HOW: The map has 48 bytes a row and two spots a byte, the left one in the high half.
; WAITS: no.
; Entry: the spot's column and row. Exit: A, the number; carry, for a left spot the top bit of
; its right neighbour's number, for a right one always set.
    %at($C262ED, $C26241)
WorldReadArea:
    sep #$20
    lda.b #$7E
    sta.b world_object_x_fraction
    lda.b world_argument_2
    sta.w WRMPYA
    lda.b #$30
    sta.w WRMPYB
    rep #$20
    clc
    lda.w #$7200
    adc.w RDMPYL
    sta.b world_object_tiles
    lda.b world_argument_1
    and.w #$00FF
    lsr a
    tay
    sep #$20
    lda.b [world_object_tiles],y
    lsr.b world_argument_1
    bcs .L1
    lsr a
    lsr a
    lsr a
    lsr a
    rts
.L1:
    and.b #$0F
    rts
