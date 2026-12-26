; The three saved games in the cartridge's memory: writing, reading, checking, and the new game that begins
; with an old one's things.

; @routine FF:F9C4 MenuSaveCheck
; WHAT IT DOES: Tests a slot for a saved game.
; HOW: Looks for the mark beside the slot, then adds the slot up and compares with the sum kept there.
; Entered with 16-bit index registers it does the same and its answer is taken from work RAM only.
; WAITS: no.
; Entry: the caller's direct page; the slot's number is in it. Exit: 0 for a good game, $40 for a spoiled
; one, $80 for none; also in both of the page's first two bytes.
    %at($FFF9C4, $FFF1F8)
MenuSaveCheck:
    phx
    phb
    php
    rep #$30
    pea.w $3030
    plb
    plb
    jsr.w MenuSaveSlotFind
    lda.b save_slot
    and.w #$0003
    asl a
    tax
    lda.w saved_marks,x
    cmp.w #$E41B
    bne .L1
    jsr.w MenuSaveSum
    cmp.w saved_sums,x
    bne .L2
    lda.w #$0000
    bra .L3
.L1:
    lda.w #$8080
    bra .L3
.L2:
    lda.w #$4040
.L3:
    sta.b menu_work
    plp
    plb
    plx
    rtl

; @routine FF:F9FB MenuSaveWrite
; WHAT IT DOES: Saves the game in the chosen slot.
; HOW: Counts the saves up to 65535. Eight pieces of work RAM, listed with address, bank and length, go one
; behind the other into the slot by the block move in work RAM. The sum and the mark are written last, then
; the slot is noted as the last one used. When the game has been finished as often as the cartridge's own
; count says, that count goes up by 1.
; WAITS: no.
; Entry: the slot's number. Exit: nothing.
    %at($FFF9FB, $FFF22F)
MenuSaveWrite:
    php
    sep #$20
    lda.b save_slot
    sta.w last_save_slot
    rep #$30
    lda.w times_saved
    inc a
    beq .L1
    sta.w times_saved
.L1:
    lda.w #$3054
    sta.w block_move_code
    lda.w #$6B7E
    sta.w block_move_code+2
    ldx.w #ver($FA7B,$F2AF)
    ldy.w #$9890
    lda.w #$0027
    mvn $7E,$FF
    jsr.w MenuSaveSlotFind
    phx
    tay
    ldx.b menu_zero
.L2:
    sep #$20
    lda.w menu_work_block+2,x
    sta.w block_move_code+2
    rep #$20
    lda.w menu_work_block,x
    sta.b menu_work
    lda.w menu_work_block+3,x
    dec a
    phx
    ldx.b menu_work
    phb
    jsl MenuBlockMove
    plb
    pla
    clc
    adc.w #$0005
    tax
    cmp.w #$0028
    bcc .L2
    jsr.w MenuSaveSum
    plx
    sta.l saved_sums,x
    lda.w #$E41B
    sta.l saved_marks,x
    sep #$20
    lda.b save_slot
    sta.l saved_last_slot
    lda.l saved_rounds
    cmp.w rounds_finished
    bne .L3
    inc a
    sta.l saved_rounds
.L3:
    plp
    rtl

; @routine FF:FAA3 MenuSaveRead
; WHAT IT DOES: Loads the saved game of a slot.
; HOW: The same list of eight pieces as for saving, the other way round.
; WAITS: no.
; Entry: the slot's number. Exit: nothing.
    %at($FFFAA3, $FFF2D7)
MenuSaveRead:
    php
    rep #$30
    lda.w #$3054
    sta.w block_move_code
    lda.w #$6B30
    sta.w block_move_code+2
    ldx.w #ver($FA7B,$F2AF)
    ldy.w #$9890
    lda.w #$0027
    mvn $7E,$FF
    jsr.w MenuSaveSlotFind
    tax
    ldy.b menu_zero
.L1:
    sep #$20
    lda.w menu_work_block+2,y
    sta.w block_move_code+1
    rep #$20
    lda.w menu_work_block,y
    sta.b menu_work
    lda.w menu_work_block+3,y
    dec a
    phy
    ldy.b menu_work
    phb
    jsl MenuBlockMove
    plb
    pla
    clc
    adc.w #$0005
    tay
    cmp.w #$0028
    bcc .L1
    plp
    rtl

