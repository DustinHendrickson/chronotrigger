; The list of a member's techs: finding which are known, writing their names, what they cost, and the
; lines at the bottom that explain them.

; @routine C2:BC22 MenuTechCost
; WHAT IT DOES: Finds what the tech under the cursor costs the member who is looked at.
; HOW: A single tech is looked up directly. Of a dual or triple one each member pays for the own part in
; it: its number stands in a list for each character. In that case the registers are still 16 bits wide, so
; the cost and the byte of the table after it are read and written together. The accessories that save
; magic points count. The other two widths differ in what they hand back.
; WAITS: no.
; Entry: the kind of tech at $0418, the tech at $0F4C, the member's record in the work copy. Exit: the cost
; at $9890; A the cost, X the number of the member's own tech (with 8-bit A and 16-bit X that number alone,
; with 16-bit ones nothing).
    %at($C2BC22, $C2BC2F)
MenuTechCost:
    php
    sep #$20
    lda.w tech_kind
    bne .L1
    tdc
    lda.w tech_chosen
    tax
    bra .L2
.L1:
    rep #$30
    lda.w figure_transfer+7
    and.w #$0F00
    lsr a
    lsr a
    pha
    lda.w tech_chosen
    and.w #$00FF
    adc.b 1,s
    tax
    pla
    lda.w member_part_techs,x
    and.w #$00FF
    tax
.L2:
    lda.l tech_costs,x
    jsr.w MenuTechCheaper
    sta.w menu_work_block
    plp
    rts

; @routine C2:BC59 MenuTechCheaper
; WHAT IT DOES: Lowers a tech's cost for a member who wears one of the two accessories that save magic
; points.
; HOW: One halves the cost, the other quarters it, each half rounded up.
; WAITS: no.
; Entry: A is the cost; the accessory in the work copy of the member's record. Exit: A is what is to be
; paid.
    %at($C2BC59, $C2BC66)
MenuTechCheaper:
    php
    sep #$30
    ldy.w member_copy+42
    cpy.b #$A2
    beq .L1
    cpy.b #$A3
    bne .L2
    lsr a
    adc.b #$00
.L1:
    lsr a
    adc.b #$00
.L2:
    plp
    rts

; @routine C2:BC6F MenuTechListChoose
; WHAT IT DOES: Makes and writes the list of techs for the member and the kind of tech that are chosen.
; HOW: Does nothing while both are the same as last time. The cursor and the list go back to the top.
; WAITS: no.
; Entry: the member at $0419 and $041A, the kind at $0418. Exit: nothing.
    %at($C2BC6F, $C2BC7C)
MenuTechListChoose:
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    asl a
    asl a
    asl a
    asl a
    ora.w tech_kind
    cmp.b place_and_member_before
    sta.b place_and_member_before
    bne .L1
    rts
.L1:
    stz.w tech_list_scroll
    stz.w tech_first_cursor
    php
    rep #$30
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    sep #$20
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    jsr.w MenuTechListMake
    lda.w tech_list_scroll
    sta.b menu_work
    jsr.w MenuTechListWrite
    plp
    rts

; @routine C2:BCAE MenuTechListMake
; WHAT IT DOES: Makes the list of the techs that a member knows, of one kind.
; HOW: Empties the list, finds the groups the member belongs to, then the techs in them.
; WAITS: no.
; Entry: the member's record in the work copy, the kind at $0418. Exit: the techs at $0F00, their number at
; $0F49.
    %at($C2BCAE, $C2BCBB)
MenuTechListMake:
    php
    rep #$30
    lda.w #$FFFF
    sta.w screen_work
    ldx.w #$0F00
    ldy.w #$0F02
    lda.w #$0015
    mvn $7E,$7E
    sep #$30
    jsr.w MenuTechFindGroups
    jsr.w MenuTechFindKnown
    plp
    rts

; @routine C2:BCCD MenuTechFindGroups
; WHAT IT DOES: Finds the groups of techs that a member takes part in.
; HOW: Each group has a byte with a bit for each character. The groups of single, dual and triple techs lie
; one after the other; a small table has the first one and how many there are.
; WAITS: no.
; Entry: the member's record in the work copy, the kind at $0418. Exit: the groups at $9890, $FF after the
; last.
    %at($C2BCCD, $C2BCDA)
