; The player's way out of the map for a while: the pause, the menu and the exchange of party members, and
; what the field puts aside before a menu and takes back after it.

; @routine C0:011B FieldLeaveForMenu
; WHAT IT DOES: Puts everything aside that a menu would spoil.
; HOW: An open window is closed and will be opened again from its first step. The field's memory is
; copied away, the leader's tile and facing are kept for a saved game, and the party's positions, sprite
; attributes and places on the leader's trail go to a second store, for the case that the party is
; another one afterwards. So do the places the followers' own scripts walk to, which lie among the
; scripts.
; WAITS: no.
; Entry: nothing. Exit: x is 6 and the carry set, as the loop over the party leaves them.
    %at($C0011B, $C0011B)
FieldLeaveForMenu:
    lda.b dialogue_step
    beq .L1
    lda.b #$01
    sta.b dialogue_step
    lda.b #$00
    sta.b dialogue_window_place
    stz.b dialogue_window_open_lines
.L1:
    jsr.w FieldKeepMemory
    ldy.b leader_object
    lda.w object_map_column,y
    sta.b arrival_column
    lda.w object_map_row,y
    sta.b arrival_row
    lda.w object_facing,y
    sta.b entry_facing
    ldx.w #$0000
.L2:
    tdc
    xba
    lda.b leader_object,x
    bmi .L3
    tay
    rep #$20
    lda.w object_map_x,y
    sta.l party_kept_x,x
    lda.w object_map_y,y
    sta.l party_kept_y,x
    lda.w object_upper_depth,y
    sta.l party_kept_depth,x
    sep #$20
.L3:
    inx
    inx
    cpx.w #$0006
    bne .L2
    lda.b trail_leader_place
    sta.l trail_places_kept
    lda.b trail_second_place
    sta.l trail_places_kept+1
    lda.b trail_third_place
    sta.l trail_places_kept+2
    rep #$20
    lda.l leader_walk_goal
    sta.l follower_words_kept
    lda.l second_walk_goal
    sta.l follower_words_kept+2
    lda.l third_walk_goal
    sta.l follower_words_kept+4
    lda.l follower_word_four
    sta.l follower_words_kept+6
    sep #$20
    lda.w bg3_waves
    sta.l waves_kept
    rts

; @routine C0:01A5 FieldComeBackFromMenu
; WHAT IT DOES: Loads the place again after a menu and takes back what was put aside.
; HOW: The field's memory comes back first, then the place's graphics, palettes, map and scripts are
; loaded as at the start, without its record and music. The followers' own scripts get their walking
; targets again, the place's own script runs, and one more object with a picture of its own is drawn
; again. If the followers were still on their way to the leader, they are put where he stands and count
; as arrived.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C001A5, $C001A5)
FieldComeBackFromMenu:
    jsr.w FieldTakeBackMemory
    sep #$10
    jsl FieldBuildLineTables
    rep #$10
    jsl FieldSetLineChannels
    ldx.w #$0900
    stx.b sprite_group_end_second
    ldx.w #$0770
    stx.b sprite_group_end_third
    ldx.w #$08A0
    stx.b sprite_group_ends
    jsr.w FieldLoadTileGraphics
    jsr.w MapLoadLayer3Tiles
    jsr.w MapLoadColours
    jsr.w MapClearLayerState
    jsr.w MapLayersLoad
    jsr.w FieldLoadTileSet
    jsr.w FieldLoadTileSet3
    jsr.w EventLoadScript
    rep #$20
    lda.l follower_words_kept
    sta.l leader_walk_goal
    lda.l follower_words_kept+2
    sta.l second_walk_goal
    lda.l follower_words_kept+4
    sta.l third_walk_goal
    lda.l follower_words_kept+6
    sta.l follower_word_four
    sep #$20
    lda.l waves_kept
    sta.w bg3_waves
    jsr.w EventRunPlaceScript
    tdc
    xba
    lda.b large_picture_object
    bmi .L1
    tax
    stx.b current_object
    jsr.w ObjectPoseMake24
.L1:
    lda.l party_gathering
    beq .L2
    cmp.b #$03
    bcs .L2
    rep #$20
    ldx.b leader_object
    lda.w object_map_x,x
    ldx.b second_member_object
    sta.w object_map_x,x
    ldx.b third_member_object
    sta.w object_map_x,x
    ldx.b leader_object
    lda.w object_map_y,x
    ldx.b second_member_object
    sta.w object_map_y,x
    ldx.b third_member_object
    sta.w object_map_y,x
    sep #$20
    lda.b #$01
    sta.b player_control
    lda.b #$03
    sta.l party_gathering