; @routine FF:FAED MenuSaveReadNewGame
; WHAT IT DOES: Loads a finished game's things for a new game that begins with them: the bag, the characters
; and their names, and who has been taught magic.
; HOW: Two pieces of the slot go to work RAM by the block move there, and one byte of the story's flags. Then
; every character puts on the gear of the game's first beginning, all but the weapon of the one who fights
; with bare hands, and everybody's hit points and magic points are filled. The things that belong to the
; story are taken out of the bag; the list of items in work RAM marks them.
; WAITS: no.
; Entry: the slot's number. Exit: nothing.
    %at($FFFAED, $FFF321)
MenuSaveReadNewGame:
    php
    rep #$30
    lda.w #$3054
    sta.w block_move_code
    lda.w #$6B30
    sta.w block_move_code+2
    ldx.w #ver($FBC1,$F3F5)
    ldy.w #$9890
    lda.w #$000D
    mvn $7E,$FF
    jsr.w MenuSaveSlotFind
    tax
    ldy.b menu_zero
.L1:
    sep #$20
    lda.w menu_work_block+4,y
    sta.w block_move_code+1
    rep #$21
    lda.w menu_work_block,y
    adc.b save_slot_address
    tax
    lda.w menu_work_block+2,y
    sta.b menu_work
    lda.w menu_work_block+5,y
    dec a
    phy
    ldy.b menu_work
    phb
    jsl MenuBlockMove
    plb
    pla
    clc
    adc.w #$0007
    tay
    cmp.w #$000E
    bcc .L1
    sep #$20
    ldx.b save_slot_address
    lda.l saved_game+2019,x
    sta.l story_progress+480
    sep #$20
    lda.b #$06
    sta.b menu_work
.L2:
    lda.b menu_work
    sta.l WRMPYA
    lda.b #$50
    sta.l WRMPYB
    lda.b #$CC
    sta.b screen_steps_bank
    rep #$31
    lda.w #$0003
    sta.b menu_work+4
    lda.l RDMPYL
    adc.w #$0000
    sta.b menu_work_pointer
    cmp.w #$0190
    bne .L3
    dec.b menu_work+4
.L3:
    sep #$30
.L4:
    ldx.b menu_work+4
    lda.l gear_places,x
    tay
    lda.b [menu_work_pointer],y
    tax
    ldy.b menu_work
    lda.b #$0A
    jsl MenuFieldHelperEntry
    dec.b menu_work+4
    bpl .L4
    dec.b menu_work
    bpl .L2
    lda.b #$06
    jsl MenuFieldHelperEntry
    lda.b #$07
    jsl MenuFieldHelperEntry
    sep #$30
    ldx.b #$00
.L5:
    ldy.w bag_items,x
    beq .L6
    lda.w item_or_tech_flags,y
    and.b #$10
    beq .L6
    lda.b #$00
    sta.w bag_items,x
    sta.w bag_counts,x
.L6:
    inx
    cpx.b #$F2
    bcc .L5
    lda.b #$10
    sta.l story_song_flags
    plp
    rtl

; @routine FF:FBD3 MenuSaveSlotFind
; WHAT IT DOES: Finds where a saved game's slot lies in the cartridge's memory.
; HOW: A table of the three addresses.
; WAITS: no.
; Entry: the caller's direct page; the slot's number is in it. Exit: the address, noted in the page too;
; twice the slot's number.
    %at($FFFBD3, $FFF407)
MenuSaveSlotFind:
    lda.b save_slot
    and.w #$0003
    asl a
    tax
    lda.l save_slot_addresses,x
    sta.b save_slot_address
    rts

; @routine FF:FBE7 MenuSaveSum
; WHAT IT DOES: Adds up a saved game, for the test of whether it is whole.
; HOW: 1280 words from the last to the first; each carry goes into the next sum.
; WAITS: no.
; Entry: the caller's direct page; the slot's address is in it. Exit: the sum.
    %at($FFFBE7, $FFF41B)
MenuSaveSum:
    php
    phb
    rep #$30
    pea.w $3030
    plb
    plb
    lda.b save_slot_address
    sta.b menu_work
    ldy.w #$09FE
    lda.w #$0000
    clc
.L1:
    adc.b (menu_work),y
    dey
    dey
    bpl .L1
    plb
    plp
    rts

; @routine 7E:9690 MenuBlockMove
; WHAT IT DOES: Moves a block between any two banks: saved games in and out, and the figures' data to work
; RAM.
; HOW: The processor's block move has both banks in the instruction itself. So the menu writes the
; instruction, with a return behind it, into work RAM, with the banks it needs just now, and calls it there.
; WAITS: no.
; Entry: last is the length less one, x where from, y where to; the banks are in the code. Exit: A is $FFFF,
; X and Y are just behind both blocks.
    %made_at($41C000, $41C000, $7E9690, $7E9690)
MenuBlockMove:
    mvn $7E,$7E
    rtl
