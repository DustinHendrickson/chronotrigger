; What is shown of the saved games: reading the numbers out of the cartridge's three slots and drawing
; the slots, their chapters and their parties.

; @routine C2:D10D MenuSlotsDraw
; WHAT IT DOES: Draws the three slots with their numbers and chapters.
; HOW: Each one is four lines below the last, and its chapter's letters are 32 tiles further on.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2D10D, $C2D1A3)
MenuSlotsDraw:
    ldx.w #$4EC6
    stx.b tile_map_place
    stz.b save_slot
    lda.b #$20
    sta.w help_tile
.L1:
    jsr.w MenuSlotDraw
    inc.w tile_map_place+1
    lda.w help_tile
    clc
    adc.b #$20
    sta.w help_tile
    inc.b save_slot
    lda.b save_slot
    cmp.b #$03
    bcc .L1
    rts

; @routine C2:D131 MenuSlotDraw
; WHAT IT DOES: Draws one slot: its number, the chapter behind it, and its window.
; HOW: The number is two tiles wide, the chapter 16 (US) or 15 (Japanese).
; WAITS: no.
; Entry: the slot at $79, the place in the map at $61, the chapter's first tile at $0DC7. Exit: nothing.
    %at($C2D131, $C2D1C7)
MenuSlotDraw:
    ldx.b tile_map_place
    ldy.w #$0002
if !JP == 0
    lda.b #$30
    xba
endif
    lda.b save_slot
    asl a
    inc a
if !JP == 0
    jsr.w MenuTextTilesPlaceIn
else
    jsr.w MenuTextTilesPlace
endif
    inx
    inx
    inx
    inx
    inx
    inx
    inx
    inx
if !JP == 0
    inx
    inx
    ldy.w #$0010
else
    ldy.w #$000F
endif
    lda.w help_tile
    jsr.w MenuTextTilesPlace
    jmp.w MenuSlotWindow

; @routine C2:D156 MenuSlotsRead
; WHAT IT DOES: Looks through the three slots of the cartridge and keeps what the screens show of the games
; in them.
; HOW: A slot counts if its sum is right. For the others "no data" stands in place of the chapter. The
; slot's number is drawn as letters too.
; WAITS: no.
; Entry: nothing. Exit: at $0D49 a byte for each slot, 1 for a good game; the window colours at $0D79.
    %at($C2D156, $C2D1E7)
MenuSlotsRead:
    php
    sep #$20
    ldx.b menu_zero
    stx.w save_slot_colours
    stz.w save_slot_colours+2
    stx.b save_slot
    lda.b #$FF
    sta.w new_game_allowed
.L1:
    ldx.b save_slot
    stz.w save_slots_used,x
    jsl MenuSaveCheck
    lda.b menu_work
    beq .L2
if !JP == 0
    lda.b #$1A
    sta.w text_number
    jsr.w MenuSlotChapterDraw
else
    jsr.w MenuSlotNumber
endif
    bra .L3
.L2:
    inc.w save_slots_used,x
    jsr.w MenuSlotKeep
if !JP == 0
.L3:
    jsr.w MenuSlotNumber
else
.L3:
    jsr.w MenuSlotNumberDraw
endif
    inc.b save_slot
    lda.b save_slot
    cmp.b #$03
    bcc .L1
if !JP == 0
    ldx.w #$D198
    jsr.w MenuQueueTransfer
endif
    plp
    rts

; @routine C2:D19F MenuSlotKeep
; WHAT IT DOES: Copies what is shown of a saved game out of its slot into work RAM.
; HOW: For each of three members who is there: nine bytes of the record with the points, the name, the
; level. Then how often the game was saved (999 at most), the place, money and time, and the finished
; rounds. If a flag of the game is set the money is shown as 0. The chapter is drawn at the end.
; WAITS: no.
; Entry: the slot at $79, its address in the cartridge at $7B. Exit: the numbers at $7600, 64 bytes for a
; slot.
    %at($C2D19F, $C2D21E)
MenuSlotKeep:
    php
    rep #$30
    lda.b member_is_waiting
    and.w #$FF00
    lsr a
    lsr a
    adc.w #$7600
    sta.b tile_map_place
    lda.b save_slot_address
    sta.b menu_work_22
    sep #$20
    lda.b #$03
    sta.b glide_second_shift
.L1:
    ldy.b tile_map_place
    lda.b #$FF
    sta.w by_address,y
    ldx.b menu_work_22
    lda.l saved_game+1408,x
    sta.l WRMPYA
    bmi .L2
    lda.b #$50
    sta.l WRMPYB
    rep #$31
    lda.w #$0200
    adc.b save_slot_address
    adc.l RDMPYL
    tax
    lda.l saved_game+18,x
    sta.w by_address+15,y
    lda.w #$0008
    mvn $7E,$30
    sep #$20
    lda.b #$06
    sta.l WRMPYB
    rep #$21
    lda.w #$05B0
    adc.b save_slot_address
    adc.l RDMPYL
    tax
    lda.w #$0005
    mvn $7E,$30
