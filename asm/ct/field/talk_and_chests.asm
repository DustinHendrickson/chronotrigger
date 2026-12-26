; The button for talking and searching: who stands before the leader, and what lies in the treasure chest
; there.

; @routine C0:1AAC FieldCheckTalkButton
; WHAT IT DOES: Looks at the button for talking: lets a waiting text go on, or starts the talk function
; of the one the leader faces, or opens the treasure chest before him.
; HOW: Without control nothing but the text reacts. An object already noted for a talk is taken without a
; new search. The chest is looked for in any case.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01AAC, $C01AAC)
FieldCheckTalkButton:
    lda.w action_pressed
    bit.b #$80
    bne .L1
    rts
.L1:
    ldx.b dialogue_wait
    beq .L2
    cpx.w #$FFFF
    bne .L2
    inx
    stx.b dialogue_wait
    rts
.L2:
    lda.b player_control
    bne .L3
    rts
.L3:
    lda.b talk_object
    bpl .L4
    ldx.b leader_object
    lda.w object_facing,x
    asl a
    jsr.w FieldFindTalkPartner
    bcc .L5
.L4:
    sep #$30
    jsr.w EventTalkToObject
    rep #$10
.L5:
    brl FieldSearchChest

; @routine C0:1CFC FieldFindTalkPartner
; WHAT IT DOES: Finds the object the leader faces and is close enough to talk to.
; HOW: Keeps the leader's position and asks one of four tests, one for each direction, about every object
; that is shown, from the last to the second. The first that passes is taken, not the nearest.
; WAITS: no.
; Entry: a: twice the leader's facing (up, down, left, right). Exit: true with the object in work RAM, or
; false with $80 there.
    %at($C01CFC, $C01CFC)
FieldFindTalkPartner:
    rep #$20
    and.w #$0006
    sta.b field_scratch_count
    lda.w #$0080
    sta.b talk_object
    ldx.b leader_object
    lda.w object_map_x,x
    sta.b field_scratch_c3
    lda.w object_map_y,x
    sta.b field_scratch_c5
    sep #$30
    lda.l script_object_count
    asl a
    tax
.L1:
    lda.w object_on_screen,x
    bne .L3
.L2:
    dex
    dex
    bne .L1
    lda.b #$80
    sta.b talk_object
    rep #$10
    clc
    rts
.L3:
    lda.w object_type,x
    bmi .L2
    cmp.b #$07
    beq .L4
    cpx.b leader_object
    beq .L2
    stx.b talk_object
    ldx.b field_scratch_count
    jsr.w (FieldTalkTest,x)
    ldx.b talk_object
    bcc .L2
    rep #$10
    rts
.L4:
    stx.b talk_object
    ldx.b field_scratch_count
    jsr.w (FieldTalkTest,x)
    ldx.b talk_object
    bcc .L2
    rep #$10
    rts

; @routine C0:1D5E FieldTalkUp
; WHAT IT DOES: Tells whether an object stands close above the leader.
; HOW: Up to 28 pixels away and up to 12 to either side. The first difference is one less when the carry
; was clear.
; WAITS: no.
; Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
    %at($C01D5E, $C01D5E)
FieldTalkUp:
    rep #$20
    ldx.b talk_object
    lda.w object_map_y,x
    sbc.b field_scratch_c5
    bpl FieldTalkTooFar
    eor.w #$FFFF
    cmp.w #$01C0
    bcs FieldTalkTooFar
    lda.w object_map_x,x
    sbc.b field_scratch_c3
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$00C0
    bcs FieldTalkTooFar
    sep #$20
    sec
    rts

; @routine C0:1D84 FieldTalkDown
; WHAT IT DOES: Tells whether an object stands close below the leader.
; HOW: As the test upwards, with the other sign.
; WAITS: no.
; Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
    %at($C01D84, $C01D84)
FieldTalkDown:
    rep #$20
    ldx.b talk_object
    lda.w object_map_y,x
    sbc.b field_scratch_c5
    bmi FieldTalkTooFar
    cmp.w #$01C0
    bcs FieldTalkTooFar
    lda.w object_map_x,x
    sbc.b field_scratch_c3
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$00C0
    bcs FieldTalkTooFar
    sep #$20
    sec
    rts

