; The little figures that stand and walk in the menus: party members and shop people. Nine slots of 64 bytes
; at $7E:1800, each with the figure shown, its movement, and where its graphics lie. A slot's address is the
; direct page of the routines that work on it.

; @routine C2:F3CA MenuFiguresStart
; WHAT IT DOES: Sets up the figures of the seven characters, and empties the two slots after them.
; HOW: Each of the first seven slots gets the character of its number, standing, turned the way of direction
; 1, and tiles of its own in video memory from a table.
; WAITS: no.
; Entry: nothing. Exit: the slots are ready and the characters' first pictures are on their way.
    %at($C2F3CA, $C2F514)
MenuFiguresStart:
    phd
    php
    pea.w $1800
    pld
    stz.w menu_work_22
.L1:
    sep #$30
    lda.w menu_work_22
    sta.b figure_slot_character
    asl a
    tax
    lda.l figure_tile_words,x
    sta.b figure_slot_first_tile
    lda.l figure_tile_words+1,x
    sta.b figure_colours
    stz.b figure_pose
    lda.b #$01
    sta.b figure_slot_direction
    jsr.w MenuFigureLoad
    jsr.w MenuFigureMovement
    inc.w menu_work_22
    rep #$21
    tdc
    adc.w #$0040
    tcd
    cmp.w #$19C0
    bcc .L1
    lda.l figure_tile_words+14
    sta.b figure_slot_first_tile
    sep #$20
    lda.b #$FF
    sta.b figure_slot_character
    stz.b figure_pose
    lda.b #$01
    sta.b figure_slot_direction
    lda.b #$FF
    sta.b figure_slots_after_first
    stz.b figure_slots_after_first+17
    lda.b #$01
    sta.b figure_slots_after_first+23
    plp
    pld
    rts

; @routine C2:F422 MenuFigureLoad
; WHAT IT DOES: Finds everything about a slot's figure: tiles, layouts, movements, colours.
; HOW: The figure's record is in one of three lists, five bytes each in the first two, ten in the third. It
; has the numbers of tiles, layouts, colours and movements, which tables in the same bank turn into
; addresses, and in the fifth byte the width and, in bit 4, another set of colours. The colours go to the
; palette of the slot's tiles. Tiles of figures outside the first list are packed: they are unpacked to work
; RAM, 2 KB for each slot, and used from there. A record that begins with $FF, or without movements, leaves
; the rest as it was.
; WAITS: no.
; Entry: the slot's address; figure and list are set. Exit: the picture is marked as not yet shown and the
; palettes as changed.
    %at($C2F422, $C2F56C)
MenuFigureLoad:
    php
    sep #$30
    stz.b figure_hidden
    lda.b #$FF
    sta.b figure_slot_movement_shown
    sta.b figure_slot_picture_shown
    lda.b #$E4
    sta.b figure_slot_steps+2
    sta.b figure_slot_step_times+2
    inc.w palettes_changed
    lda.b figure_slot_character
    sta.l WRMPYA
    ldy.b #$05
    lda.b figure_slot_list
    asl a
    tax
    cmp.b #$04
    bcc .L1
    ldy.b #$0A
.L1:
    tya
    sta.l WRMPYB
    rep #$31
    lda.l figure_record_lists,x
    adc.l RDMPYL
    tax
    ldy.w #$9890
    lda.w #$0004
    mvn $7E,$E4
    sep #$30
    lda.w menu_work_block+4
    and.b #$03
    tax
    lda.l figure_widths,x
    sta.b figure_slot_width
    lda.b #$EF
    trb.w menu_work_block+4
    stz.w menu_work_block+5
    lda.w menu_work_block
    cmp.b #$FF
    bne .L2
    jmp.w .L5