.L2:
    sep #$20
    lda.b tile_map_place
    and.b #$F0
    clc
    adc.b #$10
    sta.b tile_map_place
    inc.b menu_work_22
    dec.b glide_second_shift
    bne .L1
    rep #$30
    ldy.b tile_map_place
    ldx.b save_slot_address
    lda.l saved_game+1436,x
    cmp.w #$03E8
    bcc .L3
    lda.w #$03E7
.L3:
    sta.w by_address,y
    iny
    iny
    lda.l saved_game+1523,x
    and.w #$01FF
    sta.w by_address,y
    iny
    iny
    lda.b save_slot_address
    clc
    adc.w #$05E0
    tax
    lda.w #$0009
    mvn $7E,$30
    ldx.b save_slot_address
    lda.l saved_game+1438,x
    sta.w by_address,y
    lda.l saved_game+1939,x
    and.w #$0080
    beq .L4
    ldy.b tile_map_place
    lda.b menu_zero
    sta.w by_address+4,y
    sta.w by_address+5,y
.L4:
    jsr.w MenuSlotChapter
    plp
    rts

; @routine C2:D266 MenuSlotChapter
; WHAT IT DOES: Finds how far a saved game has come and draws the name of that chapter.
; HOW: The counter of the story is compared with a table of where the chapters begin, from the last one
; down. The window colour of the game is noted as well.
; WAITS: no.
; Entry: the slot at $79, its address in the cartridge at $7B. Exit: the window colour at $0D79 for the
; slot.
    %at($C2D266, $C2D2E5)
MenuSlotChapter:
    php
    sep #$20
if !JP
    ldx.w #$CE34
    stx.w text_list_pointer
    lda.b #$FF
    sta.w text_list_bank
endif
    ldx.b save_slot_address
    ldy.b save_slot
    lda.l saved_game+1425,x
    and.b #$07
    sta.w save_slot_colours,y
    lda.l saved_game+1539,x
    sep #$30
    ldx.b #$1A
.L1:
    dex
    cmp.l chapter_story_starts,x
    bcc .L1
    stx.w text_number
if !JP == 0
    jsr.w MenuSlotChapterDraw
    plp
    rts
else
    rep #$30
    lda.b member_is_waiting
    and.w #$0300
    asl a
    adc.w #$7000
    sta.w help_line
    tax
    stz.w menu_work,x
    txy
    iny
    iny
    lda.w #$01FD
    mvn $7E,$7E
    jsr.w MenuTextDrawPlain
    plp
    rts
endif

if !JP == 0
; @routine C2:D28D MenuSlotNoData
; WHAT IT DOES: Draws "no data" where a slot's chapter would stand. The US version alone has it.
; HOW: It is the text behind the chapters; goes on into the routine that draws them.
; WAITS: no.
; Entry: the slot at $79. Exit: nothing.
    %at($C2D28D, $C2D28D)
MenuSlotNoData:
    php
    sep #$20
    lda.b #$1A
    sta.w text_number
    plp
endif

if !JP == 0
; @routine C2:D296 MenuSlotChapterDraw
; WHAT IT DOES: Draws the name of a chapter for a slot. The US version alone has it as a routine of its
; own.
; HOW: The 512 bytes the slot has for it are emptied first.
; WAITS: no.
; Entry: the chapter at $020C, the slot at $79. Exit: nothing.
    %at($C2D296, $C2D296)
MenuSlotChapterDraw:
    php
    sep #$20
    lda.b #$FF
    sta.w text_list_bank
    rep #$30
    ldx.w #$D03E
    stx.w text_list_pointer
    lda.b member_is_waiting
    and.w #$0300
    asl a
    adc.w #$7000
    sta.w help_line
    tax
    stz.w menu_work,x
    txy
    iny
    iny
    lda.w #$01FD
    mvn $7E,$7E
    jsr.w MenuTextDraw
    plp
    rts
endif

; @routine C2:D2C4 MenuSlotNumber
; WHAT IT DOES: US version: draws the number of a slot as letters. Japanese version: puts "no data" where
; the chapter would stand.
; HOW: US: the letters are moved to the right, two dots a turn, so that the narrow figures stand in the
; middle; a table has the turns. Japanese: seven pairs of tiles are copied from places in a table by the
; block move in work RAM, whose bank is written over.
; WAITS: no.
; Entry: the slot at $79. Exit: nothing.
    %at($C2D2C4, $C2D332)
