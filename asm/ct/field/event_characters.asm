; Event commands that make an object into somebody: one of the party's characters, a person, or an enemy.
; They fetch what the object looks like from the character tables.

; @routine C0:41E4 EventLoadCharacter0
; WHAT IT DOES: Event command $57: the object is the first of the party's seven characters, if that one
; is in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C041E4, $C041E4)
EventLoadCharacter0:
    lda.b current_object
    sta.b character_objects
    lda.b #$00
    bra EventLoadCharacterNumber

; @routine C0:41EC EventLoadCharacter1
; WHAT IT DOES: Event command $5C: the object is the second of the party's seven characters, if that one
; is in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C041EC, $C041EC)
EventLoadCharacter1:
    lda.b current_object
    sta.b character_objects+1
    lda.b #$01
    bra EventLoadCharacterNumber

; @routine C0:41F4 EventLoadCharacter2
; WHAT IT DOES: Event command $62: the object is the third of the party's seven characters, if that one
; is in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C041F4, $C041F4)
EventLoadCharacter2:
    lda.b current_object
    sta.b character_objects+2
    lda.b #$02
    bra EventLoadCharacterNumber

; @routine C0:41FC EventLoadCharacter4
; WHAT IT DOES: Event command $68: the object is the fifth of the party's seven characters, if that one
; is in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C041FC, $C041FC)
EventLoadCharacter4:
    lda.b current_object
    sta.b character_objects+4
    lda.b #$04
    bra EventLoadCharacterNumber

; @routine C0:4204 EventLoadCharacter3
; WHAT IT DOES: Event command $6A: the object is the fourth of the party's seven characters, if that one
; is in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C04204, $C04204)
EventLoadCharacter3:
    lda.b current_object
    sta.b character_objects+3
    lda.b #$03
    bra EventLoadCharacterNumber

; @routine C0:420C EventLoadCharacter5
; WHAT IT DOES: Event command $6C: the object is the sixth of the party's seven characters, if that one
; is in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C0420C, $C0420C)
EventLoadCharacter5:
    lda.b current_object
    sta.b character_objects+5
    lda.b #$05
    bra EventLoadCharacterNumber

; @routine C0:4214 EventLoadCharacter6
; WHAT IT DOES: Event command $6D: the object is the last of the party's seven characters, if that one is
; in the party.
; HOW: Notes the object with the character and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C04214, $C04214)
EventLoadCharacter6:
    lda.b current_object
    sta.b character_objects+6
    lda.b #$06

; @routine C0:421A EventLoadCharacterNumber
; WHAT IT DOES: The common part of the seven commands that each name one character.
; HOW: Keeps the number where the next part looks for it.
; WAITS: no.
; Entry: a = the character, y = the command's last byte. Exit: x = the next command, y = its low byte,
; carry set.
    %at($C0421A, $C0421A)
EventLoadCharacterNumber:
    sta.b field_scratch_word
    bra EventPlaceCharacter

; @routine C0:421E EventLoadCharacter
; WHAT IT DOES: Event command $80: the object is the character whose number is in the command, if that
; one is in the party.
; HOW: Notes the object with the character, if it is one of the seven, and goes on to the common part.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C0421E, $C0421E)
EventLoadCharacter:
    iny
    tyx
    lda.l script_data,x
    sta.b field_scratch_word
    cmp.b #$00
    bne .L1
    lda.b current_object
    sta.b character_objects
    bra EventPlaceCharacter
.L1:
    cmp.b #$01
    bne .L2
    lda.b current_object
    sta.b character_objects+1
    bra EventPlaceCharacter
.L2:
    cmp.b #$02
    bne .L3
    lda.b current_object
    sta.b character_objects+2
    bra EventPlaceCharacter
.L3:
    cmp.b #$03
    bne .L4
    lda.b current_object
    sta.b character_objects+3
    bra EventPlaceCharacter
.L4:
    cmp.b #$04
    bne .L5
    lda.b current_object
    sta.b character_objects+4
    bra EventPlaceCharacter