.L2:
    rep #$30
    and.w #$00FF
    pha
    asl a
    adc.b 1,s
    adc.l figure_tiles_list
    tax
    pla
    lda.l pose_data+1,x
    sta.b figure_slot_tiles+1
    lda.l pose_data,x
    sta.b figure_slot_tiles
    lda.w menu_work_block+1
    and.w #$00FF
    pha
    asl a
    clc
    adc.b 1,s
    adc.l figure_layouts_list
    tax
    pla
    lda.l pose_data+1,x
    sta.b figure_slot_layouts+1
    lda.l pose_data,x
    sta.b figure_slot_layouts
    lda.w menu_work_block+3
    and.w #$00FF
    asl a
    sta.w menu_work
    adc.l figure_movements_list
    tax
    lda.l pose_data,x
    sta.b figure_slot_movements
    lda.l pose_data+2,x
    sec
    sbc.b figure_slot_movements
    bne .L3
    jmp.w .L5
.L3:
    lsr a
    lsr a
    sta.b figure_slot_turn_bytes
    lda.w menu_work
    adc.l figure_durations_list
    tax
    lda.l pose_data,x
    sta.b figure_slot_durations
    lda.w menu_work_block+2
    and.w #$00FF
    asl a
    adc.l figure_colours_list
    tax
    lda.l pose_data,x
    ldx.w menu_work_block+4
    beq .L4
    clc
    adc.w #$0200
.L4:
    tax
    lda.b figure_slot_first_tile
    and.w #$0E00
    lsr a
    lsr a
    lsr a
    lsr a
    adc.w #$9582
    tay
    lda.w #$0017
    mvn $7E,$E4
    sep #$20
    lda.b figure_slot_list
    beq .L5
    lda.b figure_slot_tiles+2
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    sta.b figure_slot_tiles+2
    rep #$20
    lda.b figure_slot_tiles
    sta.w unpack_source
    tdc
    and.w #$03C0
    lsr a
    lsr a
    lsr a
    xba
    adc.w #$B000
    sta.w unpack_target
    sta.b figure_slot_tiles
    jsl SystemUnpackDataEntry
.L5:
    plp
    rts

; @routine C2:F566 MenuCharactersHide
; WHAT IT DOES: Makes the seven characters stand and hides them.
; HOW: From the last slot down; each gets its own character again.
; WAITS: no.
; Entry: nothing. Exit: the high byte is that of the address below the slots, $17.
    %at($C2F566, $C2F6B0)
MenuCharactersHide:
    php
    phd
    sep #$30
    pea.w $1980
    pld
    ldx.b #$06
.L1:
    sep #$20
    stx.b last_order_figure-128
    stz.b last_order_figure_pose-128
    lda.b #$40
    sta.b last_order_figure_hidden-128
    rep #$20
    tdc
    sec
    sbc.w #$0040
    tcd
    dex
    bpl .L1
    pld
    plp
    rts

; @routine C2:F588 MenuFiguresClear
; WHAT IT DOES: Empties the first eight slots.
; HOW: From the last one down.
; WAITS: no.
; Entry: nothing. Exit: the high byte is 0.
    %at($C2F588, $C2F6D2)
MenuFiguresClear:
    php
    phd
    pea.w $19C0
    pld
.L1:
    sep #$30
    lda.b #$FF
    sta.b casting_figure-192
    stz.b casting_figure_pose-192
    stz.b casting_figure_hidden-192
    rep #$21
    tdc
    sbc.w #$003F
    tcd
    cmp.w #$1800
    bcs .L1
    pld
    plp
    rts

; @routine C2:F5A7 MenuFigureColours
; WHAT IT DOES: Loads the seven characters' colours, and into the end of each palette those of the weapon in
; hand.
; HOW: Twelve colours a character from the figures' data, three for the weapon by its kind.
; WAITS: no.
; Entry: the characters' records. Exit: nothing.
    %at($C2F5A7, $C2F6F1)
MenuFigureColours:
    php
    rep #$30
    lda.l figure_colours_list
    sta.b menu_work
    ldy.w #$95A2
.L1:
    ldx.b menu_work
    lda.l pose_data,x
    tax
    lda.w #$0017
    mvn $7E,$E4
    inc.b menu_work
    inc.b menu_work
    tya
    clc
    adc.w #$0008
    tay
    cpy.w #$9680
    bcc .L1
    ldy.w #$95BA
    stz.b menu_work
