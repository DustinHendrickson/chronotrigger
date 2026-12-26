; Event commands that ask who is in the party, change who is, and give somebody a piece of equipment.

; @routine C0:388D EventIfAvailable
; WHAT IT DOES: Event command $CF: goes on if a character can be chosen for the party, and jumps ahead if
; not.
; HOW: The menu bank looks through its list.
; WAITS: no.
; Entry: y = the command. Exit: x = where the script goes on, y's low byte as the service leaves it, carry
; set.
    %at($C0388D, $C0388D)
EventIfAvailable:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    lda.b #$03
    jsl MenuFieldHelperEntry
    cmp.b #$00
    bne .L1
    ldx.b script_position_kept
    inx
    sec
    rts
.L1:
    ldx.b script_position_kept
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:38BE EventMakeAvailable
; WHAT IT DOES: Event command $D0: from now on a character can be chosen for the party.
; HOW: A service of the menu bank.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
    %at($C038BE, $C038BE)
EventMakeAvailable:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    lda.b #$04
    jsl MenuFieldHelperEntry
    ldx.b script_position_kept
    rts

; @routine C0:38D3 EventMakeUnavailable
; WHAT IT DOES: Event command $D1: from now on a character cannot be chosen for the party.
; HOW: A service of the menu bank, which marks the character wherever it is in the list.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
    %at($C038D3, $C038D3)
EventMakeUnavailable:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    lda.b #$05
    jsl MenuFieldHelperEntry
    ldx.b script_position_kept
    rts

; @routine C0:38E8 EventIfInParty
; WHAT IT DOES: Event command $D2: goes on if a character is one of the three now in the party, and jumps
; ahead if not.
; HOW: The menu bank looks through its list.
; WAITS: no.
; Entry: y = the command. Exit: x = where the script goes on, y's low byte as the service leaves it, carry
; set.
    %at($C038E8, $C038E8)
EventIfInParty:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    lda.b #$00
    jsl MenuFieldHelperEntry
    cmp.b #$00
    bne .L1
    ldx.b script_position_kept
    inx
    sec
    rts
.L1:
    ldx.b script_position_kept
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:3919 EventJoinParty
; WHAT IT DOES: Event command $D3: a character joins the party.
; HOW: The menu bank puts the character into the list; then the character's object, if this place has one,
; gets the second place, or the third if the second is taken. A flag asks for the followers to be set up
; anew.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
    %at($C03919, $C03919)
EventJoinParty:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    sta.b field_scratch_word
    stz.b field_scratch_word+1
    lda.b #$01
    jsl MenuFieldHelperEntry
    lda.b #$01
    sta.b party_placed_flag
    ldx.b field_scratch_word
    tdc
    xba
    lda.b character_objects,x
    bmi .L2
    sta.b field_scratch_count
    lda.b second_member_object
    bpl .L1
    lda.b field_scratch_count
    sta.b second_member_object
    bra .L2
.L1:
    lda.b field_scratch_count
    sta.b third_member_object
.L2:
    ldx.b script_position_kept
    rts

; @routine C0:394E EventLeaveParty
; WHAT IT DOES: Event command $D4: a character leaves the party, and those behind move up.
; HOW: Looks for the character's object in the three places. The object becomes that of somebody not with
; the party, the followers' objects and palettes move up one place, and last the menu bank changes its
; list, whether an object was found or not. If the second place is empty the third moves up into it in any
; case.
; WAITS: no.
; Entry: y = the command, carry goes on. Exit: x = the next command, y's low byte as the service leaves it,
; carry as the last compare left it, or as it came in.
    %at($C0394E, $C0394E)
EventLeaveParty:
    tyx
    inx
    lda.l script_data,x
    inx
    stx.b script_position_kept
    sta.b field_scratch_word
    tdc
    xba
    lda.b leader_object
    bmi .L2
    tax
    lda.w object_kind,x
    cmp.b field_scratch_word
    bne .L2
    lda.b #$03
    sta.w object_type,x
    lda.b second_member_object
    bmi .L1
    tax
    lda.b #$00
    sta.w object_type,x
    lda.b third_member_object
    bmi .L1
    tax
    lda.b #$01
    sta.w object_type,x
