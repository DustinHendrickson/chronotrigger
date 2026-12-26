; The tech window of the battle menu: building its text, its headings, and finding out which of the
; three visible lines can be used.

; @routine C1:0A88 BattleGfxBuildTechList
; WHAT IT DOES: Writes lines of the active member's tech list into a buffer, ready to be shown.
; HOW: Each member has a part of the list of tech numbers. In the US version four lines are built
; from the one at the top on, 128 bytes each. The Japanese version has two techs a line and
; builds the list in three calls, each with a first line, a last line and a place from tables.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte of A: that of the next line's place in the US
; version, 0 in the Japanese.
    %at($C10A88, $C10A6C)
BattleGfxBuildTechList:
    lda.w active_menu_member
    tax
    lda.l tech_list_starts,x
    sta.b byte_product
if !JP == 0
    lda.w tech_list_tops,x
    sta.b gfx_work_5
else
    lda.w tech_list_part
    tax
    lda.l tech_part_first_rows,x
endif
    sta.b gfx_work_4
if !JP == 0
    lda.b #$02
else
    lda.l tech_part_end_rows,x
endif
    sta.b gfx_work_4+1
    stz.b gfx_work_5+1
if !JP
    lda.l tech_part_first_techs,x
    sta.b gfx_work_5
endif
    clc
if !JP == 0
    lda.b gfx_work_5
endif
    adc.b byte_product
    sta.b gfx_work_1
    stz.b gfx_work_1+1
if !JP == 0
    tdc
else
    lda.w tech_list_part
    asl a
    tax
    lda.l tech_part_cells,x
endif
    sta.b gfx_work_2
if !JP
    lda.l tech_part_cells+1,x
endif
    sta.b gfx_work_2+1
.L1:
    jsr.w BattleGfxBuildTechLine
    inc.b gfx_work_1
    rep #$21
    lda.b gfx_work_2
    adc.w #ver($0080,$0014)
    sta.b gfx_work_2
    tdc
    sep #$20
    jsr.w BattleGfxBuildTechLine
if !JP == 0
    rep #$21
    lda.b gfx_work_2
    adc.w #$0080
else
    lda.b gfx_work_4
    rep #$20
    inc a
    jsr.w BattleGfxTimes128
endif
    sta.b gfx_work_2
if !JP
    tdc
endif
    sep #$20
    inc.b gfx_work_1
if !JP == 0
    dec.b gfx_work_4+1
    bne .L1
    rts
else
    inc.b gfx_work_4
    lda.b gfx_work_4
    cmp.b gfx_work_4+1
    bne .L1
    rts
endif

if !JP == 0
; @routine C1:0AD3 BattleGfxMarkTechLines
; WHAT IT DOES: Notes which lines of the active member's tech list the hand can stop at.
; HOW: A line that holds a tech's number gets a 1; headings, empty lines and techs that are not
; learned get a 0. The Japanese version does this while it builds the list.
; WAITS: no.
; Entry: nothing. Exit: 0, and the carry: whether the last line was one to pass over.
    %at($C10AD3, $C10AD3)
BattleGfxMarkTechLines:
    tdc
    tay
    lda.b #$14
    sta.b gfx_work_1
    lda.w active_menu_member
    tax
    lda.l tech_list_starts,x
    tax
.L1:
    lda.w tech_lists,x
    cmp.b #$FF
    beq .L2
    cmp.b #$FE
    beq .L2
    cmp.b #$FD
    beq .L2
    cmp.b #$FC
    beq .L2
    cmp.b #$FB
    beq .L2
    lda.b #$01
    sta.w tech_line_marks,y
    bra .L3
.L2:
    tdc
    sta.w tech_line_marks,y
.L3:
    iny
    inx
    dec.b gfx_work_1
    bne .L1
    rts
endif

; @routine C1:0B0B BattleGfxBuildTechLine
; WHAT IT DOES: Builds one line of the tech list: a tech's name, a heading, or blanks.
; HOW: The number in the list tells which: a tech's name is copied from the table of names (11
; letters; 8 in the Japanese version) and split into letters and marks. The headings are "Double
; Tech" and "Triple Tech". For $FE or $FF, and for a tech not learned, the line stays blank. The
; letters go to one row of the buffer and the marks to the one above. In the Japanese version it
; also counts up the mark that says the hand can stop here.
; WAITS: no.
; Entry: the place in the list, in the buffer and the line's number have places of their own.
; Exit: 0.
    %at($C10B0B, $C10AD2)
BattleGfxBuildTechLine:
    rep #$20
    ldx.w #$001E
    lda.w #$FFFF