.L5:
    cmp.b #$05
    bne .L6
    lda.b current_object
    sta.b character_objects+5
    bra EventPlaceCharacter
.L6:
    cmp.b #$06
    bne EventPlaceCharacter
    lda.b current_object
    sta.b character_objects+6

; @routine C0:426A EventPlaceCharacter
; WHAT IT DOES: Makes the object the leader or a follower, if its character is in the party, and else
; takes it out of play.
; HOW: The character's place in the party's list decides. The leader is put on the tile where the party
; came in, with its half tile and facing. A follower gets the leader's position and facing, and the
; followers' trail begins anew. If the followers were to be set up anew since somebody joined, that
; request goes one step on.
; WAITS: no.
; Entry: the character's number in the scratch byte, y = the command's last byte. Exit: x = the next
; command, y = its low byte, carry set.
    %at($C0426A, $C0426A)
EventPlaceCharacter:
    lda.b field_scratch_word
    cmp.l party_members
    bne .L1
    lda.b #$00
    bra .L4
.L1:
    cmp.l party_members+1
    bne .L2
    lda.b #$01
    brl .L8
.L2:
    cmp.l party_members+2
    bne .L3
    lda.b #$02
    brl .L14
.L3:
    lda.b #$80
    ldx.b current_object
    sta.w object_type,x
    lda.b field_scratch_word
    sta.w object_kind,x
    tyx
    inx
    sec
    rts
.L4:
    ldx.b current_object
    sta.w object_type,x
    stz.w object_move_switches,x
    lda.b #$01
    sta.w object_drawing_state,x
    lda.b #$01
    sta.w object_solidity,x
    lda.b field_scratch_word
    sta.w object_kind,x
    stx.b leader_object
    jsr.w EventLoadCharacterLooks
    ldx.b current_object
    lda.b arrival_column
    sta.w object_map_column,x
    lda.b arrival_row
    sta.w object_map_row,x
    stx.w sprite_slot_neighbour
    rep #$20
    lda.w #$0008
    sta.w object_first_tile,x
    lda.w #$0000
    sta.w object_sprite_list,x
    sep #$20
    lda.w object_script_delay,x
    and.b #$80
    ora.b #$01
    sta.w object_script_delay,x
    lda.b entry_facing
    and.b #$03
    sta.w object_facing,x
    lda.b entry_facing
    bit.b #$08
    bne .L5
    lda.b #$FF
    sta.w object_map_y,x
    bra .L6
.L5:
    lda.b #$7F
    sta.w object_map_y,x
.L6:
    lda.b entry_facing
    bit.b #$04
    bne .L7
    lda.b #$80
    sta.w object_map_x,x
    tyx
    sec
    rts
.L7:
    lda.b #$00
    sta.w object_map_x,x
    tyx
    sec
    rts
.L8:
    ldx.b current_object
    sta.w object_type,x
    stz.w object_move_switches,x
    lda.b #$01
    sta.w object_drawing_state,x
    lda.b #$01
    sta.w object_solidity,x
    lda.b field_scratch_word
    sta.w object_kind,x
    stx.b second_member_object
    jsr.w EventLoadCharacterLooks
    ldx.b current_object
    lda.b party_placed_flag
    beq .L9
    lda.b #$02
    sta.b party_placed_flag
    stz.w object_pose_ticks,x
.L9:
    stx.w sprite_slot_owners+2
    rep #$20
    lda.w #$0020
    sta.w object_first_tile,x
    lda.w #$0020
    sta.w object_sprite_list,x
    sep #$20
    lda.w object_script_delay,x
    and.b #$80
    ora.b #$01
    sta.w object_script_delay,x
    stz.b trail_leader_place
    stz.b trail_second_place
    stz.b trail_third_place
    lda.b leader_object
    bmi .L10
    rep #$20
    and.w #$00FF
    tax
    lda.w object_map_x,x
    ldx.b second_member_object
    sta.w object_map_x,x
    ldx.b leader_object
    lda.w object_map_y,x
    ldx.b second_member_object
    sta.w object_map_y,x
    stz.w object_step_x,x
    sep #$20
    ldx.b leader_object
    lda.w object_facing,x
    ldx.b second_member_object
    sta.w object_facing,x
    tyx
    sec
    rts
