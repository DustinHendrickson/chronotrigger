; Setting up a place: the field's state at the start, what the place's record says to load, the first
; picture of its map, and the fade in.

; @routine C0:00F4 FieldLoadPlace
; WHAT IT DOES: Loads everything a place needs: its record, music, graphics, palettes, map and scripts.
; HOW: One call for each part, with the screen dark.
; WAITS: no.
; Entry: the place's number, in work RAM. Exit: nothing.
    %at($C000F4, $C000F4)
FieldLoadPlace:
    jsr.w FieldFindRecord
    jsr.w FieldStartMusic
    jsr.w FieldLoadTileGraphics
    jsr.w MapLoadLayer3Tiles
    jsr.w MapLoadColours
    jsr.w MapClearLayerState
    jsr.w MapLayersLoad
    jsr.w FieldLoadTileSet
    jsr.w FieldLoadTileSet3
    jsr.w EventLoadScript
    jsl FieldLoadTileAnimationsEntry
    jsl FieldLoadPaletteAnimationsEntry
    rts

; @routine C0:092B FieldFindRecord
; WHAT IT DOES: Works out where the record of the place lies in the table of places.
; HOW: 14 bytes a place, multiplied by the machine from the low 8 bits of the number; bit 8 adds 256
; records.
; WAITS: no.
; Entry: the place's number, in work RAM. Exit: the record's offset, in work RAM.
    %at($C0092B, $C0092B)
FieldFindRecord:
    lda.b place_number+1
    and.b #$01
    bne .L1
    lda.b place_number
    sta.w WRMPYA
    lda.b #$0E
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    bra .L2
.L1:
    lda.b place_number
    sta.w WRMPYA
    lda.b #$0E
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.w #$0E00
.L2:
    sta.b place_record_offset
    sep #$20
    rts

; @routine C0:0960 FieldLoadTileGraphics
; WHAT IT DOES: Loads the graphics the map's first two layers are drawn with.
; HOW: The place's record names a set of 8 bytes, one for each piece of graphics. Six pieces go one after
; the other to video memory from word $2000 on, $1000 bytes each and the last $0F80; the rest is another
; routine's work. A set of $FF is none.
; WAITS: no.
; Entry: the record's offset, in work RAM. Exit: nothing.
    %at($C00960, $C00960)
FieldLoadTileGraphics:
    ldx.b place_record_offset
    lda.l place_tile_set_number,x
    cmp.b #$FF
    bne .L1
    rts
.L1:
    sta.w WRMPYA
    lda.b #$08
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$30
    lda.w RDMPYL
    clc
    adc.w #$1C00
    sta.b field_list_pointer
    sep #$20
    lda.b #$F6
    sta.b field_list_pointer_bank
    ldx.w #$2000
    stx.b video_copy_place
    ldx.w #$3000
    stx.b video_copy_from
    lda.b #$7E
    sta.b video_copy_bank
    lda.b #$01
    sta.b video_copy_mode
    ldx.w #$1000
    stx.b video_copy_size
    jsr.w MapLoadTiles
    ldx.w #$2800
    stx.b video_copy_place
    inc.b field_list_pointer
    jsr.w MapLoadTiles
    inc.b field_list_pointer
    ldx.w #$3000
    stx.b video_copy_place
    jsr.w MapLoadTiles
    inc.b field_list_pointer
    ldx.w #$3800
    stx.b video_copy_place
    jsr.w MapLoadTiles
    inc.b field_list_pointer
    ldx.w #$4000
    stx.b video_copy_place
    jsr.w MapLoadTiles
    inc.b field_list_pointer
    ldx.w #$4800
    stx.b video_copy_place
    ldx.w #$0F80
    stx.b video_copy_size
    jsr.w MapLoadTiles
    inc.b field_list_pointer
    brl MapLoadMovingTiles

; @routine C0:09DD FieldLoadTileSet
; WHAT IT DOES: Unpacks the set of map tiles of the first two layers: which four small tiles make each
; big one.
; HOW: The record's set number picks a pointer; the packed data goes to $7E:B000. A set of $FF is none.
; WAITS: no.
; Entry: the record's offset, in work RAM. Exit: nothing.
    %at($C009DD, $C009DD)
FieldLoadTileSet:
    ldx.b place_record_offset
    lda.l place_tile_set_number,x
    cmp.b #$FF
    beq .L1
    rep #$30
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l tile_set_addresses,x
    sta.w unpack_source
    lda.w #$B000
    sta.w unpack_target
    sep #$20
    lda.l tile_set_banks,x
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
.L1:
    rts

; @routine C0:0A14 FieldLoadTileSet3
; WHAT IT DOES: Unpacks the set of map tiles of the third layer.
; HOW: The record's number for that layer picks a pointer; the packed data goes to $7E:C000. Nothing is
; done for $FF, or when the place has given its third layer up.
; WAITS: no.
; Entry: the record's offset, in work RAM. Exit: nothing.
    %at($C00A14, $C00A14)
