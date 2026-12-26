; Back from a battle to the map: the ways a lost or broken off battle ends, the fighters' places on the
; map, and the followers coming together again.

; @routine C0:0283 FieldReturnFromBattle
; WHAT IT DOES: Goes on with the field after a battle. A lost battle is the end of the game unless the
; script allows it; a battle broken off sends the party back to where it entered the place; otherwise all
; go on where they fought.
; HOW: Takes the field's work RAM back and looks at the battle's result. In the usual case the fighters
; are put on the map where the battle left them, tiles and scripts are unpacked again, the place's script
; and the treasure marks are redone, the window graphics are sent, and the followers gather. A bug: for a
; battle broken off the flags are tested against a byte of work RAM where a constant was surely meant.
; WAITS: a button after a lost battle, and the vertical blank while frames pass. After a lost or broken
; off battle it does not come back.
; Entry: nothing. Exit: nothing.
    %at($C00283, $C00283)
FieldReturnFromBattle:
    jsr.w SpriteFirstFourHide
    jsr.w FieldTakeBackMemory
    lda.l battle_result
    beq .L1
    dec a
    beq .L2
    dec a
    beq .L6
.L1:
    brl .L9
.L2:
    lda.l battle_options
    bit.b #$20
    bne .L9
.L3:
    lda.w action_pressed
    bne .L4
    lda.w pad_pressed
    bne .L4
    jsr.w FieldStandStillFrame
    bra .L3
.L4:
    lda.b field_brightness
    beq .L5
    bmi .L5
    dec.b field_brightness
    jsr.w MapWalkAndScroll
    jsl FieldMoveColoursEntry
    jsr.w FieldWaitForBlank
    bra .L4
.L5:
    jsr.w FieldDarkenScreen
    ldx.w #$06FF
    txs
    brl FieldStartGame
.L6:
    lda.l battle_options
    bit.w stray_battle_flag_mask
    bne .L9
.L7:
    lda.b field_brightness
    beq .L8
    bmi .L8
    dec.b field_brightness
    jsr.w MapWalkAndScroll
    jsl FieldMoveColoursEntry
    jsr.w FieldWaitForBlank
    bra .L7
.L8:
    jsr.w FieldDarkenScreen
    lda.b last_entry_x
    sta.b arrival_column
    lda.b last_entry_y
    sta.b arrival_row
    lda.b last_entry_facing
    sta.b entry_facing
    ldx.b last_entry_place
    stx.b place_number
    ldx.w #$06FF
    txs
    brl FieldRunPlace
.L9:
    ldx.w #$0900
    stx.b sprite_group_end_second
    ldx.w #$0770
    stx.b sprite_group_end_third
    ldx.w #$08A0
    stx.b sprite_group_ends
    jsr.w FieldPlaceFighters
    jsr.w MapLayersLoad
    jsr.w FieldStandStillFrame
    jsl FieldMakeWindowFrame
    lda.b #$09
    tsb.b window_uploads_wanted
    jsr.w FieldLoadTileSet
    jsr.w FieldStandStillFrame
    jsr.w FieldLoadTileSet3
    jsr.w EventLoadScript
    jsr.w EventRunPlaceScript
    phd
    rep #$20
    lda.w #$1D00
    tcd
    sep #$20
    jsr.w MapTreasuresPlane
    pld
    jsr.w FieldStandStillFrame
    jsl FieldMakeLetterMap
    lda.b #$02
    tsb.b window_uploads_wanted

; @routine C0:034B FieldGatherParty
; WHAT IT DOES: Lets the followers come back to the leader after a battle.
; HOW: Each follower's object is given the game's own script for it, and the state says how many are on
; their way. With no follower the player has control at once. The battle's flags can say that the party
; stays as it stands. The followers' places on the leader's trail start from his own.
; WAITS: the vertical blank of one frame.
; Entry: nothing. Exit: nothing.
    %at($C0034B, $C0034B)
FieldGatherParty:
    lda.l battle_options
    bit.b #$80
    bne .L1
    sep #$10
    lda.b second_member_object
    bpl .L2
    lda.b #$01
    sta.b player_control
