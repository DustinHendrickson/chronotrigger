; The world map's vertical blank: sending sprites, colours, tiles and registers, and waiting for it.

; @routine C2:015E WorldVerticalBlank
; WHAT IT DOES: The world map's vertical blank interrupt. It sends the last frame's
; picture and then does the whole work of the next one: objects, scripts and sprites.
; HOW: Only if the main program or the last interrupt has marked a frame as ready. With
; the screen off, the 128 sprites go out, then the palette if it changed, the copies of
; the registers and the waiting strips of the map. The clock and the pad are read by the
; menus' routine. After the screen is on again the sprite list is emptied, every object
; runs once, and the sprites they asked for are laid out. A frame that takes too long is
; not marked ready, so the next interrupt leaves at once.
; WAITS: no.
; Entry: y as the interrupted program had it; it only goes on to the menus' routine, which
; reads it. Exit: nothing changed for the interrupted program.
    %at($C2015E, $C2015E)
WorldVerticalBlank:
    rep #$30
    pha
    phx
    phy
    phd
    phb
    lda.w #$0000
    tcd
    sep #$20
    pha
    plb
    lda.w RDNMI
    inc.b world_frame_count
    lda.b world_picture_flags
    bit.b #$01
    bne .L1
    jmp.w .L3
.L1:
    lda.b #$80
    sta.w INIDISP
    tdc
    sta.w HDMAEN
    ldx.w #$0000
    stx.w OAMADDL
    stz.w DMAP0
    lda.b #$04
    sta.w BBAD0
    ldx.w #$0700
    stx.w A1T0L
    stz.w A1B0
    ldx.w #$0220
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
    lda.b world_picture_flags
    bit.b #$02
    beq .L2
    tdc
    sta.w CGADD
    sta.w DMAP0
    lda.b #$22
    sta.w BBAD0
    ldx.w #$0920
    stx.w A1T0L
    stz.w A1B0
    ldx.w #$0200
    stx.w DAS0L
    lda.b #$01
    sta.w MDMAEN
.L2:
    stz.b world_picture_flags
    lda.b world_object_y_speed_fraction
    sta.w BGMODE
    lda.b world_mosaic
    sta.w MOSAIC
    lda.b world_object_y_speed
    sta.w BG1HOFS
    lda.b world_layer_1_x_high
    sta.w BG1HOFS
    lda.b world_object_foot_or_limit
    sta.w BG1VOFS
    lda.b world_object_old_way
    sta.w BG1VOFS
    lda.b world_object_tiles_above
    sta.w BG2HOFS
    lda.b world_layer_2_x_high
    sta.w BG2HOFS
    lda.b world_object_way
    sta.w BG2VOFS
    lda.b world_object_plan
    sta.w BG2VOFS
    lda.b world_object_member_or_tiles
    sta.w BG3HOFS
    lda.b world_layer_3_x_high
    sta.w BG3HOFS
    lda.b world_object_target_x
    sta.w BG3VOFS
    lda.b world_layer_3_y_high
    sta.w BG3VOFS
    lda.b world_object_target_y
    sta.w M7A
    lda.b world_matrix_a_high
    sta.w M7A
    lda.b world_object_x_distance_or_tiles
    sta.w M7B
    lda.b world_matrix_b_high
    sta.w M7B
    lda.b world_object_y_distance
    sta.w M7C
    lda.b world_matrix_c_high
    sta.w M7C
    lda.b world_matrix_d_or_command_state
    sta.w M7D
    lda.b world_matrix_d_high
    sta.w M7D
    lda.b world_middle_x_or_object_goal
    sta.w M7X
    lda.b world_object_new_colours
    sta.w M7X
    lda.b world_middle_y
    sta.w M7Y
    lda.b world_object_new_colours_bank
    sta.w M7Y
    lda.b world_window_layers_1_2
    sta.w W12SEL
    lda.b world_window_layers_3_4
    sta.w W34SEL
    lda.b world_window_sprites_colour
    sta.w WOBJSEL
    lda.b world_window_1_left
    sta.w WH0
    lda.b world_window_1_right
    sta.w WH1
    lda.b world_window_2_left
    sta.w WH2
    lda.b world_window_2_right
    sta.w WH3
    lda.b world_window_logic_layers
    sta.w WBGLOG
    lda.b world_window_logic_sprites
    sta.w WOBJLOG
    lda.b world_main_screen
    sta.w TM
    lda.b world_sub_screen
    sta.w TS
    lda.b world_window_main
    sta.w TMW
    lda.b world_window_sub
    sta.w TSW
    lda.b world_colour_maths_where
    sta.w CGWSEL
    lda.b world_colour_maths_layers
    sta.w CGADSUB
    lda.b world_fixed_blue
    ora.b #$80
    sta.w COLDATA
    lda.b world_fixed_green
    ora.b #$40
    sta.w COLDATA
    lda.b world_fixed_red
    ora.b #$20
    sta.w COLDATA
    rep #$20
    lda.l world_lines_upper_1
    sta.l world_line_table_1
    lda.l world_lines_lower_1
    sta.l world_line_table_1+3
    lda.l world_lines_upper_2
    sta.l world_line_table_2
    lda.l world_lines_lower_2
    sta.l world_line_table_2+3
    lda.l world_lines_upper_3
    sta.l world_line_table_3
    lda.l world_lines_lower_3
    sta.l world_line_table_3+3
    lda.l world_lines_upper_4
    sta.l world_line_table_4
    lda.l world_lines_lower_4
    sta.l world_line_table_4+3
    lda.l world_lines_upper_5
    sta.l world_line_table_5
    lda.l world_lines_lower_5
    sta.l world_line_table_5+3
    lda.l world_wave_list
    sta.l world_line_value_entries
    sta.l world_line_value_entries+3
    sta.l world_line_value_entries+6
    sta.l world_line_value_entries+9
    sep #$20
    jsr.w WorldSendTransfers
    jsl MenuReadPadEntry
    lda.b world_object_x_speed
    ora.b world_screen_blank
    sta.w INIDISP
    lda.b world_line_channels
    sta.w HDMAEN
    jsr.w WorldFreeSprites
    stz.b world_sprites_used
    jsr.w WorldClearSprites
    jsr.w WorldRunObjects
    jsr.w WorldLayOutSprites
    lda.b #$01
    tsb.b world_picture_flags