.L2:
    lda.b menu_work
    jsr.w MenuWeaponColours
    mvn $7E,$D1
    tya
    clc
    adc.w #$001A
    tay
    inc.b menu_work
    lda.b menu_work
    cmp.w #$0007
    bcc .L2
    plp
    rts

; @routine C2:F5ED MenuWeaponColours
; WHAT IT DOES: Finds the three colours of a character's weapon.
; HOW: The weapon in the character's record gives a number by a table, and that the place of six bytes.
; WAITS: no.
; Entry: the character, from $80 up for nobody; x is handed back for nobody. Exit: the length of the
; colours less one; their offset in bank $D1.
    %at($C2F5ED, $C2F737)
MenuWeaponColours:
    php
    sep #$20
    pha
    lda.b #$50
    sta.l WRMPYA
    pla
    sta.l WRMPYB
    rep #$30
    bmi .L1
    xba
    lda.l RDMPYL
    tax
    lda.w member_records+41,x
    and.w #$00FF
    sta.w weapon_looked_up
    tax
    lda.l weapon_colour_sets,x
    and.w #$00FF
    asl a
    pha
    asl a
    adc.b 1,s
    adc.w #$4B00
    tax
    pla
.L1:
    lda.w #$0005
    plp
    rts

; @routine C2:F626 MenuFigureSlot
; WHAT IT DOES: Finds the slot of a figure by its number.
; HOW: Number times 64. Entered with a 16-bit A it does the same, and hands back only the offset, since A
; comes back whole.
; WAITS: no.
; Entry: the slot's number. Exit: the high byte of the offset over the number; the offset.
    %at($C2F626, $C2F770)
MenuFigureSlot:
    pha
    php
    sep #$20
    sta.l WRMPYA
    lda.b #$40
    sta.l WRMPYB
    xba
    nop
    rep #$30
    lda.l RDMPYL
    sta.w figure_slot_offset
    tay
    plp
    pla
    rts

; @routine C2:F643 MenuFiguresTaskStart
; WHAT IT DOES: Starts the task that moves and draws the figures.
; HOW: It takes the sixth place among the menu's tasks. The offset added to all figures is 0 at first.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F643, $C2F78D)
MenuFiguresTaskStart:
    php
    rep #$30
    stz.w figures_offset_x
    stz.w figures_offset_y
    lda.w #lo16(MenuFiguresTask)
    ldx.w #$0028
    jsr.w MenuTaskStart
    plp
    rts

; @routine C2:F657 MenuFiguresTask
; WHAT IT DOES: Task: moves the figures on and draws them, frame after frame.
; HOW: All nine slots, but for the empty ones and those that hold still. The count of frames of a picture
; runs down, and at its end, or when another movement is asked for, the next picture is chosen; movement 0
; has only one. When as many tiles as fit in the frame are on their way already, a figure waits for the next
; frame. Hidden figures are not drawn.
; WAITS: one frame in every turn; it never ends by itself.
; Entry: nothing. Exit: does not return.
    %at($C2F657, $C2F7A1)
MenuFiguresTask:
    rep #$30
    pea.w $1800
    pld
    stz.w figure_tiles_sent
.L1:
    sep #$30
    lda.b figure_slot_character
    bmi .L4
    lda.b figure_hidden
    bmi .L4
    lda.b figure_pose
    cmp.b figure_slot_movement_shown
    bne .L2
    cmp.b #$00
    beq .L3
    dec.b figure_slot_frames_left
    bpl .L3
.L2:
    lda.w figure_tiles_sent
    cmp.w figure_tiles_limit
    bcs .L3
    jsr.w MenuFigureNextStep
.L3:
    lda.b figure_hidden
    bne .L4
    jsr.w MenuFigureDraw
.L4:
    rep #$21
    tdc
    adc.w #$0040
    tcd
    cmp.w #$1A40
    bcc .L1
    jsr.w MenuTaskPause
    bra MenuFiguresTask