; @routine C0:1DA7 FieldTalkTooFar
; WHAT IT DOES: The answer no of the four tests.
; HOW: Clears the carry.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C01DA7, $C01DA7)
FieldTalkTooFar:
    sep #$20
    clc
    rts

; @routine C0:1DAB FieldTalkLeft
; WHAT IT DOES: Tells whether an object stands close to the left of the leader.
; HOW: As the test upwards, with the axes exchanged.
; WAITS: no.
; Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
    %at($C01DAB, $C01DAB)
FieldTalkLeft:
    rep #$20
    ldx.b talk_object
    lda.w object_map_x,x
    sbc.b field_scratch_c3
    bpl FieldTalkTooFar
    eor.w #$FFFF
    cmp.w #$01C0
    bcs FieldTalkTooFar
    lda.w object_map_y,x
    sbc.b field_scratch_c5
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$00C0
    bcs FieldTalkTooFar
    sep #$20
    sec
    rts

; @routine C0:1DD1 FieldTalkRight
; WHAT IT DOES: Tells whether an object stands close to the right of the leader.
; HOW: As the test downwards, with the axes exchanged.
; WAITS: no.
; Entry: c: the carry; the object and the kept position in work RAM. Exit: true if it is close enough.
    %at($C01DD1, $C01DD1)
FieldTalkRight:
    rep #$20
    ldx.b talk_object
    lda.w object_map_x,x
    sbc.b field_scratch_c3
    bmi FieldTalkTooFar
    cmp.w #$01C0
    bcs FieldTalkTooFar
    lda.w object_map_y,x
    sbc.b field_scratch_c5
    bpl .L1
    eor.w #$FFFF
.L1:
    cmp.w #$00C0
    bcs FieldTalkTooFar
    sep #$20
    sec
    rts

; @routine C0:1DF4 FieldSearchChest
; WHAT IT DOES: Opens the treasure chest before the leader: gives the party what is in it, asks for the
; open chest's picture and shows the text that says what was found, or that it is empty.
; HOW: The map's treasure marks give a number, the number an entry of the place's list: the tile, checked
; once more, and the contents. The entry's place in the list of the whole game is the number of the bit
; that tells it was opened. Contents with the top bit are money, half the amount; else an item, unless
; bit 14 is set: then the chest opens and nothing is given or said. While a window is open nothing
; happens.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01DF4, $C01DF4)
FieldSearchChest:
    lda.b dialogue_step
    bne .L1
    ldx.b leader_object
    lda.w object_facing,x
    asl a
    rep #$20
    and.w #$0006
    tax
    jsr.w (FieldSearchTile,x)
    bcs .L2
.L1:
    sep #$20
    rts
.L2:
    rep #$20
    and.w #$007F
    asl a
    asl a
    clc
    adc.w place_chests_begin
    tax
    lda.l chest_positions,x
    cmp.b field_scratch_count
    bne .L1
    stx.b field_scratch_row
    txa
    sec
    sbc.w chest_records_begin
    lsr a
    lsr a
    sta.b field_scratch_word
    lsr a
    lsr a
    lsr a
    and.w #$003F
    tax
    sep #$20
    lda.b field_scratch_word
    and.b #$07
    tay
    lda.w bit_masks,y
    sta.b field_scratch_word
    lda.l chests_opened,x
    bit.b field_scratch_word
    bne .L5
    ora.b field_scratch_word
    sta.l chests_opened,x
    lda.b #$02
    tsb.b field_requests
    ldx.b field_scratch_count
    stx.b chest_x
    ldx.b field_scratch_row
    rep #$20
    lda.l chest_contents,x
    bmi .L4
    bit.w #$4000
    beq .L3
    sep #$20
    rts
.L3:
    and.w #$01FF
    sta.l event_script_variables
    tay
    sep #$20
    lda.b #$01
    jsl BattleGiveOutside
    lda.b #$00
    brl FieldShowOwnText
.L4:
    asl a
    sta.w text_money
    tay
    sep #$20
    lda.b #$04
    jsl BattleGiveOutside
    lda.b #$01
    brl FieldShowOwnText
.L5:
    lda.b #$02
    brl FieldShowOwnText