.L3:
    rep #$20
    plb
    pld
    ply
    plx
    pla
    rti

; @routine C2:0345 WorldTimerInterrupt
; WHAT IT DOES: The world map's timer interrupt: nothing. The world map does not use it.
; HOW: Returns from the interrupt.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C20345, $C20345)
WorldTimerInterrupt:
    rti

; @routine C2:0346 WorldWaitFrame
; WHAT IT DOES: Waits until the next vertical blank has been.
; HOW: Watches the counter that every interrupt adds 1 to.
; WAITS: for the vertical blank interrupt.
; Entry: nothing. Exit: nothing.
    %at($C20346, $C20346)
WorldWaitFrame:
    lda.b world_frame_count
.L1:
    cmp.b world_frame_count
    beq .L1
    rts

; @routine C2:034D WorldClearSprites
; WHAT IT DOES: Empties the sprite list before a frame's sprites are laid out.
; HOW: Moves all 128 sprites to line $E0, below the picture, and clears the 32 bytes that
; hold their sizes and ninth place bits. The loop is unrolled by 32 in the original: eight
; neighbours in each quarter of the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2034D, $C2034D)
WorldClearSprites:
    sep #$30
    ldx.b #$60
.L1:
    lda.b #$E0
    sta.w sprite_table+1,x
    sta.w sprite_table+5,x
    sta.w sprite_table+9,x
    sta.w sprite_table+13,x
    sta.w sprite_table+17,x
    sta.w sprite_table+21,x
    sta.w sprite_table+25,x
    sta.w sprite_table+29,x
    sta.w sprite_table+129,x
    sta.w sprite_table+133,x
    sta.w sprite_table+137,x
    sta.w sprite_table+141,x
    sta.w sprite_table+145,x
    sta.w sprite_table+149,x
    sta.w sprite_table+153,x
    sta.w sprite_table+157,x
    sta.w sprite_table+257,x
    sta.w sprite_table+261,x
    sta.w sprite_table+265,x
    sta.w sprite_table+269,x
    sta.w sprite_table+273,x
    sta.w sprite_table+277,x
    sta.w sprite_table+281,x
    sta.w sprite_table+285,x
    sta.w sprite_table+385,x
    sta.w sprite_table+389,x
    sta.w sprite_table+393,x
    sta.w sprite_table+397,x
    sta.w sprite_table+401,x
    sta.w sprite_table+405,x
    sta.w sprite_table+409,x
    sta.w sprite_table+413,x
    txa
    sec
    sbc.b #$20
    tax
    bpl .L1
    rep #$30
    stz.w sprite_high_table
    stz.w sprite_high_table+2
    stz.w sprite_high_table+4
    stz.w sprite_high_table+6
    stz.w sprite_high_table+8
    stz.w sprite_high_table+10
    stz.w sprite_high_table+12
    stz.w sprite_high_table+14
    stz.w sprite_high_table+16
    stz.w sprite_high_table+18
    stz.w sprite_high_table+20
    stz.w sprite_high_table+22
    stz.w sprite_high_table+24
    stz.w sprite_high_table+26
    stz.w sprite_high_table+28
    stz.w sprite_high_table+30
    sep #$20
    rts