.L1:
    lda.b second_member_object
    sta.b leader_object
    lda.b third_member_object
    sta.b second_member_object
    lda.b #$80
    sta.b third_member_object
    jsr.w FieldMoveUpSecondPalette
    jsr.w FieldMoveUpThirdPalette
    bra .L5
.L2:
    tdc
    xba
    lda.b second_member_object
    bmi .L3
    tax
    lda.w object_kind,x
    cmp.b field_scratch_word
    bne .L4
    lda.b #$03
    sta.w object_type,x
    lda.b third_member_object
    bmi .L3
    tax
    lda.b #$01
    sta.w object_type,x
.L3:
    lda.b third_member_object
    sta.b second_member_object
    lda.b #$80
    sta.b third_member_object
    jsr.w FieldMoveUpThirdPalette
    bra .L5
.L4:
    lda.b third_member_object
    bmi .L5
    tax
    lda.w object_kind,x
    cmp.b field_scratch_word
    bne .L5
    lda.b #$03
    sta.w object_type,x
    lda.b #$80
    tsb.b third_member_object
.L5:
    tdc
    xba
    lda.b field_scratch_word
    tay
    lda.b #$02
    jsl MenuFieldHelperEntry
    ldx.b script_position_kept
    rts

; @routine C0:39E1 FieldMoveUpSecondPalette
; WHAT IT DOES: The colours of the party's second member become those of the leader.
; HOW: Copies a palette of 16 colours down by one, in the colours as they are meant to be.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C039E1, $C039E1)
FieldMoveUpSecondPalette:
    phb
    ldx.w #$21C0
    ldy.w #$21A0
    rep #$20
    lda.w #$001F
    mvn $7E,$7E
    sep #$20
    plb
    rts

; @routine C0:39F4 FieldMoveUpThirdPalette
; WHAT IT DOES: The colours of the party's third member become those of the second.
; HOW: Copies a palette of 16 colours down by one, in the colours as they are meant to be.
; WAITS: no.
; Entry: nothing. Exit: x = the low byte of the address after the last byte copied, which is 0.
    %at($C039F4, $C039F4)
FieldMoveUpThirdPalette:
    phb
    ldx.w #$21E0
    ldy.w #$21C0
    rep #$20
    lda.w #$001F
    mvn $7E,$7E
    sep #$20
    plb
    rts

; @routine C0:3A07 EventDropFromParty
; WHAT IT DOES: Event command $D6: a character is taken out of the party on the field, and nobody moves up.
; HOW: Empties the character's place, both in the field's list of objects and in the list of who is in the
; party.
; WAITS: no.
; Entry: y = the command, carry goes on. Exit: x = the next command, carry as the last compare left it, or
; as it came in.
    %at($C03A07, $C03A07)
EventDropFromParty:
    tyx
    inx
    lda.l script_data,x
    inx
    stx.b script_position_kept
    sta.b field_scratch_word
    tdc
    xba
    lda.b leader_object
    bmi .L1
    tax
    lda.w object_kind,x
    cmp.b field_scratch_word
    bne .L1
    lda.b #$03
    sta.w object_type,x
    lda.b #$80
    sta.b leader_object
    sta.l party_members
    bra .L3
.L1:
    tdc
    xba
    lda.b second_member_object
    bmi .L2
    tax
    lda.w object_kind,x
    cmp.b field_scratch_word
    bne .L2
    lda.b #$03
    sta.w object_type,x
    lda.b #$80
    sta.b second_member_object
    sta.l party_members+1
    bra .L3
.L2:
    lda.b third_member_object
    bmi .L3
    tax
    lda.w object_kind,x
    cmp.b field_scratch_word
    bne .L3
    lda.b #$03
    sta.w object_type,x
    lda.b #$80
    sta.b third_member_object
    sta.l party_members+2
.L3:
    ldx.b script_position_kept
    rts

; @routine C0:3A68 EventEquip
; WHAT IT DOES: Event command $D5: gives a character a piece of equipment to wear.
; HOW: A service of the menu bank gets the character and the item.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it.
    %at($C03A68, $C03A68)
EventEquip:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    tay
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tax
    lda.b #$0A
    jsl MenuFieldHelperEntry
    ldx.b script_position_kept
    rts