; @routine C2:F69B MenuFigureNextStep
; WHAT IT DOES: Takes a figure to the next step of its movement.
; HOW: Counts the step on and goes on into the choice of the picture.
; WAITS: no.
; Entry: the slot's address. Exit: nothing.
    %at($C2F69B, $C2F7E5)
MenuFigureNextStep:
    inc.b figure_slot_step

; @routine C2:F69D MenuFigureMovement
; WHAT IT DOES: Begins another movement of a figure if one is asked for, and shows the picture of the present
; step.
; HOW: A new movement begins at its first step. Its pictures and durations lie by the figure's direction, a
; quarter of all its movements each, and by the movement, four steps each.
; WAITS: no.
; Entry: the slot's address. Exit: nothing.
    %at($C2F69D, $C2F7E7)
MenuFigureMovement:
    lda.b figure_pose
    cmp.b figure_slot_movement_shown
    sta.b figure_slot_movement_shown
    beq MenuFigureStep
    stz.b figure_slot_step
    lda.b figure_slot_direction
    asl a
    tax
    rep #$30
    lda.b figure_slot_turn_bytes
    jsr.w (MenuFigureDirectionTable,x)
    sta.b figure_slot_steps
    lda.b figure_pose
    and.w #$007F
    asl a
    asl a
    sta.b figure_slot_step_times
    adc.b figure_slot_steps
    adc.b figure_slot_movements
    sta.b figure_slot_steps
    lda.b figure_slot_step_times
    clc
    adc.b figure_slot_durations
    sta.b figure_slot_step_times
    sep #$30
    bra MenuFigureStep

; @routine C2:F6CE MenuFigureDirectionFirst
; WHAT IT DOES: The movements of direction 0 are at the beginning.
; HOW: Hands back 0.
; WAITS: no.
; Entry: nothing. Exit: 0.
    %at($C2F6CE, $C2F818)
MenuFigureDirectionFirst:
    lda.w #$0000

; @routine C2:F6D1 MenuFigureDirectionSecond
; WHAT IT DOES: The movements of direction 1 come after one direction's.
; HOW: Leaves the length of one direction's movements as it is.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F6D1, $C2F81B)
MenuFigureDirectionSecond:
    rts

; @routine C2:F6D2 MenuFigureDirectionThird
; WHAT IT DOES: The movements of direction 2 come after two directions'.
; HOW: Twice the length.
; WAITS: no.
; Entry: the length of one direction's movements. Exit: the offset.
    %at($C2F6D2, $C2F81C)
MenuFigureDirectionThird:
    asl a
    rts

; @routine C2:F6D4 MenuFigureDirectionFourth
; WHAT IT DOES: The movements of direction 3 come after three directions'.
; HOW: Twice the length and once more.
; WAITS: no.
; Entry: the length of one direction's movements; the slot's address. Exit: the offset.
    %at($C2F6D4, $C2F81E)
MenuFigureDirectionFourth:
    asl a
    adc.b figure_slot_turn_bytes
    rts

; @routine C2:F6E0 MenuFigureMovementEnd
; WHAT IT DOES: At the end of a movement: goes back to its first step, or to a set step after one that is
; done only once.
; HOW: A movement whose very first step is its end has no picture; its step is left at $FF, so that the next
; turn looks at the first one again.
; WAITS: no.
; Entry: the slot's address. Exit: nothing.
    %at($C2F6E0, $C2F82A)
MenuFigureMovementEnd:
    lda.b figure_pose
    bpl .L1
    lda.b figure_slot_step_after
    sta.b figure_slot_step
    bra MenuFigureStep
.L1:
    lda.b figure_slot_step
    beq .L2
    stz.b figure_slot_step
    bra MenuFigureStep
.L2:
    dec.b figure_slot_step
    rts

; @routine C2:F6F5 MenuFigureNextStepAlone
; WHAT IT DOES: Takes a figure to its next step without a look at the movement asked for.
; HOW: Counts the step on and goes on into the showing of the picture. Nothing found calls it; it is written
; here for the first slot.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2F6F5, $C2F83F)
MenuFigureNextStepAlone:
    inc.b figure_slot_step