.L2:
    rts

; @routine C0:0905 FieldTakeBackMemory
; WHAT IT DOES: Takes the field's objects and settings back after another program has used their memory.
; HOW: Copies $14E0 bytes from bank $7F to $0920 on.
; WAITS: no.
; Entry: nothing. Exit: y: the address behind the last byte written.
    %at($C00905, $C00905)
FieldTakeBackMemory:
    ldy.w #$0920
    ldx.w #$2000
    rep #$20
    lda.w #$14DF
    phb
    mvn $00,$7F
    plb
    sep #$20
    rts

; @routine C0:0918 FieldKeepMemory
; WHAT IT DOES: Puts the field's objects and settings aside before another program uses their memory.
; HOW: Copies $14E0 bytes from $0920 on to bank $7F, over the place's scripts, which are unpacked again
; later.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C00918, $C00918)
FieldKeepMemory:
    ldx.w #$0920
    ldy.w #$2000
    rep #$20
    lda.w #$14DF
    phb
    mvn $7F,$00
    plb
    sep #$20
    rts

; @routine C0:18D9 FieldCheckMenuButtons
; WHAT IT DOES: Looks at the buttons that lead away from the map: START pauses, one button goes to the
; exchange of party members, one to the menu. While a window asks for a choice the pad moves its cursor
; instead.
; HOW: Pause and menu need the player to have control. The menu button does nothing during a choice or
; when menus are forbidden. The picture fades out, the main menu runs, and then the place is loaded and
; shown again.
; WAITS: in the pause, until START is pressed; for the menu, the vertical blank while the picture fades
; and all the time the menu is open.
; Entry: nothing. Exit: nothing.
    %at($C018D9, $C018D9)
FieldCheckMenuButtons:
    lda.w pad_pressed
    bit.b #$01
    beq .L3
    lda.b pause_forbidden
    bne .L3
    lda.b player_control
    beq .L3
    lda.b field_brightness
    sta.b brightness_kept
    lsr a
    sta.b field_brightness
    lda.b #$FF
    sta.w play_time_stopped
.L1:
    jsr.w FieldWaitForBlank
    lda.w pad_pressed
    bit.b #$01
    bne .L2
    lda.b brightness_kept
    lsr a
    sta.b field_brightness
    sep #$10
    jsl FieldBuildLineTables
    stz.b line_table_state
    rep #$10
    bra .L1
.L2:
    lda.b brightness_kept
    sta.b field_brightness
    stz.w play_time_stopped
.L3:
    lda.w action_pressed
    bit.b #$01
    beq .L4
    jsr.w FieldAskExchange
    lda.w action_pressed
.L4:
    bit.b #$40
    bne .L6
    lda.b choice_state
    beq .L5
    jsr.w FieldMoveChoice
.L5:
    rts
.L6:
    lda.b player_control
    bne .L7
    rts
.L7:
    lda.b choice_state
    beq .L8
    rts
.L8:
    lda.b menu_forbidden
    beq .L9
    rts
.L9:
    lda.b #$FF
    sta.w play_time_stopped
    lda.b field_brightness
    beq .L10
    bmi .L10
    dec.b field_brightness
    sep #$10
    jsl FieldBuildLineTables
    rep #$10
    jsr.w FieldWaitForBlank
    bra .L9
.L10:
    jsr.w FieldDarkenScreen
    jsr.w FieldLeaveForMenu
    tdc
    xba
    jsl MenuOpenEntry
    jsr.w FieldDarkenScreen
    jsr.w FieldHookBlank
    jsr.w FieldHookLine
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    jsr.w FieldComeBackFromMenu
    jsr.w FieldTakeNewParty
    jsr.w ObjectSpritesClear
    jsr.w FieldShowAgain
    stz.w play_time_stopped
    rts

; @routine C0:1985 FieldAskExchange
; WHAT IT DOES: The button that opens the exchange of party members. While a window is open it moves the
; window from the top of the screen to the bottom or back instead.
; HOW: The exchange needs the story to have come far enough, the player to have control, no choice in a
; window and menus not forbidden. The picture fades out and the field's memory is put aside.
; WAITS: the vertical blank while the picture fades, and then as the exchange does.
; Entry: nothing. Exit: nothing.
    %at($C01985, $C01985)