FieldLoadTileSet3:
    lda.b layer_3_given_up
    bne .L1
    ldx.b place_record_offset
    lda.l place_layer_3_set_number,x
    cmp.b #$FF
    beq .L1
    rep #$30
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tax
    lda.l layer_3_set_addresses,x
    sta.w unpack_source
    lda.w #$C000
    sta.w unpack_target
    sep #$20
    lda.l layer_3_set_banks,x
    sta.w unpack_source_bank
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    rts
.L1:
    rts

; @routine C0:0A50 FieldDrawMap
; WHAT IT DOES: Draws the whole visible map for the first time: all its layers go to video memory, with
; the scroll positions that belong to them.
; HOW: Marks the treasures of the place on the map, sets the screen registers and the view, then builds
; each layer's tile map in work RAM and sends it off. A layer that is a still picture is twice as large.
; The third layer is left out where the map has none or it was given up.
; WAITS: no; the screen has to be dark.
; Entry: nothing. Exit: nothing.
    %at($C00A50, $C00A50)
FieldDrawMap:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapTreasuresPlane
    pld
    jsl FieldSetScreenRegisters
    jsr.w MapScreenSettings
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapPlacePicture
    jsr.w MapNothing
    ldx.w #$6000
    stx.w background_map_places
    ldx.w #$6800
    stx.w background_map_places+2
    ldx.w #$7000
    stx.w background_map_places+4
    ldx.w #$7800
    stx.w background_map_places+6
    lda.b #$01
    sta.w bg1_map_size
    sta.w bg2_map_size
    sta.w bg3_map_size
    jsr.w MapDrawLayer1
    pld
    ldx.w background_map_places
    stx.b video_copy_place
    jsr.w MapSendPage
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapDrawLayer2
    pld
    ldx.w background_map_places+2
    stx.b video_copy_place
    lda.w layers_drawn_whole
    bit.b #$02
    beq .L1
    jsr.w MapSendTwoPages
    bra .L2
.L1:
    jsr.w MapSendPage
.L2:
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    lda.w place_layer_settings
    and.b #$01
    beq .L4
    lda.w layer_3_given_up
    bne .L4
    jsr.w MapDrawLayer3
    pld
    ldx.w background_map_places+4
    stx.b video_copy_place
    lda.w layers_drawn_whole
    bit.b #$04
    beq .L3
    jsr.w MapSendTwoPages
    bra .L5
.L3:
    jsr.w MapSendPage
    bra .L5
.L4:
    pld
.L5:
    jsr.w MapDrawRightColumns
    lda.w map_layer_sizes
    beq .L6
    sta.w bg3_map_size
.L6:
    rts

; @routine C0:0B28 FieldStartPicture
; WHAT IT DOES: Turns the picture's machinery on after a map was set up: line tables, vertical blank and
; line interrupts.
; HOW: Fills the tables, builds one frame of them, then waits for a blank before it enables the
; interrupts. The line interrupt is asked for at line $D3.
; WAITS: the vertical blank.
; Entry: nothing. Exit: nothing.
    %at($C00B28, $C00B28)
FieldStartPicture:
    jsl FieldSetLineValues
    sep #$10
    jsl FieldBuildLineTables
    rep #$10
    jsl FieldSetLineChannels
.L1:
    lda.w RDNMI
    bpl .L1
    lda.b #$81
    sta.w NMITIMEN
    rep #$20
    lda.w #$00D3
    sta.w VTIMEL
    sep #$20
    cli
    rts

; @routine C0:0B86 FieldResetState
; WHAT IT DOES: Puts the field's own state back to its starting values before a place is loaded.
; HOW: First keeps the place's number, coordinates and facing, to which the end of a battle can send the
; party back. Then one write after another: screen dark, colour neutral, no window, no screen effect, no
; request, nobody in the party's slots or the characters' slots, control and scrolling allowed, the usual
; sounds for doors, chests and battles, and the pointers to the shared sprite tables.
; WAITS: no.
; Entry: the place's number, coordinates and facing, in work RAM. Exit: nothing.
    %at($C00B86, $C00B86)