; @routine C2:F6F7 MenuFigureStep
; WHAT IT DOES: Shows the picture of a figure's present step.
; HOW: The step's duration is 0 at a movement's end. A picture that is shown already stays. For another one
; the layout is copied from the figure's data by the block move in work RAM: a word for each tile and then a
; pair of bytes for each sprite, where it stands. The tiles are sent after that.
; WAITS: no.
; Entry: the slot's address. Exit: the frames left are the step's duration less one.
    %at($C2F6F7, $C2F841)
MenuFigureStep:
    ldy.b figure_slot_step
    lda.b [figure_slot_step_times],y
    beq MenuFigureMovementEnd
    sta.b figure_slot_frames_left
    lda.b [figure_slot_steps],y
    cmp.b figure_slot_picture_shown
    beq .L1
    sta.b figure_slot_picture_shown
    sta.l WRMPYA
    lda.b figure_slot_layouts+2
    sta.w block_move_code+2
    lda.b #$6B
    sta.w block_move_code+3
    ldx.b figure_slot_width
    lda.l figure_layout_bytes,x
    sta.l WRMPYB
    rep #$30
    lda.w #$7E54
    sta.w block_move_code
    txa
    asl a
    asl a
    asl a
    sta.b figure_slot_sprite_places
    asl a
    asl a
    dec a
    tay
    lda.b figure_slot_layouts
    adc.l RDMPYL
    tax
    tya
    ldy.w #$9890
    jsl MenuBlockMove
    tdc
    clc
    adc.w #$0022
    tay
    lda.b figure_slot_sprite_places
    dec a
    jsl MenuBlockMove
    jsr.w MenuFigureTilesSend
.L1:
    sep #$30
    dec.b figure_slot_frames_left
    rts

; @routine C2:F75C MenuFigureTilesSend
; WHAT IT DOES: Puts a picture's tiles together in work RAM and has them sent to video memory.
; HOW: Each word of the layout is a tile's number, 0 for an empty one, and bit 14 turns it from left to
; right, which is done here with a table of turned bytes, from the last byte to the first. The tiles lie
; behind those already on their way in this frame. A block of 16 by 16 pixels needs its lower half 16 tiles
; further on, so a figure of odd width goes in two transfers for each eight tiles, one of even width in one.
; WAITS: no.
; Entry: the slot's address; the layout is in work RAM. Exit: the frame's count of tiles has gone up.
    %at($C2F75C, $C2F8A6)
MenuFigureTilesSend:
    php
    sep #$30
    lda.b figure_slot_tiles+2
    sta.w block_move_code+2
    rep #$31
    lda.w figure_tiles_word
    asl a
    and.w #$FF00
    adc.w #$8000
    sta.w figure_transfer+2
    tay
    lda.b figure_slot_list
    and.w #$0F00
    lsr a
    lsr a
    lsr a
    sta.w menu_work+2
    ldx.w #$0000
.L1:
    phx
    lda.w menu_work_block,x
    bne .L2
    lda.w #$0000
    sta.w by_address,y
    sta.w by_address+2,y
    sta.w by_address+4,y
    sta.w by_address+6,y
    sta.w by_address+8,y
    sta.w by_address+10,y
    sta.w by_address+12,y
    sta.w by_address+14,y
    sta.w by_address+16,y
    sta.w by_address+18,y
    sta.w by_address+20,y
    sta.w by_address+22,y
    sta.w by_address+24,y
    sta.w by_address+26,y
    sta.w by_address+28,y
    sta.w by_address+30,y
    tya
    clc
    adc.w #$0020
    tay
    bra .L4
.L2:
    and.w #$07FF
    asl a
    asl a
    asl a
    asl a
    asl a
    adc.b figure_slot_tiles
    tax
    lda.w #$001F
    jsl MenuBlockMove
    plx
    bit.w menu_work_block,x
    bvc .L5
    phx
    phy
    lda.w #$0020
    sta.w menu_work+6
    sep #$20
.L3:
    dey
    lda.w by_address,y
    tax
    lda.l mirrored_bytes,x
    sta.w by_address,y
    dec.w menu_work+6
    bne .L3
    ply
    rep #$20