MenuTechFindGroups:
    ldx.w member_copy
    lda.l bit_masks_high_first,x
    sta.b menu_work
    lda.w tech_kind
    asl a
    tax
    lda.l tech_kind_groups+1,x
    sta.b menu_work+1
    lda.l tech_kind_groups,x
    tax
    ldy.b #$00
.L1:
    lda.l tech_group_members,x
    and.b menu_work
    beq .L2
    txa
    sta.w menu_work_block,y
    iny
.L2:
    inx
    dec.b menu_work+1
    bne .L1
    lda.b #$FF
    sta.w menu_work_block,y
    rts

; @routine C2:BD00 MenuTechFindKnown
; WHAT IT DOES: Finds the techs that are known in the groups a member takes part in.
; HOW: Each group has a byte, from the top bit down, that says which of its techs are known. A table has
; each group's first tech; the next one's ends it.
; WAITS: no.
; Entry: the groups at $9890, $FF after the last. Exit: the techs at $0F00 with $FF after the last, their
; groups at $0F30, their number at $0F49.
    %at($C2BD00, $C2BD0D)
MenuTechFindKnown:
    stz.b menu_work
    ldy.b #$00
.L1:
    ldx.b menu_work
    lda.w menu_work_block,x
    bmi .L4
    tax
    lda.w techs_shown,x
    sta.b menu_work+1
    lda.l tech_group_first+1,x
    sta.b menu_work+2
    lda.l tech_group_first,x
    sta.b menu_work+3
.L2:
    asl.b menu_work+1
    bcc .L3
    lda.b menu_work+3
    sta.w screen_work,y
    txa
    sta.w tech_list_groups,y
    iny
.L3:
    inc.b menu_work+3
    lda.b menu_work+3
    cmp.b menu_work+2
    bcc .L2
    inc.b menu_work
    bra .L1
.L4:
    sty.w techs_listed
    lda.b #$FF
    sta.w screen_work,y
    rts

; @routine C2:BD6B MenuTechListWrite
; WHAT IT DOES: Writes the eight techs of the list that are shown.
; HOW: One row after the other, two lines apart.
; WAITS: no.
; Entry: the first one's place in the list at $00. Exit: nothing.
    %at($C2BD6B, $C2BD78)
MenuTechListWrite:
    php
    rep #$30
    lda.w #$3024
    sta.b tile_map_place
    lda.w #$0008
    sta.b menu_work+2
.L1:
    sep #$30
    ldy.b menu_work
    lda.w screen_work,y
    sta.w tech_chosen
    rep #$30
    ldx.b tile_map_place
    jsr.w MenuTechWriteRow
    inc.b menu_work
    lda.b tile_map_place
    clc
    adc.w #$0080
    sta.b tile_map_place
    dec.b menu_work+2
    bne .L1
    plp
    rts

; @routine C2:BD99 MenuTechWriteRow
; WHAT IT DOES: Writes one row of the tech list: the name, or blanks. The Japanese version writes what it
; costs behind it.
; HOW: Blanks come from a text of eleven of them.
; WAITS: no.
; Entry: X is the place in the map, also at $61; the tech at $0F4C. Exit: nothing.
    %at($C2BD99, $C2BDA6)
MenuTechWriteRow:
    php
    sep #$20
    lda.w tech_chosen
    bmi .L1
    jsr.w MenuTechWriteName
if !JP
    inx
    inx
    lda.b menu_work+4
    sta.b letter_attributes
    phx
    jsr.w MenuTechCost
    plx
    ldy.w #$9890
    lda.b #$7E
    xba
    lda.b #$11
    jsr.w MenuNumberWrite
    lda.b #$FC
    trb.b letter_attributes
endif
    plp
    rts
.L1:
    ldy.w #$9B76
    lda.b #$7E
    xba
    lda.b #$0B
    plp
    jmp.w MenuTextWrite

; @routine C2:BDB2 MenuTechWriteName
; WHAT IT DOES: Writes a tech's name in the colours that say whether it can be used here.
; HOW: One set of colours for the techs that are marked in the table of techs, one for those that can be
; used in the menu, unless the member is not one of the active ones, and plain for the rest. The names have
; a fixed length.
; WAITS: no.
; Entry: A is the tech; the place in the map at $61. Exit: X is the place behind the name.
    %at($C2BDB2, $C2BDD9)
MenuTechWriteName:
    php
    sep #$30
    sta.l WRMPYA
    tay