.L1:
    sta.w text_letters,x
    dex
    dex
    bpl .L1
    tdc
    sep #$20
    ldx.b gfx_work_1
    lda.w tech_lists,x
    cmp.b #$FF
    beq .L6
    cmp.b #$FE
    beq .L6
    cmp.b #$FD
    beq .L3
    cmp.b #$FC
    beq .L2
    cmp.b #$FB
    bne .L7
    ldx.b gfx_work_5
if !JP
    inc.w tech_line_marks,x
endif
    bra .L8
.L2:
    ldx.w #$0000
    bra .L4
.L3:
    ldx.w #ver($0012,$0010)
.L4:
    tdc
    tay
.L5:
    lda.l tech_headings,x
    sta.w text_letters,y
    inx
    iny
    cpy.w #ver($0012,$0008)
    bne .L5
if !JP
    tdc
    tay
.J1:
    lda.l tech_headings,x
    sta.w text_marks,y
    inx
    iny
    cpy.w #$0008
    bne .J1
endif
.L6:
    ldx.b gfx_work_5
if !JP == 0
    jmp.w BattleGfxBuildTechHeading
else
    stz.w tech_line_marks,x
    bra .L8
endif
.L7:
    ldx.b gfx_work_5
if !JP
    inc.w tech_line_marks,x
endif
    rep #$20
if !JP == 0
    sta.b gfx_work_11
endif
    asl a
    asl a
if !JP == 0
    sta.b gfx_work_7
endif
    asl a
if !JP == 0
    clc
    adc.b gfx_work_7
    sec
    sbc.b gfx_work_11
    clc
    adc.w #$15C4
else
    adc.w #$13E0
endif
    tax
    ldy.w #$94A0
    lda.w #ver($000A,$0007)
    mvn $7E,$CC
    tdc
    sep #$20
    sta.w gfx_scratch_00,y
    jsr.w BattleGfxSplitMarks
.L8:
    inc.b gfx_work_5
if !JP == 0
    jsr.w BattleGfxBlankTechLeft
endif
    tdc
    tay
    ldx.b gfx_work_2
.L9:
    lda.w text_letters,y
if !JP == 0
    sta.w list_window_map+76,x
else
    sta.w list_window_map+70,x
endif
    inx
    lda.b #$2D
if !JP == 0
    sta.w list_window_map+76,x
else
    sta.w list_window_map+70,x
endif
    inx
    iny
    cpy.w #ver($000B,$0008)
    bne .L9
    tdc
    tay
    ldx.b gfx_work_2
.L10:
    lda.w text_marks,y
if !JP == 0
    sta.w list_window_map+12,x
else
    sta.w list_window_map+6,x
endif
    inx
    lda.b #$2D
if !JP == 0
    sta.w list_window_map+12,x
else
    sta.w list_window_map+6,x
endif
    inx
if !JP == 0
    iny
    cpy.w #$000B
    bne .L10
    jmp.w BattleGfxBlankTechRight
else
    iny
    cpy.w #$0008
    bne .L10
    rts
endif

if !JP == 0
; @routine C1:0BB5 BattleGfxTechNothing
; WHAT IT DOES: Nothing. No code is known to come here.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10BB5, $C10BB5)
BattleGfxTechNothing:
    rts
endif

if !JP == 0
; @routine C1:0BB6 BattleGfxBuildTechHeading
; WHAT IT DOES: Puts a heading, or a whole blank line, into the buffer of the tech list.
; HOW: Blanks at the left first, then 18 letters over the line's whole width.
; WAITS: no.
; Entry: the letters, the place in the buffer and the line's number have places of their own.
; Exit: nothing.
    %at($C10BB6, $C10BB6)
BattleGfxBuildTechHeading:
    inc.b gfx_work_5
    jsr.w BattleGfxBlankTechLeft
    tdc
    tay
    ldx.b gfx_work_2
.L1:
    lda.w text_letters,y
    sta.w list_window_map+70,x
    inx
    lda.b #$2D
    sta.w list_window_map+70,x
    inx
    iny
    cpy.w #$0012
    bne .L1
    rts
endif

if !JP == 0
; @routine C1:0BD3 BattleGfxBlankTechLeft
; WHAT IT DOES: Puts three blanks at the left of both rows of a tech line.
; HOW: The letters' row first, then the marks'.
; WAITS: no.
; Entry: the place in the buffer has a place of its own. Exit: nothing.
    %at($C10BD3, $C10BD3)
BattleGfxBlankTechLeft:
    tdc
    tay
    ldx.b gfx_work_2