; @routine C2:03EF WorldClearTransfers
; WHAT IT DOES: Forgets all waiting transfers to video memory.
; HOW: The list, its length and its lock are cleared, from the end to the start, and the
; buffer for the strips begins anew.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C203EF, $C203EF)
WorldClearTransfers:
    stz.b world_transfers_being_listed
    stz.b world_transfers_end
    ldx.w #$F000
    stx.b world_strip_pointer
    lda.b #$7E
    sta.b world_strip_pointer_bank
    ldx.w #$007F
.L1:
    stz.b world_transfers,x
    dex
    bpl .L1
    rts

; @routine C2:0405 WorldSendTransfers
; WHAT IT DOES: Sends the waiting pieces of tiles and map to video memory.
; HOW: Nothing is sent while a routine is adding to the list (the lock at $5E), or when it
; is empty. Each entry is one DMA of words. Then the list and the strip buffer are empty.
; WAITS: no.
; Entry: in the vertical blank. Exit: nothing.
    %at($C20405, $C20405)
WorldSendTransfers:
    lda.b world_transfers_being_listed
    beq .L1
    rts
.L1:
    lda.b world_transfers_end
    bne .L2
    rts
.L2:
    sep #$10
    ldx.b #$00
.L3:
    rep #$20
    lda.b world_transfers,x
    sta.w A1T0L
    lda.b world_transfers+3,x
    sta.w VMADDL
    lda.b world_transfers+5,x
    sta.w DAS0L
    sep #$20
    lda.b world_transfers+2,x
    sta.w A1B0
    lda.b world_transfers+7,x
    sta.w VMAIN
    lda.b #$18
    sta.w BBAD0
    lda.b #$01
    sta.w DMAP0
    sta.w MDMAEN
    txa
    clc
    adc.b #$08
    tax
    cpx.b world_transfers_end
    bne .L3
    stz.b world_transfers_end
    rep #$10
    ldx.w #$F000
    stx.b world_strip_pointer
    lda.b #$7E
    sta.b world_strip_pointer_bank
    rts

; @routine C2:0454 WorldWaitFrames
; WHAT IT DOES: Waits a number of frames, and keeps the sound going meanwhile.
; HOW: After each vertical blank a sound command that is waiting is handed to the sound
; program's loader; $FF at $1BEC tells the interrupt's routines to leave it alone while it
; is on its way.
; WAITS: for the vertical blank, x times.
; Entry: x, the frames, at least 1. Exit: nothing.
    %at($C20454, $C20454)
WorldWaitFrames:
    phx
    jsr.w WorldWaitFrame
    lda.w world_sound_waiting
    beq .L1
    lda.b #$FF
    sta.w world_sound_waiting
    jsl SoundDoorRequest
    stz.w world_sound_waiting
.L1:
    plx
    dex
    bne WorldWaitFrames
    rts

; @routine C2:046E WorldLoopWaitFrame
; WHAT IT DOES: The main loops' wait for the next frame.
; HOW: A jump to the wait itself.
; WAITS: for the vertical blank interrupt.
; Entry: nothing. Exit: nothing.
    %at($C2046E, $C2046E)
WorldLoopWaitFrame:
    jmp.w WorldWaitFrame