if !JP == 0
    lda.b #$0B
else
    lda.b #$08
endif
    sta.l WRMPYB
    ldx.b #$0C
    lda.w item_or_tech_flags,y
    bit.b #$40
    bne .L1
    ldx.b #$00
    bit.b #$80
    beq .L1
    bit.b member_is_waiting
    bmi .L1
    ldx.b #$08
.L1:
    stx.b letter_attributes
if !JP
    stx.b menu_work+4
endif
    rep #$31
    lda.w #ver($15C4,$13E0)
    adc.l RDMPYL
    tay
    ldx.b tile_map_place
    lda.w #ver($CC0B,$CC08)
    jsr.w MenuTextWrite
    plp
    rts

; @routine C2:BDEB MenuTechShowMark
; WHAT IT DOES: Draws one more small window when the single tech under the cursor is marked in the table of
; techs.
; HOW: The mark is bit 6 of the tech's byte.
; WAITS: no.
; Entry: the kind at $0418, the tech at $0F4C. Exit: nothing.
    %at($C2BDEB, $C2BE14)
MenuTechShowMark:
    lda.w tech_kind
    bne .L1
    tdc
    lda.w tech_chosen
    tax
    bit.w item_or_tech_flags,x
    bvc .L1
    ldx.w #ver($C026,$BE4A)
    jsr.w MenuCommandsRun
.L1:
    rts

; @routine C2:BE01 MenuTechExplain
; WHAT IT DOES: Shows what the tech under the cursor does, when the cursor has come to another one. The
; Japanese version also names the techs a dual or triple one is made of.
; HOW: The text is written by a task. The Japanese version goes through a table by the kind of tech.
; WAITS: no.
; Entry: the tech at $0F4C, the kind at $0418. Exit: nothing.
    %at($C2BE01, $C2BE2A)
MenuTechExplain:
    php
if !JP
    rep #$20
    lda.w #$FFFF
    sta.w menu_work_block
    ldx.w #$9890
    ldy.w #$9892
    lda.w #$0017
    mvn $7E,$7E
endif
    sep #$20
    lda.w tech_chosen
    bit.w help_text_part
    bmi .L1
    cmp.w help_text_shown
    beq .L2
.L1:
    jsr.w MenuTechNameEffect
if !JP
    lda.b #$20
    sta.b letter_attributes
    tdc
    sta.b menu_work+1
    lda.w tech_kind
    asl a
    tax
    ldy.w #$9890
    jsr.w (MenuTechPartLineTable,x)
endif
.L2:
    plp
if !JP == 0
    rts
else
    rts
endif

if !JP
; @routine_jp C2:BE6B MenuTechPartsNone
; WHAT IT DOES: Nothing: a single tech is not made of others.
; HOW: The first entry of the table by the kind of tech.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BE6B, $C2BE6B)
MenuTechPartsNone:
    rts
endif

if !JP
; @routine_jp C2:BE6C MenuTechPartsOfTwo
; WHAT IT DOES: Writes the names of the two techs a dual tech is made of, with a sign between them.
; HOW: The line is put together at $9890, then drawn.
; WAITS: no.
; Entry: Y is where the line is put together; the members' own techs at $0F6F. Exit: nothing.
    %at($C2BE6C, $C2BE6C)
MenuTechPartsOfTwo:
    ldx.b menu_zero
    jsr.w MenuTechPartName
    lda.b #$FF
    sta.w menu_work_block+8
    sta.w menu_work_block+10
    lda.b #$33
    sta.w menu_work_block+9
    ldy.w #$989B
    ldx.w #$0001
    jsr.w MenuTechPartName
    stz.w menu_work_block+19
    rep #$20
    ldx.w #$540C
    ldy.w #$9890
    lda.w #$7E00
    jsr.w MenuTextWrite
    rts
endif

if !JP
; @routine_jp C2:BE99 MenuTechPartsOfThree
; WHAT IT DOES: Writes the names of the three techs a triple tech is made of, with signs between them.
; HOW: The line is put together at $9890, then drawn.
; WAITS: no.
; Entry: Y is where the line is put together; the members' own techs at $0F6F. Exit: nothing.
    %at($C2BE99, $C2BE99)