.L1:
    lda.b #$FF
    sta.w list_window_map+70,x
    inx
    lda.b #$2D
    sta.w list_window_map+70,x
    inx
    iny
    cpy.w #$0003
    bne .L1
    tdc
    tay
    ldx.b gfx_work_2
.L2:
    lda.b #$FF
    sta.w list_window_map+6,x
    inx
    lda.b #$2D
    sta.w list_window_map+6,x
    inx
    iny
    cpy.w #$0003
    bne .L2
    rts
endif

if !JP == 0
; @routine C1:0C00 BattleGfxBlankTechRight
; WHAT IT DOES: Puts four blanks at the right of both rows of a tech line.
; HOW: The letters' row first, then the marks'.
; WAITS: no.
; Entry: the place in the buffer has a place of its own. Exit: nothing.
    %at($C10C00, $C10C00)
BattleGfxBlankTechRight:
    tdc
    tay
    ldx.b gfx_work_2
.L1:
    lda.b #$FF
    sta.w list_window_map+98,x
    inx
    lda.b #$2D
    sta.w list_window_map+98,x
    inx
    iny
    cpy.w #$0004
    bne .L1
    tdc
    tay
    ldx.b gfx_work_2
.L2:
    lda.b #$FF
    sta.w list_window_map+34,x
    inx
    lda.b #$2D
    sta.w list_window_map+34,x
    inx
    iny
    cpy.w #$0004
    bne .L2
    rts
endif

; @routine C1:0EBA BattleGfxClearTechHand
; WHAT IT DOES: Takes the pointing hand off all lines of the tech window.
; HOW: Two blanks in each of six rows; in the Japanese version, with two techs a line, for the
; right half too.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C10EBA, $C10E1D)
BattleGfxClearTechHand:
    lda.b #$FF
    sta.w shown_list_map+2
    sta.w shown_list_map+4
    sta.w shown_list_map+66
    sta.w shown_list_map+68
    sta.w shown_list_map+130
    sta.w shown_list_map+132
    sta.w shown_list_map+194
    sta.w shown_list_map+196
    sta.w shown_list_map+258
if !JP
    sta.w shown_list_map_right_jp
    sta.w shown_list_map+322
    sta.w shown_list_map+324
    sta.w shown_list_map+22
    sta.w shown_list_map+24
    sta.w shown_list_map+86
    sta.w shown_list_map+88
    sta.w shown_list_map+150
    sta.w shown_list_map+152
    sta.w shown_list_map+214
    sta.w shown_list_map+216
    sta.w shown_list_map_right_jp+18
else
    sta.w shown_list_map+260
endif
if !JP
    sta.w shown_list_map+280
else
    sta.w shown_list_map+322
endif
if !JP
    sta.w shown_list_map+342
else
    sta.w shown_list_map+324
endif
if !JP
    sta.w shown_list_map+344
endif
    rts

; @routine C1:0EE1 BattleGfxCheckTechs
; WHAT IT DOES: Finds out which techs on the visible lines can be used now, and colours them:
; white if so, grey if not.
; HOW: For each line in view the tech's record is looked up. All who take part must have enough
; magic points, the helpers must be ready to choose and nobody held back. The answer also goes to
; the top bit of a flag byte in the record, which is looked at when the tech is picked. The
; headings are grey while too few members are ready for such techs. In the end the list is noted
; as checked. The US version has three lines, the Japanese six techs.
; WAITS: no.
; Entry: the high byte of A. Exit: the high byte of A.
    %at($C10EE1, $C10E68)
BattleGfxCheckTechs:
    lda.w active_menu_member
    asl a
    tax
    lda.l tech_record_starts,x
    sta.b byte_product
    lda.l tech_record_starts+1,x
    sta.b byte_product+1
    lda.w active_menu_member
    tax
    tay
    lda.l tech_list_starts,x
    sta.b gfx_work_4
    lda.w tech_list_tops,y
if !JP
    asl a
endif
    clc
    adc.b gfx_work_4
    tax
    stx.b gfx_work_4
    lda.w fighter_mp
    sta.b members_magic_points
    lda.w fighter_mp+1
    sta.b members_magic_points+1
    lda.w second_member_mp
    sta.b members_magic_points+2
    lda.w second_member_mp+1
    sta.b members_magic_points+3
    lda.w third_member_mp
    sta.b members_magic_points+4
    lda.w third_member_mp+1
    sta.b members_magic_points+5
    tdc
    tax
    stx.b gfx_work_2