.L10:
    lda.b arrival_column
    sta.w object_map_column,x
    lda.b arrival_row
    sta.w object_map_row,x
    lda.b entry_facing
    and.b #$03
    sta.w object_facing,x
    lda.b entry_facing
    bit.b #$08
    bne .L11
    lda.b #$FF
    sta.w object_map_y,x
    bra .L12
.L11:
    lda.b #$7F
    sta.w object_map_y,x
.L12:
    lda.b entry_facing
    bit.b #$04
    bne .L13
    lda.b #$80
    sta.w object_map_x,x
    tyx
    sec
    rts
.L13:
    lda.b #$00
    sta.w object_map_x,x
    tyx
    sec
    rts
.L14:
    ldx.b current_object
    sta.w object_type,x
    stz.w object_move_switches,x
    lda.b #$01
    sta.w object_drawing_state,x
    lda.b #$01
    sta.w object_solidity,x
    lda.b field_scratch_word
    sta.w object_kind,x
    stx.b third_member_object
    jsr.w EventLoadCharacterLooks
    ldx.b current_object
    lda.b party_placed_flag
    beq .L15
    lda.b #$02
    sta.b party_placed_flag
    stz.w object_pose_ticks,x
.L15:
    stx.w sprite_slot_owners+3
    rep #$20
    lda.w #$0028
    sta.w object_first_tile,x
    lda.w #$0040
    sta.w object_sprite_list,x
    sep #$20
    lda.w object_script_delay,x
    and.b #$80
    ora.b #$01
    sta.w object_script_delay,x
    stz.b trail_leader_place
    stz.b trail_second_place
    stz.b trail_third_place
    lda.b leader_object
    bmi .L16
    rep #$20
    and.w #$00FF
    tax
    lda.w object_map_x,x
    ldx.b third_member_object
    sta.w object_map_x,x
    ldx.b leader_object
    lda.w object_map_y,x
    ldx.b third_member_object
    sta.w object_map_y,x
    stz.w object_step_x,x
    sep #$20
    ldx.b leader_object
    lda.w object_facing,x
    ldx.b third_member_object
    sta.w object_facing,x
    tyx
    sec
    rts
.L16:
    lda.b arrival_column
    sta.w object_map_column,x
    lda.b arrival_row
    sta.w object_map_row,x
    lda.b entry_facing
    and.b #$03
    sta.w object_facing,x
    lda.b entry_facing
    bit.b #$08
    bne .L17
    lda.b #$FF
    sta.w object_map_y,x
    bra .L18
.L17:
    lda.b #$7F
    sta.w object_map_y,x
.L18:
    lda.b entry_facing
    bit.b #$04
    bne .L19
    lda.b #$80
    sta.w object_map_x,x
    tyx
    sec
    rts
.L19:
    lda.b #$00
    sta.w object_map_x,x
    tyx
    sec
    rts

; @routine C0:4476 EventLoadCharacterApart
; WHAT IT DOES: Event command $81: the object is one of the party's seven characters, whether in the
; party or not, but acts apart from it.
; HOW: Sets the type for that and fetches the looks.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = its low byte, carry set.
    %at($C04476, $C04476)
EventLoadCharacterApart:
    lda.b #$03
    ldx.b current_object
    sta.w object_type,x
    lda.b #$01
    sta.w object_solidity,x
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_kind,x

; @routine C0:448D EventLoadCharacterLooks
; WHAT IT DOES: Fetches what one of the party's characters looks like: graphics, palette, tiles and
; animations.
; HOW: The character's record has five numbers, each for a table of its own. The graphics stay in the
; ROM. The object starts with its first animation, facing down, in front of the same layers with both
; halves.
; WAITS: no.
; Entry: a = the character, y = the command's last byte. Exit: x and y = the next command, carry set.
    %at($C0448D, $C0448D)
