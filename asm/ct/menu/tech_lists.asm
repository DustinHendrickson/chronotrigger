; Which techniques the party knows and can use: the lists behind the technique screen.

; @routine FF:F813 MenuTechListsMake
; WHAT IT DOES: Makes the lists of the technique screen: what each character knows and will learn next, which
; techniques of his a double or triple one needs, and which can be used from the menu.
; HOW: The number of characters shown is one or the other of two counts, by how far the story has gone and a
; bit of its flags. The bytes of known techniques are copied for the single characters and for those groups
; who are all there. The next technique is marked; for a character whose magic nobody has woken a table gives
; how many he can learn before. Then follow the needs of the pairs and triples, 64 bytes a character.
; WAITS: no.
; Entry: nothing. Exit: the lists are in work RAM.
    %at($FFF813, $FFF047)
MenuTechListsMake:
    php
    sep #$30
    ldx.b party_count
    lda.l story_progress
    cmp.b #$49
    bcc .L1
    lda.l story_marks
    bit.b #$01
    bne .L1
    ldx.b members_count
.L1:
    stx.b members_shown_count
    stz.b tech_member_shown
    lda.b #$80
    tsb.w item_or_tech_flags+9
    tsb.w item_or_tech_flags+12
    tsb.w item_or_tech_flags+15
    tsb.w item_or_tech_flags+26
    tsb.w item_or_tech_flags+29
    tsb.w item_or_tech_flags+33
    tsb.w item_or_tech_flags+36
    tsb.w item_or_tech_flags+39
    tsb.w item_or_tech_flags+41
    jsl MenuTriplesKnown
    lda.b #$FE
    sta.b menu_work
    ldy.b #$08
.L2:
    ldx.w party_members,y
    bmi .L3
    lda.l bit_masks_high_first,x
    trb.b menu_work
.L3:
    dey
    bpl .L2
    ldx.b #$24
.L4:
    lda.l tech_group_members,x
    and.b menu_work
    bne .L5
    lda.w techs_known,x
    sta.w techs_shown,x
.L5:
    dex
    bpl .L4
    lda.l story_progress+480
    sta.b menu_work+2
    ldy.b #$00
.L6:
    lda.b #$08
    sta.b menu_work
    lda.w techs_shown,y
.L7:
    lsr a
    bcs .L8
    dec.b menu_work
    bne .L7
.L8:
    lsr.b menu_work+2
    bcs .L9
    tyx
    lda.b menu_work
    cmp.l untaught_tech_limits,x
    bcs .L10
.L9:
    ldx.b menu_work
    lda.l bit_masks_high_first,x
    beq .L10
    ora.w techs_shown,y
    sta.w techs_shown,y
    tya
    asl a
    asl a
    asl a
    adc.b menu_work
    tax
    lda.w item_or_tech_flags+1,x
    and.b #$1E
    ora.b #$40
    sta.w item_or_tech_flags+1,x
.L10:
    iny
    cpy.b #$07
    bcc .L6
    rep #$30
    stz.b menu_work+6
    lda.w #$1640
    sta.b menu_work_pointer
    lda.w #$007E
    sta.b screen_steps_bank
.L11:
    rep #$30
    lda.b menu_work+6
    asl a
    adc.b menu_work+6
    tax
    asl a
    sta.b menu_work+8
    lda.l pair_members,x
    and.w #$FF00
    lsr a
    lsr a
    sta.b menu_work
    lda.l pair_members+1,x
    and.w #$FF00
    lsr a
    lsr a
    sta.b menu_work+2
    sep #$20
    ldx.b menu_work+8
    lda.b #$03
    sta.b menu_work+4
.L12:
    ldy.b menu_work
    lda.l pair_tech_needs,x
    sta.b [menu_work_pointer],y
    inx
    ldy.b menu_work+2
    lda.l pair_tech_needs,x
    sta.b [menu_work_pointer],y
    inc.b menu_work_pointer
    inx
    dec.b menu_work+4
    bne .L12
    inc.b menu_work+6
    lda.b menu_work+6
    cmp.b #$0F
    bcc .L11
    stz.b menu_work+4
    stz.b menu_work+6
.L13:
    ldx.b menu_work+6
    lda.l tech_group_members+22,x
    sta.b menu_work
    stz.b menu_work+2
    stz.b menu_work+3
    dec.b menu_work+3
.L14:
    inc.b menu_work+3
    asl.b menu_work
    bcs .L15
    lda.b menu_work
    bne .L14
    inc.b menu_work+6
    inc.b menu_work_pointer
    lda.b menu_work+6
    cmp.b #$0F
    bcc .L13
    plp
    rtl
.L15:
    rep #$20
    lda.b menu_work+2
    lsr a
    lsr a
    tay
    ldx.b menu_work+4
    sep #$20
    lda.l triple_tech_needs,x
    sta.b [menu_work_pointer],y
    inc.b menu_work+4
    bra .L14

; @routine FF:F958 MenuTriplesKnown
; WHAT IT DOES: Finds out which of the last five triple techniques the party can use.
; HOW: All three characters must be there and each must know the technique it needs from him. A table has
; the three techniques' numbers; number less one over 8 is the character, the rest the technique's bit.
; WAITS: no.
; Entry: nothing. Exit: five bytes, 1 for each that can be used.
    %at($FFF958, $FFF18C)
MenuTriplesKnown:
    phd
    php
    sep #$30
    pea.w $0400
    pld
    lda.b #$FE
    sta.b absent_members
    ldy.b #$08
.L1:
    ldx.w party_members,y
    bmi .L2
    lda.l bit_masks_high_first,x
    trb.b absent_members
.L2:
    dey
    bpl .L1
    stz.b triple_tested
.L3:
    ldx.b triple_tested
    stz.b triples_usable,x
    lda.l tech_group_members+32,x
    and.b absent_members
    bne .L5
    lda.b triple_tested
    asl a
    adc.b triple_tested
    tax
    lda.b #$03
    sta.b triple_members_left
.L4:
    lda.l triple_tech_needs+30,x
    dec a
    sta.b triple_need
    lsr a
    lsr a
    lsr a
    tay
    lda.b triple_need
    and.b #$07
    phx
    tax
    lda.l bit_masks_high_first,x
    plx
    and.w techs_known,y
    beq .L5
    inx
    dec.b triple_members_left
    bne .L4
    ldx.b triple_tested
    inc.b triples_usable,x
.L5:
    inc.b triple_tested
    lda.b triple_tested
    cmp.b #$05
    bcc .L3
    plp
    pld
    rtl