FieldResetState:
    ldx.b place_number
    stx.b last_entry_place
    ldx.b arrival_column
    stx.b last_entry_x
    lda.b entry_facing
    sta.b last_entry_facing
    stz.b menu_forbidden
    stz.b pause_forbidden
    stz.b field_requests
    stz.b field_requests_done
    stz.b view_align_step
    stz.b line_interrupt_off
    lda.b #$E0
    sta.b field_fixed_colour
    stz.b field_brightness
    stz.b map_shaking
    lda.b #$02
    sta.w colour_mixing_window
    ldx.w #$0900
    stx.b sprite_group_end_second
    ldx.w #$0770
    stx.b sprite_group_end_third
    ldx.w #$08A0
    stx.b sprite_group_ends
    lda.b #$E4
    sta.b figure_tiles_list_bank
    sta.b figure_layouts_list_bank
    sta.b figure_movements_list_bank
    sta.b figure_durations_list_bank
    lda.b #$01
    sta.b player_control
    sta.b map_scrolling_on
    lda.b #$05
    sta.b script_commands_a_turn
    lda.b #$5F
    sta.b line_effect_channels
    stz.b line_table_state
    stz.b dialogue_window_place
    stz.b dialogue_step
    stz.b speaker_object_high
    stz.b dialogue_list_bank
    stz.b dialogue_place_wanted
    stz.b map_copy_layers
    stz.b layers_to_redraw
    stz.b map_uploads_wanted
    stz.b tile_changes_wanted
    stz.b party_placed_flag
    stz.b layer_3_given_up
    stz.b choice_state
    lda.b #$80
    sta.b choice_line
    stz.b screen_effect
    stz.b field_state_switches
    rep #$20
    stz.b dialogue_list
    lda.l figure_tiles_list
    sta.b figure_tiles_list_at
    lda.l figure_layouts_list
    sta.b figure_layouts_list_at
    lda.l figure_movements_list
    sta.b figure_movements_list_at
    lda.l figure_durations_list
    sta.b figure_durations_list_at
    stz.w script_action_pressed
    lda.w #$0000
    sta.l screen_palettes
    stz.b still_frame_count
    sep #$20
    lda.b #$80
    sta.b leader_object
    sta.b second_member_object
    sta.b third_member_object
    sta.b character_objects
    sta.b character_objects+1
    sta.b character_objects+2
    sta.b character_objects+4
    sta.b character_objects+3
    sta.b character_objects+5
    sta.b character_objects+6
    lda.l party_members
    sta.b known_party
    lda.l party_members+1
    sta.b known_party+1
    lda.l party_members+2
    sta.b known_party+2
    lda.b #$80
    sta.b talk_object
    sta.b large_picture_object
    lda.b #$01
    sta.b leader_height
    lda.b #$53
    sta.b door_sound
    lda.b #$65
    sta.b chest_sound
    lda.b #$45
    sta.b battle_song
    lda.b #$00
    sta.l battle_setup_flags
    lda.b #$00
    sta.w window_setting_bg12
    sta.w window_setting_bg34
    sta.w window_setting_sprites
    sta.w map_layer_sizes
    lda.w play_time_frames
    sta.b field_random_index
    rts

; @routine C0:2824 FieldShowAgain
; WHAT IT DOES: Shows the map again after a menu: builds the picture and fades it in while the objects
; stand still.
; HOW: Raises the brightness by one each frame up to 15. The fade is left out when a flag forbids it; the
; flag is cleared here, and the game's clock runs again.
; WAITS: the vertical blank, once for each step.
; Entry: nothing. Exit: nothing.
    %at($C02824, $C02824)
FieldShowAgain:
    jsr.w FieldBuildPicture
    bne .L2
.L1:
    inc.b field_brightness
    lda.b player_control
    pha
    stz.b player_control
    jsr.w MapWalkAndScroll
    pla
    sta.b player_control
    jsr.w FieldBuildLines
    jsr.w FieldWaitForBlank
    lda.b field_brightness
    cmp.b #$0F
    bmi .L1
.L2:
    stz.b no_fade_in
    stz.w play_time_stopped
    rts

; @routine C0:2848 FieldShowPlace
; WHAT IT DOES: Shows a place that was just entered: builds the picture and fades it in while the objects
; already act.
; HOW: As the fade after a menu, but with a full frame of the objects in each step.
; WAITS: the vertical blank, once for each step.
; Entry: nothing. Exit: nothing.
    %at($C02848, $C02848)
FieldShowPlace:
    jsr.w FieldBuildPicture
    bne .L2
.L1:
    inc.b field_brightness
    lda.b player_control
    pha
    stz.b player_control
    jsr.w MapWalkAndScroll
    pla
    sta.b player_control
    jsr.w FieldRunObjects
    jsr.w FieldWaitForBlank
    lda.b field_brightness
    cmp.b #$0F
    bmi .L1
.L2:
    stz.b no_fade_in
    stz.w play_time_stopped
    rts

; @routine C0:286C FieldBuildPicture
; WHAT IT DOES: Builds the complete picture of the field with the screen still dark: opened doors, map,
; objects' graphics and sprites, window graphics, and the interrupts.
; HOW: One call after another, and then the first frame.
; WAITS: the vertical blank.
; Entry: nothing. Exit: true when the picture is to be faded in, false when a flag forbids it.
    %at($C0286C, $C0286C)
FieldBuildPicture:
    jsr.w FieldReopenDoors
    jsr.w FieldDrawMap
    jsr.w SpriteSlotsFree
    jsr.w ObjectPalettesFree
    jsr.w ObjectTileRoomClear
    jsr.w ObjectListsClear
    jsr.w ObjectStatesClear
    jsr.w ObjectsShowAtStart
    jsr.w WindowLoadFrameTiles
    jsr.w MapLoadWindowColours
    jsl FieldMakeWindowFrame
    jsr.w WindowSendTiles
    jsl FieldMakeLetterMap
    jsr.w WindowSendOtherTiles
    jsr.w FieldLoadSmallSprites
    jsr.w SpriteFirstFourHide
    jsr.w WindowLoadPointerTiles
    jsr.w FieldStartPicture
    jsr.w FieldWaitForBlank
    lda.b no_fade_in
    rts