EventLoadCharacterLooks:
    sta.w WRMPYA
    iny
    lda.b #$05
    sta.w WRMPYB
    sty.b script_position_kept
    nop
    nop
    nop
    ldx.w RDMPYL
    stx.b looks_record_at
    lda.l character_looks+1,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_layouts_list_at],y
    ldx.b current_object
    sta.w object_poses_address,x
    sep #$20
    iny
    iny
    lda.b [figure_layouts_list_at],y
    sta.w object_poses_bank,x
    ldx.b looks_record_at
    lda.l character_looks+2,x
    sta.w WRMPYA
    lda.b #$18
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.w #$0000
    ldx.b current_object
    sta.w object_colours_address,x
    sep #$20
    ldx.b looks_record_at
    lda.l character_looks+3,x
    rep #$20
    and.w #$00FF
    asl a
    tay
    iny
    iny
    lda.b [figure_movements_list_at],y
    sec
    dey
    dey
    sbc.b [figure_movements_list_at],y
    lsr a
    lsr a
    ldx.b current_object
    sta.w object_facing_list_size,x
    lda.b [figure_movements_list_at],y
    sta.w object_pose_lists,x
    lda.b [figure_durations_list_at],y
    sta.w object_pose_times,x
    sep #$20
    ldx.b looks_record_at
    lda.l character_looks+4,x
    ldx.b current_object
    sta.w object_size,x
    ldx.b looks_record_at
    lda.l character_looks,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_tiles_list_at],y
    ldx.b current_object
    sta.w object_tiles_address,x
    sep #$20
    iny
    iny
    lda.b [figure_tiles_list_at],y
    sta.w object_tiles_bank,x
    rep #$20
    lda.w #$2020
    sta.w object_upper_depth,x
    sep #$20
    lda.b #$00
    sta.w object_animation,x
    lda.b #$00
    sta.w object_animation_step,x
    lda.b #$01
    sta.w object_facing,x
    ldy.b script_position_kept
    tyx
    sec
    rts

; @routine C0:4557 EventBeginLoading
; WHAT IT DOES: The beginning that the commands for people and for enemies share.
; HOW: Sets the object's type and number, gives the number to the multiplier for the record to come, and
; sets the graphics to where the next unpacked ones will lie. The object starts with its first animation,
; facing down.
; WAITS: no.
; Entry: a = the type, y = the command. Exit: the place after the command's number.
    %at($C04557, $C04557)
EventBeginLoading:
    ldx.b current_object
    sta.w object_type,x
    iny
    tyx
    lda.l script_data,x
    ldx.b current_object
    sta.w object_kind,x
    sta.w WRMPYA
    rep #$20
    lda.b enemy_tiles_free_place
    sta.w object_tiles_address,x
    lda.w #$2020
    sta.w object_upper_depth,x
    sep #$20
    lda.b #$7F
    sta.w object_tiles_bank,x
    lda.b #$01
    sta.w object_facing,x
    lda.b #$00
    sta.w object_animation,x
    lda.b #$00
    sta.w object_animation_step,x
    iny
    clc
    rts

; @routine C0:4590 EventLoadPerson
; WHAT IT DOES: Event command $82: the object is a person or a thing out of the table of those who are
; not enemies.
; HOW: Fetches the looks by the record. If an object of this place uses the same graphics they are
; shared, else they are unpacked behind those of the others. Too much graphics for a place brings up the
; error screen.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it, carry set.
    %at($C04590, $C04590)