MenuSlotNumber:
    php
if !JP == 0
    sep #$20
    lda.b save_slot
    sta.l WRMPYA
    clc
    adc.b #$0E
    sta.w text_number
    lda.b #$20
    sta.l WRMPYB
    lda.b #$FF
    sta.w text_list_bank
    rep #$31
    ldx.w #$D3FE
    stx.w text_list_pointer
    lda.l RDMPYL
    adc.w #$6E10
    sta.w help_line
    jsr.w MenuTextDraw
    sep #$20
    ldx.b save_slot
    lda.l slot_number_shifts,x
    sta.b menu_work
.L1:
    jsr.w MenuSlotNumberMove
    dec.b menu_work
    bne .L1
    plp
    rts
else
    rep #$30
    lda.w #$7E54
    sta.w block_move_code
    lda.w #$6B7E
    sta.w block_move_code+2
    lda.b member_is_waiting
    and.w #$0300
    asl a
    adc.w #$7140
    tay
    ldx.b menu_zero
.J1:
    sep #$20
    lda.l slot_number_pieces+2,x
    sta.w block_move_code+2
    rep #$30
    phx
    lda.l slot_number_pieces,x
    tax
    lda.w #$000F
    jsl MenuBlockMove
    plx
    inx
    inx
    inx
    cpx.w #$0015
    bcc .J1
    plp
    rts
endif

if !JP
; @routine_jp C2:D385 MenuSlotNumberDraw
; WHAT IT DOES: Draws the number of a slot as letters.
; HOW: Goes on into the routine that moves them two dots to the right.
; WAITS: no.
; Entry: the slot at $79. Exit: nothing.
    %at($C2D385, $C2D385)
MenuSlotNumberDraw:
    php
    sep #$20
    lda.b save_slot
    sta.l WRMPYA
    clc
    adc.b #$0E
    sta.w text_number
    lda.b #$20
    sta.l WRMPYB
    lda.b #$FF
    sta.w text_list_bank
    rep #$31
    ldx.w #$D0CD
    stx.w text_list_pointer
    lda.l RDMPYL
    adc.w #$6E10
    sta.w help_line
    jsr.w MenuTextDrawPlain
    sep #$20
endif

; @routine C2:D306 MenuSlotNumberMove
; WHAT IT DOES: Moves a letter two dots to the right.
; HOW: The letter is two tiles wide and two high; in each of the lines a bit goes from the left tile into
; the right one, twice.
; WAITS: no.
; Entry: the letter's place at $0DC5. Exit: nothing.
    %at($C2D306, $C2D3B6)
MenuSlotNumberMove:
    ldx.w help_line
    ldy.w #$0010
.L1:
    lsr.w by_address,x
    ror.w by_address+16,x
    lsr.w by_address,x
    ror.w by_address+16,x
    lsr.w by_address+256,x
    ror.w by_address+272,x
    lsr.w by_address+256,x
    ror.w by_address+272,x
    inx
    dey
    bne .L1
if !JP
    plp
endif
    rts

; @routine C2:D32C MenuSlotWindow
; WHAT IT DOES: Draws the window of a slot in the colour that was saved with the game.
; HOW: Sets the slot's colour for the time of the drawing and takes the player's own from the game after
; it.
; WAITS: no.
; Entry: the slot at $79, its colour at $0D79. Exit: the window colour at $0D8C as the player has it.
    %at($C2D32C, $C2D3DA)
MenuSlotWindow:
    php
    sep #$30
    ldx.b save_slot
    lda.w save_slot_colours,x
    sta.w window_design_chosen
    rep #$31
    lda.b member_is_waiting
    and.w #$0300
    adc.w #$3E8C
    sta.b block_place
    ldx.w #$0418
    stx.b window_command+4
    jsr.w MenuWindowDesignShow
    lda.b block_place
    and.w #$FFC0
    ora.w #$0004
    sta.b block_place
    lda.w #$0404
    sta.b window_command+4
    jsr.w MenuFrameDraw
    jsr.w MenuInsideDraw
    sep #$20
    lda.w game_settings+1
    and.b #$07
    sta.w window_design_chosen
    plp
    rts

; @routine C2:D36C MenuSlotParty
; WHAT IT DOES: Shows what a slot holds: the game's numbers and era, and the three members with name, level
; and points.
; HOW: The kept bytes are copied to where one game is worked with. The members go one after the other
; through the places the panels are drawn from. While $0D84 is set the line with the numbers is left out.
; Nothing for a slot without a game or a cursor behind the slots.
; WAITS: no.
; Entry: the slot at $79. Exit: nothing.
    %at($C2D36C, $C2D41A)