; @routine C0:1E9A FieldSearchUp
; WHAT IT DOES: Looks for a treasure on the map tile above the leader, and if there is none on the one
; above that.
; HOW: The mark of a tile without a treasure has the top bit set.
; WAITS: no.
; Entry: nothing. Exit: a: the mark last read; the carry set if it is a treasure's, whose tile is in work
; RAM.
    %at($C01E9A, $C01E9A)
FieldSearchUp:
    sep #$20
    ldx.b leader_object
    lda.w object_map_row,x
    dec a
    xba
    lda.w object_map_column,x
    tax
    stx.b field_scratch_count
    lda.l map_chest_numbers,x
    bmi .L1
    sec
    rts
.L1:
    ldx.b leader_object
    lda.w object_map_row,x
    dec a
    dec a
    xba
    lda.w object_map_column,x
    tax
    stx.b field_scratch_count
    lda.l map_chest_numbers,x
    bmi FieldSearchNothing
    sec
    rts

; @routine C0:1EC7 FieldSearchDown
; WHAT IT DOES: Looks for a treasure on the map tile below the leader.
; HOW: As upwards, one tile only.
; WAITS: no.
; Entry: nothing. Exit: a: the tile's mark; the carry set if it is a treasure's, whose tile is in work
; RAM.
    %at($C01EC7, $C01EC7)
FieldSearchDown:
    sep #$20
    ldx.b leader_object
    lda.w object_map_row,x
    inc a
    xba
    lda.w object_map_column,x
    tax
    stx.b field_scratch_count
    lda.l map_chest_numbers,x
    bmi FieldSearchNothing
    sec
    rts

; @routine C0:1EDE FieldSearchNothing
; WHAT IT DOES: The answer no of the four searches.
; HOW: Clears the carry.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C01EDE, $C01EDE)
FieldSearchNothing:
    clc
    rts

; @routine C0:1EE0 FieldSearchLeft
; WHAT IT DOES: Looks for a treasure on the map tile left of the leader.
; HOW: As upwards, one tile only.
; WAITS: no.
; Entry: nothing. Exit: a: the tile's mark; the carry set if it is a treasure's, whose tile is in work
; RAM.
    %at($C01EE0, $C01EE0)
FieldSearchLeft:
    sep #$20
    ldx.b leader_object
    lda.w object_map_row,x
    xba
    lda.w object_map_column,x
    dec a
    tax
    stx.b field_scratch_count
    lda.l map_chest_numbers,x
    bmi FieldSearchNothing
    sec
    rts

; @routine C0:1EF7 FieldSearchRight
; WHAT IT DOES: Looks for a treasure on the map tile right of the leader.
; HOW: As upwards, one tile only.
; WAITS: no.
; Entry: nothing. Exit: a: the tile's mark; the carry set if it is a treasure's, whose tile is in work
; RAM.
    %at($C01EF7, $C01EF7)
FieldSearchRight:
    sep #$20
    ldx.b leader_object
    lda.w object_map_row,x
    xba
    lda.w object_map_column,x
    inc a
    tax
    stx.b field_scratch_count
    lda.l map_chest_numbers,x
    bmi FieldSearchNothing
    sec
    rts

; @routine C0:1F0E FieldShowOwnText
; WHAT IT DOES: Opens a text window with one of the field's own texts, those about treasure.
; HOW: Sets the window going at its first step, with the leader as the speaker, and says that the text is
; from the field's own list instead of the place's.
; WAITS: no.
; Entry: a: the text's number. Exit: nothing.
    %at($C01F0E, $C01F0E)
FieldShowOwnText:
    sta.b dialogue_text_number
    lda.b leader_object
    sta.b speaker_object
    stz.b dialogue_text_mark
    lda.b #$01
    sta.b dialogue_step
    stz.b dialogue_place_wanted
    lda.b #$20
    tsb.b field_state_switches
    stz.w text_number_form
    rts

; The jump table of FieldFindTalkPartner.
    %at($C01D56, $C01D56)
FieldTalkTest:
    dw lo16(FieldTalkUp)
    dw lo16(FieldTalkDown)
    dw lo16(FieldTalkLeft)
    dw lo16(FieldTalkRight)

; The jump table of FieldSearchChest.
    %at($C01E92, $C01E92)
FieldSearchTile:
    dw lo16(FieldSearchUp)
    dw lo16(FieldSearchDown)
    dw lo16(FieldSearchLeft)
    dw lo16(FieldSearchRight)