.L1:
    lda.b #$03
    sta.l party_gathering
    rep #$10
    brl FieldStandStillFrame
.L2:
    sta.b talk_object
    jsr.w EventStartGathering
    lda.b third_member_object
    bpl .L3
    lda.b #$02
    sta.l party_gathering
    bra .L4
.L3:
    sta.b talk_object
    jsr.w EventStartGathering
    lda.b #$01
    sta.l party_gathering
.L4:
    lda.b trail_leader_place
    sta.b trail_second_place
    sta.b trail_third_place
    rep #$10
    brl FieldStandStillFrame

; @routine C0:0715 FieldPlaceFighters
; WHAT IT DOES: Puts everybody who took part in a battle on the map where the battle left them.
; HOW: Enemies first, then the party, then a new sprite list. After a lost battle that is allowed the
; party's pictures are held at the frames the battle left them.
; WAITS: no.
; Entry: the battle's lists of places, in work RAM. Exit: nothing.
    %at($C00715, $C00715)
FieldPlaceFighters:
    sep #$10
    lda.w view_left
    lsr a
    sta.b way_from_column
    lda.w view_top
    lsr a
    sta.b way_from_row
    jsr.w FieldPlaceEnemies
    jsr.w FieldPlaceParty
    rep #$10
    jsr.w SpriteListBuild
    lda.l battle_result
    beq .L1
    dec a
    beq .L2
.L1:
    rts
.L2:
    tdc
    xba
    lda.b leader_object
    bmi .L3
    tay
    lda.b #$03
    sta.w object_animation_kind,y
    lda.w object_pose,y
    sta.w object_fixed_pose,y
.L3:
    lda.b second_member_object
    bmi .L4
    tay
    lda.b #$03
    sta.w object_animation_kind,y
    lda.w object_pose,y
    sta.w object_fixed_pose,y
.L4:
    lda.b third_member_object
    bmi .L5
    tay
    lda.b #$03
    sta.w object_animation_kind,y
    lda.w object_pose,y
    sta.w object_fixed_pose,y
.L5:
    rts

; @routine C0:076B FieldPlaceEnemies
; WHAT IT DOES: Puts the battle's enemies back on the map.
; HOW: The list of objects made before the battle has one entry for each of its eight slots; the empty
; ones are passed over.
; WAITS: no.
; Entry: the view's corner in map tiles, in work RAM. Exit: nothing.
    %at($C0076B, $C0076B)
FieldPlaceEnemies:
    lda.b battle_slot_objects
    bmi .L1
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects
    ldx.b #$00
    jsr.w FieldPlaceEnemy
.L1:
    lda.b battle_slot_objects+1
    bmi .L2
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+1
    ldx.b #$0C
    jsr.w FieldPlaceEnemy
.L2:
    lda.b battle_slot_objects+2
    bmi .L3
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+2
    ldx.b #$18
    jsr.w FieldPlaceEnemy
.L3:
    lda.b battle_slot_objects+3
    bmi .L4
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+3
    ldx.b #$24
    jsr.w FieldPlaceEnemy
.L4:
    lda.b battle_slot_objects+4
    bmi .L5
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+4
    ldx.b #$30
    jsr.w FieldPlaceEnemy
.L5:
    lda.b battle_slot_objects+5
    bmi .L6
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+5
    ldx.b #$3C
    jsr.w FieldPlaceEnemy
.L6:
    lda.b battle_slot_objects+6
    bmi .L7
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+6
    ldx.b #$48
    jsr.w FieldPlaceEnemy
.L7:
    lda.b battle_slot_objects+7
    bmi .L8
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b battle_slot_objects+7
    ldx.b #$54
    jsr.w FieldPlaceEnemy
.L8:
    rts