.L1:
    lda.b gfx_work_2
    asl a
    tax
    lda.l tech_line_cells,x
    sta.b gfx_work_3
    lda.l tech_line_cells+1,x
    sta.b gfx_work_3+1
    lda.b #$29
    sta.b gfx_work_9
    ldx.b gfx_work_4
    lda.w tech_lists,x
    and.b #$F0
    cmp.b #$F0
    bne .L5
    lda.w tech_lists,x
    cmp.b #$FC
    bne .L2
    lda.w open_window_count
    cmp.b #$02
    bcc .L3
    bra .L4
.L2:
    cmp.b #$FD
    bne .L4
    lda.w open_window_count
    cmp.b #$03
    bcs .L4
.L3:
    lda.b #$2D
    sta.b gfx_work_9
.L4:
    jmp.w .L12
.L5:
    lda.w tech_list_places,x
    tax
    lda.l tech_record_offsets,x
    clc
    adc.b byte_product
    sta.b gfx_work_5
    lda.b byte_product+1
    adc.b #$00
    sta.b gfx_work_5+1
    ldx.b gfx_work_5
    lda.w battle_tech_records+3,x
    bmi .L6
    sec
    lda.b members_magic_points
    sbc.w battle_tech_records+3,x
    lda.b members_magic_points+1
    sbc.b #$00
    bcc .L11
.L6:
    lda.w battle_tech_records+5,x
    bmi .L7
    sec
    lda.b members_magic_points+2
    sbc.w battle_tech_records+5,x
    lda.b members_magic_points+3
    sbc.b #$00
    bcc .L11
.L7:
    lda.w battle_tech_records+6,x
    bmi .L8
    sec
    lda.b members_magic_points+4
    sbc.w battle_tech_records+6,x
    lda.b members_magic_points+5
    sbc.b #$00
    bcc .L11
.L8:
    lda.w battle_tech_records+4,x
    sta.b gfx_work_1+1
    cmp.b #$FF
    beq .L9
    and.b #$0F
    sta.b gfx_work_1
    jsr.w BattleGfxIsHelperReady
    bne .L11
    lda.b gfx_work_1+1
    and.b #$F0
    cmp.b #$F0
    beq .L9
    jsr.w BattleGfxOver16
    sta.b gfx_work_1
    jsr.w BattleGfxIsHelperReady
    bne .L11
.L9:
    lda.w active_menu_member
    tax
    lda.w member_techs_locked,x
    bne .L11
    ldx.b gfx_work_5
    lda.w battle_tech_records,x
    cmp.b #$74
    bne .L10
    ldx.w frog_equipment_offset
    lda.w party_equipment,x
    cmp.b #$42
    bne .L11
.L10:
    ldx.b gfx_work_5
    lda.w battle_tech_records+2,x
    and.b #$7F
    sta.w battle_tech_records+2,x
    lda.b #$29
    sta.b gfx_work_9
    bra .L12
.L11:
    ldx.b gfx_work_5
    lda.w battle_tech_records+2,x
    ora.b #$80
    sta.w battle_tech_records+2,x
    lda.b #$2D
    sta.b gfx_work_9
.L12:
    ldx.b gfx_work_3
    ldy.w #ver($0012,$0008)
    lda.b gfx_work_9
.L13:
    sta.w shown_list_map+1,x
    inx
    inx
    dey
    bne .L13
    ldx.b gfx_work_3
    ldy.w #ver($0012,$0008)
.L14:
    sta.w shown_list_map+65,x
    inx
    inx
    dey
    bne .L14
    inc.b gfx_work_4
    inc.b gfx_work_2
    lda.b gfx_work_2
if !JP == 0
    cmp.b #$03
else
    cmp.b #$06
endif
    beq .L15
    jmp.w .L1
.L15:
    lda.b #$01
    sta.w techs_checked

; @routine C1:103D BattleGfxTechDone
; WHAT IT DOES: Nothing: the return that the drawing of the menus shares.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1103D, $C10FC5)
BattleGfxTechDone:
    rts

; @routine C1:103E BattleGfxIsHelperReady
; WHAT IT DOES: Tells whether a member can take part in a combined tech now.
; HOW: The member's window must be open, and he must not be held back.
; WAITS: no.
; Entry: the high byte of A; the member has a place of its own. Exit: true if he is ready, and
; then 0; else the high byte as it came.
    %at($C1103E, $C10FC6)
BattleGfxIsHelperReady:
    lda.b gfx_work_1
    tax
    lda.w command_window_members,x
    bmi .L1
    tax
    lda.w member_techs_locked,x
    bne .L1
    tdc
.L1:
    rts