EventLoadPerson:
    lda.b #$04
    jsr.w EventBeginLoading
    lda.b #$05
    sta.w WRMPYB
    sty.b script_position_kept
    ldx.b current_object
    lda.b #$01
    sta.w object_solidity,x
    ldx.w RDMPYL
    stx.b looks_record_at
    lda.l person_looks+1,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_layouts_list_at],y
    ldx.b current_object
    sta.w object_poses_address,x
    sep #$20
    iny
    iny
    lda.b [figure_layouts_list_at],y
    sta.w object_poses_bank,x
    ldx.b looks_record_at
    lda.l person_looks+2,x
    sta.w WRMPYA
    lda.b #$18
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.w #$0000
    ldx.b current_object
    sta.w object_colours_address,x
    sep #$20
    ldx.b looks_record_at
    lda.l person_looks+3,x
    rep #$20
    and.w #$00FF
    asl a
    tay
    iny
    iny
    lda.b [figure_movements_list_at],y
    dey
    dey
    sec
    sbc.b [figure_movements_list_at],y
    lsr a
    lsr a
    ldx.b current_object
    sta.w object_facing_list_size,x
    lda.b [figure_movements_list_at],y
    sta.w object_pose_lists,x
    lda.b [figure_durations_list_at],y
    sta.w object_pose_times,x
    sep #$20
    ldx.b looks_record_at
    lda.l person_looks+4,x
    ldx.b current_object
    sta.w object_size,x
    ldx.b looks_record_at
    lda.l person_looks,x
    sta.b field_scratch_place_2
    jsr.w EventFindEnemyGraphics
    bcc .L4
    rep #$20
    and.w #$00FF
    tax
    lda.w object_tiles_address,x
    ldx.b current_object
    sta.w object_tiles_address,x
    sep #$20
    lda.b enemy_tiles_loaded
    cmp.b #$01
    bmi .L1
    beq .L2
    rep #$20
    lda.b enemy_tiles_free_place
    sta.l battle_enemy_records+33
    sep #$20
    bra .L3
.L1:
    rep #$20
    lda.b enemy_tiles_free_place
    sta.l battle_enemy_records+9
    sep #$20
    bra .L3
.L2:
    rep #$20
    lda.b enemy_tiles_free_place
    sta.l battle_enemy_records+21
    sep #$20
.L3:
    inc.b enemy_tiles_loaded
    ldx.b script_position_kept
    sec
    rts
.L4:
    lda.b field_scratch_place_2
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_tiles_list_at],y
    sta.w unpack_source
    lda.b enemy_tiles_free_place
    sta.w unpack_target
    sep #$20
    lda.b enemy_tiles_loaded
    cmp.b #$01
    bmi .L5
    beq .L6
    rep #$20
    lda.b enemy_tiles_free_place
    sta.l battle_enemy_records+33
    sep #$20
    bra .L7
.L5:
    rep #$20
    lda.b enemy_tiles_free_place
    sta.l battle_enemy_records+9
    sep #$20
    bra .L7
.L6:
    rep #$20
    lda.b enemy_tiles_free_place
    sta.l battle_enemy_records+21
    sep #$20
.L7:
    iny
    iny
    lda.b [figure_tiles_list_at],y
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    rep #$20
    lda.w unpacked_size
    clc
    adc.b enemy_tiles_free_place
    sta.b enemy_tiles_free_place
    cmp.w #$8000
    bpl .L8
    sep #$20
    ldx.w #$7C1F
    brl FieldErrorScreen
.L8:
    sep #$20
    inc.b enemy_tiles_loaded
    ldx.b script_position_kept
    sec
    rts

; @routine C0:46DF EventLoadEnemy
; WHAT IT DOES: Event command $83: the object is an enemy, with a place of its own among the sprites.
; HOW: Fetches the looks like the command for people, from records of ten bytes; enemies from $F8 on take
; their graphics straight from the ROM. The command's third byte is the enemy's place in battle: it
; decides which tiles in video memory and which entries in the list of sprites are the object's. With its
; top bit set the enemy gets a type of its own. An enemy whose record has both low flag bits set needs
; one more step to be set up.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the work leaves it, carry set.
    %at($C046DF, $C046DF)