; @routine C0:07EC FieldPlaceEnemy
; WHAT IT DOES: Puts one enemy back on the map after a battle, or takes it off when it was beaten.
; HOW: A record without flags is a beaten enemy: its script is switched off, its palette is given back
; and it no longer counts for battles. For the others the position on the map is worked out from that on
; the screen, and the object enters the list of its row again.
; WAITS: no.
; Entry: a: the object; x: the offset of its record in the battle's list. Exit: nothing.
    %at($C007EC, $C007EC)
FieldPlaceEnemy:
    tay
    lda.l battle_enemy_records+7,x
    bne .L2
    lda.w object_script_delay,y
    ora.b #$80
    sta.w object_script_delay,y
    lda.w object_drawing_state,y
    bpl .L1
    phx
    phy
    jsr.w ObjectReleasePalette
    ply
    plx
.L1:
    lda.b #$00
    sta.w object_drawing_state,y
    rts
.L2:
    lda.l battle_enemy_records,x
    clc
    adc.b way_from_column
    sta.w object_map_column,y
    lda.l battle_enemy_records+1,x
    clc
    adc.b way_from_row
    sta.w object_map_row,y
    lda.l battle_enemy_records+2,x
    asl a
    asl a
    asl a
    asl a
    sta.w object_map_x,y
    lda.l battle_enemy_records+3,x
    asl a
    asl a
    asl a
    asl a
    sta.w object_map_y,y
    lda.l battle_enemy_records+4,x
    sta.w object_pose,y
    lda.l battle_enemy_records,x
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.l battle_enemy_records+2,x
    ora.b field_scratch_word
    sta.w object_screen_x,y
    lda.l battle_enemy_records+1,x
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.l battle_enemy_records+3,x
    ora.b field_scratch_word
    sta.w object_screen_y,y
    lda.b #$00
    sta.w object_pose_ticks,y
    sty.b current_object
    jsr.w ObjectRowEnter
    brl ObjectPoseRestore+ver(-65536,-65536)

; @routine C0:0871 FieldPlaceParty
; WHAT IT DOES: Puts the party back on the map where the battle left it.
; HOW: The leader is always there; an empty slot of a follower is passed over.
; WAITS: no.
; Entry: the view's corner in map tiles, in work RAM. Exit: nothing.
    %at($C00871, $C00871)
FieldPlaceParty:
    lda.b leader_object
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b leader_object
    ldx.b #$00
    jsr.w FieldPlacePartyMember
    lda.b second_member_object
    bmi .L1
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b second_member_object
    ldx.b #$05
    jsr.w FieldPlacePartyMember
.L1:
    lda.b third_member_object
    bmi .L2
    sta.b current_object
    jsr.w ObjectRowLeave
    lda.b third_member_object
    ldx.b #$0A
    jsr.w FieldPlacePartyMember
.L2:
    rts

; @routine C0:08A0 FieldPlacePartyMember
; WHAT IT DOES: Puts one of the party on the map where the battle left him.
; HOW: The position on the map is worked out from that on the screen, and the object enters the list of
; its row again.
; WAITS: no.
; Entry: a: the object; x: the offset of the record in the battle's list. Exit: nothing.
    %at($C008A0, $C008A0)
FieldPlacePartyMember:
    tay
    lda.l battle_party_places,x
    clc
    adc.b way_from_column
    sta.w object_map_column,y
    lda.l battle_party_places+1,x
    clc
    adc.b way_from_row
    sta.w object_map_row,y
    lda.l battle_party_places+2,x
    asl a
    asl a
    asl a
    asl a
    sta.w object_map_x,y
    lda.l battle_party_places+3,x
    asl a
    asl a
    asl a
    asl a
    sta.w object_map_y,y
    lda.l battle_party_places+4,x
    sta.w object_pose,y
    lda.l battle_party_places,x
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.l battle_party_places+2,x
    ora.b field_scratch_word
    sta.w object_screen_x,y
    lda.l battle_party_places+1,x
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    lda.l battle_party_places+3,x
    ora.b field_scratch_word
    sta.w object_screen_y,y
    lda.b #$00
    sta.w object_pose_ticks,y
    sty.b current_object
    jsr.w ObjectRowEnter
    brl ObjectPoseRestore+ver(-65536,-65536)