MenuSlotParty:
    php
    sep #$30
    stz.w hit_points_palette
    ldx.b save_slot
    cpx.b #$03
    bne .L1
    jmp.w .L9
.L1:
    lda.w save_slots_used,x
    bne .L2
    jmp.w .L9
.L2:
    rep #$30
    lda.b member_is_waiting
    and.w #$FF00
    lsr a
    lsr a
    adc.w #$7600
    tax
    ldy.w #$9890
    lda.w #$003F
    mvn $7E,$7E
    lda.w finished_game_asked
    bne .L6
    ldx.w #ver($C15E,$BF9D)
    jsr.w MenuCommandsRun
    ldx.w #$3310
    ldy.w #$98C9
    jsr.w MenuTimeWrite
    lda.w menu_work_block+50
    lsr a
    tax
    lda.l place_eras,x
    and.w #$01FF
    bcc .L3
    lsr a
    lsr a
    lsr a
    lsr a
.L3:
    sep #$20
    and.b #$0F
if !JP == 0
    cmp.w help_text_shown
    beq .L4
    sta.w help_text_shown
endif
    sta.w text_number
    ldx.w #ver($5E00,$6E80)
    stx.w help_line
    ldx.w #ver($D396,$D090)
    stx.w text_list_pointer
    lda.b #$FF
    sta.w text_list_bank
if !JP == 0
    jsr.w MenuTextDraw
else
    jsr.w MenuTextDrawPlain
endif
if !JP == 0
    lda.w letter_dots_drawn
    sta.b menu_work_26
.L4:
    ldx.w #$5248
else
.L4:
    ldx.w #$524C
    ldy.w #$0002
    lda.b save_slot
    asl a
    inc a
    jsr.w MenuTextTilesPlace
endif
    tdc
if !JP == 0
    lda.b menu_work_26
else
    lda.w text_letters_in_line
    lsr a
    adc.w text_letters_in_line
    and.b #$7F
endif
    beq .L5
if !JP == 0
    lsr a
    adc.b #$00
    lsr a
    adc.b #$00
    lsr a
    adc.b #$00
endif
    tay
if !JP == 0
    lda.b #$01
else
    lda.b #$08
endif
    jsr.w MenuTextTilesPlace
.L5:
    ldx.w #ver($D45F,$D508)
    jsr.w MenuQueueTransfer
.L6:
    ldx.w #$3200
    stx.b tile_map_place
    ldx.w #$9890
    stx.b menu_work+2
    stz.b glide_second_shift
    stz.b glide_second_shift+1
.L7:
    sep #$20
    ldx.b menu_work+2
    lda.w menu_work,x
    sta.b menu_work
    bmi .L8
    rep #$30
    ldy.w #$9A90
    lda.w #$0008
    mvn $7E,$7E
    ldy.w #$9AE0
    lda.w #$0005
    mvn $7E,$7E
    lda.w menu_work,x
    sta.w member_copy+18
    ldx.w #ver($C168,$BFA7)
    jsr.w MenuCommandsRun
    jsr.w MenuSlotMemberFace
    lda.b tile_map_place
    clc
    adc.w #$00C0
    sta.b tile_map_place
.L8:
    rep #$31
    lda.b menu_work+2
    adc.w #$0010
    sta.b menu_work+2
    inc.b glide_second_shift
    lda.b glide_second_shift
    cmp.w #$0003
    bcc .L7
    inc.w palettes_changed
.L9:
    plp
    rts

; @routine C2:D466 MenuSlotMemberFace
; WHAT IT DOES: Puts a member's small picture beside the name.
; HOW: Four tiles by the character's number, in a palette for each of the three members that gets the
; character's colours.
; WAITS: no.
; Entry: the character at $00, which member at $24, the place in the map at $61. Exit: $01 is 0.
    %at($C2D466, $C2D50F)
MenuSlotMemberFace:
    php
    sep #$20
    ldy.b tile_map_place
    lda.b glide_second_shift
    asl a
    asl a
    ora.b #$11
    sta.w window_command+4,y
    sta.w tile_map_place,y
    sta.w frame_row_below+1,y
    sta.w frame_row_below+3,y
    stz.b menu_work+1
    ldx.b menu_work
    lda.l character_picture_tiles,x
    sta.w window_command+3,y
    inc a
    sta.w window_command+5,y
    inc a
    sta.w frame_row_below,y
    inc a
    sta.w frame_row_below+2,y
    rep #$30
    lda.b menu_work
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #ver($CC84,$CB1E)
    tax
    lda.b glide_second_shift
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.w #$9500
    tay
    lda.w #$001F
    mvn $7E,$FF
    plp
    rts