EventLoadEnemy:
    lda.b #$05
    jsr.w EventBeginLoading
    lda.b #$0A
    sta.w WRMPYB
    sty.b script_position_kept
    ldx.b current_object
    lda.b #$01
    sta.w object_solidity,x
    ldx.w RDMPYL
    stx.b looks_record_at
    lda.l enemy_kind_records+1,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_layouts_list_at],y
    ldx.b current_object
    sta.w object_poses_address,x
    sep #$20
    iny
    iny
    lda.b [figure_layouts_list_at],y
    sta.w object_poses_bank,x
    ldx.b looks_record_at
    lda.l enemy_kind_records+2,x
    sta.w WRMPYA
    lda.b #$18
    sta.w WRMPYB
    nop
    nop
    nop
    rep #$20
    lda.w RDMPYL
    clc
    adc.w #$0000
    ldx.b current_object
    sta.w object_colours_address,x
    sep #$20
    ldx.b looks_record_at
    lda.l enemy_kind_records+3,x
    rep #$20
    and.w #$00FF
    asl a
    tay
    iny
    iny
    lda.b [figure_movements_list_at],y
    dey
    dey
    sec
    sbc.b [figure_movements_list_at],y
    lsr a
    lsr a
    ldx.b current_object
    sta.w object_facing_list_size,x
    lda.b [figure_movements_list_at],y
    sta.w object_pose_lists,x
    lda.b [figure_durations_list_at],y
    sta.w object_pose_times,x
    sep #$20
    ldx.b looks_record_at
    lda.l enemy_kind_records+4,x
    ldx.b current_object
    sta.w object_size,x
    ldx.b looks_record_at
    lda.l enemy_kind_records,x
    sta.b field_scratch_place_2
    ldx.b current_object
    lda.w object_kind,x
    cmp.b #$F8
    bcc .L1
    brl .L8
.L1:
    jsr.w EventFindEnemyGraphics
    bcs .L2
    brl .L6
.L2:
    rep #$20
    and.w #$00FF
    tax
    lda.w object_tiles_address,x
    ldx.b current_object
    sta.w object_tiles_address,x
    sep #$20
.L3:
    ldx.b script_position_kept
    lda.l script_data,x
    sta.b field_scratch_e1
    and.b #$7F
    inc a
    sep #$10
    tax
    lda.b current_object
    sta.w sprite_slot_owners,x
    txa
    rep #$20
    and.w #$00FE
    asl a
    asl a
    asl a
    asl a
    sta.b field_scratch_word
    txa
    and.w #$0001
    asl a
    asl a
    asl a
    clc
    adc.b field_scratch_word
    stx.b field_scratch_word
    ldx.b current_object
    sta.w object_first_tile,x
    sep #$20
    lda.b field_scratch_word
    rep #$20
    and.w #$00FF
    asl a
    asl a
    asl a
    asl a
    asl a
    sta.w object_sprite_list,x
    sep #$20
    lda.w object_size,x
    and.b #$03
    cmp.b #$03
    bcc .L4
    ldx.b current_object
    stx.b large_picture_object
    jsr.w ObjectPoseMake24
.L4:
    lda.b field_scratch_e1
    bpl .L5
    lda.b #$06
    ldx.b current_object
    sta.w object_type,x
.L5:
    rep #$10
    ldx.b script_position_kept
    inx
    sec
    rts
.L6:
    lda.b field_scratch_place_2
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_tiles_list_at],y
    sta.w unpack_source
    lda.b enemy_tiles_free_place
    sta.w unpack_target
    sep #$20
    iny
    iny
    lda.b [figure_tiles_list_at],y
    sta.w unpack_source_bank
    lda.b #$7F
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    rep #$20
    lda.w unpacked_size
    clc
    adc.b enemy_tiles_free_place
    sta.b enemy_tiles_free_place
    cmp.w #$8000
    bpl .L7
    sep #$20
    ldx.w #$7C1F
    brl FieldErrorScreen
.L7:
    sep #$20
    brl .L3
.L8:
    lda.b field_scratch_place_2
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    clc
    adc.b field_scratch_word
    adc.b field_scratch_word
    tay
    lda.b [figure_tiles_list_at],y
    ldx.b current_object
    sta.w object_tiles_address,x
    sep #$20
    iny
    iny
    lda.b [figure_tiles_list_at],y
    sta.w object_tiles_bank,x
    brl .L3