.L4:
    plx
.L5:
    inx
    inx
    cpx.w menu_work+2
    bcs .L6
    jmp.w .L1
.L6:
    lda.b figure_slot_first_tile
    and.w #$01FF
    asl a
    asl a
    asl a
    asl a
    ora.w #$4000
    sta.w figure_transfer
    stz.w figure_transfer+5
    sep #$20
    lda.b #$7E
    sta.w figure_transfer+4
    inc.w figure_transfer+6
    lda.b figure_slot_width
    sta.w menu_work
    clc
    adc.w figure_tiles_sent
    sta.w figure_tiles_sent
    lda.b figure_slot_width
    and.b #$01
    bne .L8
    bra .L9
.L7:
    lda.w figure_transfer
    clc
    adc.b #$80
    sta.w figure_transfer
    lda.b #$00
    adc.w figure_transfer+1
    and.b #$FE
    sta.w figure_transfer+1
    inc.w figure_transfer+3
.L8:
    ldx.w #$9A88
    jsr.w MenuQueueTransferFromRam
    inc.w figure_transfer+1
    inc.w figure_transfer+3
    ldx.w #$9A88
    jsr.w MenuQueueTransferFromRam
    dec.w menu_work
    bne .L7
    plp
    rts
.L9:
    lda.b figure_slot_width
    asl a
    sta.w figure_transfer+6
    ldx.w #$9A88
    jsr.w MenuQueueTransferFromRam
    plp
    rts

; @routine C2:F871 MenuFigureDraw
; WHAT IT DOES: Puts a figure's sprites into the list of sprites.
; HOW: Four sprites for each step of the width, from the slot's own first sprite on. Each stands where the
; slot is, moved by the common offset and by its own pair of bytes. A place across that is past the screen's
; right or left edge gets its ninth bit in the second table. The tiles go up by two, and after eight sprites
; by another row.
; WAITS: no.
; Entry: the slot's address. Exit: nothing.
    %at($C2F871, $C2F9BB)
MenuFigureDraw:
    php
    rep #$20
    tdc
    lsr a
    lsr a
    sep #$30
    tay
    lsr a
    lsr a
    lsr a
    lsr a
    sta.w menu_work+2
    stz.w menu_work+3
    rep #$30
    lda.b figure_slot_width
    and.w #$000F
    asl a
    asl a
    asl a
    sta.w menu_work+4
    stz.w menu_work+8
    lda.b figure_place+1
    adc.w figures_offset_x
    sta.w menu_work+6
    sep #$20
    lsr.w menu_work+7
    ror.w menu_work+7
    ldx.w #$0000
    lda.b #$01
    sta.w menu_work
.L1:
    lda.w menu_work+6
    clc
    adc.b figure_slot_sprite_places,x
    sta.w figure_sprites,y
    ror a
    eor.b figure_slot_sprite_places,x
    eor.w menu_work+7
    bpl .L2
    phy
    ldy.w menu_work+2
    lda.w figure_sprites_high,y
    ora.w menu_work
    sta.w figure_sprites_high,y
    ply
.L2:
    lda.b figure_place
    clc
    adc.b figure_slot_sprite_places+1,x
    clc
    adc.w figures_offset_y
    sta.w figure_sprites+1,y
    rep #$21
    lda.w menu_work+8
    adc.b figure_slot_first_tile
    sta.w figure_sprites+2,y
    rep #$21
    tya
    adc.w #$0004
    tay
    sep #$20
    lda.w menu_work+8
    ora.b #$10
    inc a
    inc a
    and.b #$EF
    sta.w menu_work+8
    asl.w menu_work
    asl.w menu_work
    inx
    inx
    cpx.w menu_work+4
    bcc .L1
    plp
    rts

; The jump table of MenuFigureMovement.
    %at($C2F6D8, $C2F822)
MenuFigureDirectionTable:
    dw lo16(MenuFigureDirectionFirst)
    dw lo16(MenuFigureDirectionSecond)
    dw lo16(MenuFigureDirectionThird)
    dw lo16(MenuFigureDirectionFourth)