MenuTechPartsOfThree:
    ldx.b menu_zero
    jsr.w MenuTechPartName
    ldy.w #$9898
    ldx.w #$0001
    jsr.w MenuTechPartWithSign
    ldy.w #$98A1
    ldx.w #$0002
    jsr.w MenuTechPartWithSign
    stz.w menu_work_block+26
    rep #$20
    ldx.w #$5406
    ldy.w #$9890
    lda.w #$7E00
    jsr.w MenuTextWrite
    rts
endif

if !JP
; @routine_jp C2:BEC2 MenuTechPartWithSign
; WHAT IT DOES: Puts the sign between two techs into the line, and the next name after it.
; HOW: Goes on into the name.
; WAITS: no.
; Entry: X says which of the members' techs, Y where it goes. Exit: nothing.
    %at($C2BEC2, $C2BEC2)
MenuTechPartWithSign:
    lda.b #$33
    sta.w menu_work,y
    iny
endif

if !JP
; @routine_jp C2:BEC8 MenuTechPartName
; WHAT IT DOES: Puts a tech's name into the line, in the middle of its eight places.
; HOW: Counts the blanks at the name's end and starts half as many places further on. All eight letters are
; copied, so a name moved this way writes past its places, and what comes next goes over that.
; WAITS: no.
; Entry: X says which of the members' techs, Y where it goes. Exit: nothing.
    %at($C2BEC8, $C2BEC8)
MenuTechPartName:
    lda.w tech_partner_techs,x
    sta.l WRMPYA
    lda.b #$08
    sta.l WRMPYB
    nop
    rep #$21
    stz.b menu_work+6
    lda.l RDMPYL
    adc.w #$13E0
    sta.b menu_work+2
    tax
    sep #$20
.J1:
    lda.l tech_name_last_letter,x
    cmp.b #$FF
    bne .J2
    dex
    inc.b menu_work+6
    bra .J1
.J2:
    lsr.b menu_work+6
    rep #$21
    tya
    adc.b menu_work+6
    tay
    ldx.b menu_work+2
    lda.w #$0007
    mvn $7E,$CC
    sep #$20
    inc.b menu_work
    rts
endif

; @routine C2:BE16 MenuTechNameKind
; WHAT IT DOES: Shows in the bottom line which kind of tech the list is for: single, dual or triple.
; HOW: The three texts follow those that explain the techs.
; WAITS: no.
; Entry: the kind at $0418. Exit: nothing.
    %at($C2BE16, $C2BF08)
MenuTechNameKind:
    php
    sep #$20
    rep #$10
    lda.b #$6D
    sta.w line_table_marks
    ldx.w #$5356
    stx.w help_line
    lda.b #$0A
    sta.w help_speed
    lda.w tech_kind
    clc
    adc.b #$76
    bra MenuTechStartText

; @routine C2:BE33 MenuTechNameEffect
; WHAT IT DOES: Shows what the tech under the cursor does.
; HOW: The text has the tech's own number.
; WAITS: no.
; Entry: the tech at $0F4C. Exit: nothing.
    %at($C2BE33, $C2BF25)
MenuTechNameEffect:
    php
    sep #$20
    ldx.w #ver($5344,$5346)
    stx.w help_line
    lda.b #$01
    sta.w help_speed
    lda.w tech_chosen

; @routine C2:BE44 MenuTechStartText
; WHAT IT DOES: Starts the task that writes one of the texts about techs, unless it stands there already.
; HOW: The texts' table, the place in video memory and the size of the text are set for the task.
; WAITS: no.
; Entry: A is the text's number. Exit: nothing.
    %at($C2BE44, $C2BF36)
MenuTechStartText:
    bit.w help_text_part
    bmi .L1
    cmp.w help_text_shown
    beq .L2
.L1:
    sta.w help_text_shown
    sta.w text_number
    stz.w help_text_part
    ldx.w #$6AA0
    stx.w help_line_target
    ldx.w #$0F75
    stx.w tech_text_unread
    ldx.w #ver($3A09,$3800)
    stx.w text_list_pointer
    lda.b #$CC
    sta.w text_list_bank
    ldx.w #ver($0080,$0100)
    stx.w help_line_bytes
    jsr.w MenuHelpStart
.L2:
    plp
    rts

; The jump table of MenuTechExplain.
if !JP
    %at($C2BE65, $C2BE65)
MenuTechPartLineTable:
    dw lo16(MenuTechPartsNone)
    dw lo16(MenuTechPartsOfTwo)
    dw lo16(MenuTechPartsOfThree)
endif