FieldAskExchange:
    lda.b dialogue_window_place
    beq .L1
    eor.b #$03
    sta.b dialogue_window_place
    rts
.L1:
    lda.l story_progress
    sec
    sbc.b #$49
    bcs .L2
    rts
.L2:
    lda.b player_control
    bne .L3
    rts
.L3:
    lda.b choice_state
    beq .L4
    rts
.L4:
    lda.b menu_forbidden
    beq .L5
    rts
.L5:
    lda.b #$FF
    sta.w play_time_stopped
    lda.b field_brightness
    beq .L6
    bmi .L6
    dec.b field_brightness
    sep #$10
    jsl FieldBuildLineTables
    rep #$10
    jsr.w FieldWaitForBlank
    bra .L5
.L6:
    jsr.w FieldDarkenScreen
    jsr.w FieldLeaveForMenu

; @routine C0:19C7 FieldOpenExchange
; WHAT IT DOES: Opens the screen where party members are exchanged, then loads the place again and shows
; it with the party as it is now.
; HOW: If a script had asked for the screen, its request is marked as done.
; WAITS: all the time the screen is open, and for the fade in.
; Entry: the screen dark, the field's memory put aside. Exit: nothing.
    %at($C019C7, $C019C7)
FieldOpenExchange:
    ldx.w #$0000
    tdc
    xba
    lda.b #$05
    jsl MenuOpenEntry
    jsr.w FieldDarkenScreen
    jsr.w FieldHookBlank
    jsr.w FieldHookLine
    rep #$20
    lda.w #$0100
    tcd
    sep #$20
    jsr.w FieldComeBackFromMenu
    jsr.w FieldTakeNewParty
    rep #$10
    lda.b field_requests
    bit.b #$40
    beq .L1
    lda.b #$40
    trb.b field_requests
    lda.b #$40
    tsb.b field_requests_done
.L1:
    jsr.w ObjectSpritesClear
    jsr.w FieldShowAgain
    stz.w play_time_stopped
    rts

; @routine C0:1A03 FieldTakeNewParty
; WHAT IT DOES: If the menu has changed who is in the party, starts the characters' objects anew and puts
; the new members where the old ones stood.
; HOW: Compares the three members with the ones the field knows. The start-up script of every character's
; object in the place runs again and decides who is in the party. Then each slot gets the position and
; sprite attributes that were put aside for it, and the three their places on the leader's trail.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C01A03, $C01A03)
FieldTakeNewParty:
    lda.l party_members
    cmp.b known_party
    bne .L1
    lda.l party_members+1
    cmp.b known_party+1
    bne .L1
    lda.l party_members+2
    cmp.b known_party+2
    bne .L1
    rts
.L1:
    stz.b current_object+1
    lda.b character_objects
    bmi .L2
    sta.b current_object
    jsr.w EventRestartObject
.L2:
    lda.b character_objects+1
    bmi .L3
    sta.b current_object
    jsr.w EventRestartObject
.L3:
    lda.b character_objects+2
    bmi .L4
    sta.b current_object
    jsr.w EventRestartObject
.L4:
    lda.b character_objects+4
    bmi .L5
    sta.b current_object
    jsr.w EventRestartObject
.L5:
    lda.b character_objects+3
    bmi .L6
    sta.b current_object
    jsr.w EventRestartObject
.L6:
    lda.b character_objects+5
    bmi .L7
    sta.b current_object
    jsr.w EventRestartObject
.L7:
    lda.b character_objects+6
    bmi .L8
    sta.b current_object
    jsr.w EventRestartObject
.L8:
    lda.l party_members
    sta.b known_party
    lda.l party_members+1
    sta.b known_party+1
    lda.l party_members+2
    sta.b known_party+2
    ldx.w #$0000
.L9:
    tdc
    xba
    lda.b leader_object,x
    bmi .L10
    tay
    rep #$20
    lda.l party_kept_x,x
    sta.w object_map_x,y
    lda.l party_kept_y,x
    sta.w object_map_y,y
    lda.l party_kept_depth,x
    sta.w object_upper_depth,y
    sep #$20
.L10:
    inx
    inx
    cpx.w #$0006
    bne .L9
    lda.l trail_places_kept
    sta.b trail_leader_place
    lda.l trail_places_kept+1
    sta.b trail_second_place
    lda.l trail_places_kept+2
    sta.b trail_third_place
    rts
