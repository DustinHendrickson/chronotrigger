; What an action needs to be seen: which script, pictures, colours and frames belong to it, and the
; start of its script's sixteen parts.

; @routine C1:4310 BattleGfxStartAction
; WHAT IT DOES: Begins the animation of the action that is to be shown.
; HOW: Clears the record of what the action uses and goes on by its kind: nothing, a plain attack, a
; tech, an item. A kind that does not exist counts as nothing.
; WAITS: for the loading, as the routines it calls do.
; Entry: A's high byte. Exit: nothing.
    %at($C14310, $C14395)
BattleGfxStartAction:
    ldx.w #$000F
.L1:
    stz.w look_script,x
    dex
    bpl .L1
    lda.b #$FF
    sta.w look_layer_effect
    lda.w number_records+246
    cmp.b #$04
    bcc .L2
    tdc
.L2:
    asl a
    tax
    jsr.w (BattleGfxActionStart,x)
    rts

; @routine C1:432C BattleGfxStartAttack
; WHAT IT DOES: Begins the animation of a plain attack.
; HOW: For a member of the party the weapon in hand gives the look, and the character the script. Each
; has three of them: for a critical hit, for a blow at somebody he can walk to, and for one from where
; he stands. An enemy's attack is looked up by the enemy's kind, in one of two tables.
; WAITS: for the loading.
; Entry: A's high byte. Exit: nothing.
    %at($C1432C, $C143B1)
BattleGfxStartAttack:
    lda.w number_records+245
    cmp.b #$03
    bcc .L1
    jmp.w .L10
.L1:
    jsl BattleGfxMarkTakenSquares
    jsr.w BattleGfxAimAttacker
    lda.w number_records+245
    tax
    lda.l name_letter_offsets,x
    tax
    lda.w party_equipment,x
    sta.w attack_weapon
    rep #$20
    sta.b gfx_work_1
    asl a
    asl a
    asl a
    asl a
    sec
    sbc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.w action_critical
    bpl .L2
    lda.l weapon_looks+10,x
    sta.w look_pictures
    lda.l weapon_looks+11,x
    sta.w look_pictures_2
    lda.l weapon_looks+12,x
    sta.w look_layouts
    lda.l weapon_looks+13,x
    sta.w look_colours
    lda.l weapon_looks+14,x
    sta.w look_frames
    lda.w number_records+245
    tax
    lda.w party_members,x
    tax
    lda.l critical_scripts,x
    sta.w look_script
    bra .L4
.L2:
    lda.w attack_reach
    bne .L3
    lda.l weapon_looks,x
    sta.w look_pictures
    lda.l weapon_looks+1,x
    sta.w look_pictures_2
    lda.l weapon_looks+2,x
    sta.w look_layouts
    lda.l weapon_looks+3,x
    sta.w look_colours
    lda.l weapon_looks+4,x
    sta.w look_frames
    lda.w number_records+245
    tax
    lda.w party_members,x
    tax
    lda.l attack_scripts_near,x
    sta.w look_script
    bra .L4
.L3:
    lda.l weapon_looks+5,x
    sta.w look_pictures
    lda.l weapon_looks+6,x
    sta.w look_pictures_2
    lda.l weapon_looks+7,x
    sta.w look_layouts
    lda.l weapon_looks+8,x
    sta.w look_colours
    lda.l weapon_looks+9,x
    sta.w look_frames
    lda.w number_records+245
    tax
    lda.w party_members,x
    tax
    lda.l attack_scripts_far,x
    sta.w look_script
    bra .L4
.L4:
    rep #$20
    lda.w look_layouts
    asl a
    tax
    lda.l weapon_layout_pointers,x
    sta.w look_layouts_pointer
    lda.w look_colours
    asl a
    tax
    lda.l weapon_colour_list_pointers,x
    sta.w action_colour_list
    lda.w look_frames
    asl a
    tax
    lda.l weapon_frame_pointers,x
    sta.w look_frames_pointer
    lda.w look_script
    asl a
    tax
    lda.l attack_script_pointers,x
    sta.w look_script_pointer
    tax
    tay
    tdc
    sep #$20
    lda.l party_animation_bank,x
    sta.b gfx_work_1+1
    lda.l party_animation_bank+1,x
    sta.b gfx_work_1
    lda.l party_animation_bank+2,x
    sta.b gfx_work_2+1
    lda.l party_animation_bank+3,x
    sta.b gfx_work_2
    iny
    iny
    iny
    iny
    tyx
.L5:
    tdc
    tay
    rep #$20
.L6:
    asl.b gfx_work_1
    bcc .L8
    lda.w second_script_mark
    bne .L7
    lda.w #$0001
    sta.w script_part_active,y
    phy
    tya
    asl a
    asl a
    tay
    lda.l party_animation_bank,x
    sta.w script_part_pointers,y
    lda.w #$00CE
    sta.w script_part_pointers+2,y
    ply
.L7:
    inx
    inx
.L8:
    iny
    cpy.w #$0010
    bne .L6
    tdc
    sep #$20
    lda.w second_script_mark
    beq .L9
    stz.w second_script_mark
    ldy.b gfx_work_2
    sty.b gfx_work_1
    bra .L5
.L9:
    jmp.w BattleGfxLoadAction
.L10:
    sec
    lda.w number_records+245
    sbc.b #$03
    asl a
    tax
    rep #$20
    lda.w enemy_kinds,x
    asl a
    sta.b gfx_work_1
    asl a
    clc
    adc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.w shown_action_number
    bne .L11
    lda.l enemy_attack_looks,x
    sta.w look_script
    lda.l enemy_attack_looks+1,x
    sta.w look_pictures
    lda.l enemy_attack_looks+2,x
    sta.w look_pictures_2
    lda.l enemy_attack_looks+3,x
    sta.w look_layouts
    lda.l enemy_attack_looks+4,x
    sta.w look_colours
    lda.l enemy_attack_looks+5,x
    sta.w look_frames
    bra .L12
.L11:
    lda.l enemy_second_attack_looks,x
    sta.w look_script
    lda.l enemy_second_attack_looks+1,x
    sta.w look_pictures
    lda.l enemy_second_attack_looks+2,x
    sta.w look_pictures_2
    lda.l enemy_second_attack_looks+3,x
    sta.w look_layouts
    lda.l enemy_second_attack_looks+4,x
    sta.w look_colours
    lda.l enemy_second_attack_looks+5,x
    sta.w look_frames
.L12:
    rep #$20
    lda.w look_layouts
    asl a
    tax
    lda.l effect_layout_pointers,x
    sta.w look_layouts_pointer
    lda.w look_colours
    asl a
    tax
    lda.l enemy_colour_list_pointers,x
    sta.w action_colour_list
    lda.w look_frames
    asl a
    tax
    lda.l enemy_frame_pointers,x
    sta.w look_frames_pointer
    lda.w look_script
    asl a
    tax
    lda.l enemy_attack_script_pointers,x
    sta.w look_script_pointer
    tax
    tay
    tdc
    sep #$20
    lda.l enemy_animation_bank,x
    sta.b gfx_work_1+1
    lda.l enemy_animation_bank+1,x
    sta.b gfx_work_1
    lda.l enemy_animation_bank+2,x
    sta.b gfx_work_2+1
    lda.l enemy_animation_bank+3,x
    sta.b gfx_work_2
    iny
    iny
    iny
    iny
    tyx
.L13:
    tdc
    tay
    rep #$20
.L14:
    asl.b gfx_work_1
    bcc .L16
    lda.w second_script_mark
    bne .L15
    lda.w #$0001
    sta.w script_part_active,y
    phy
    tya
    asl a
    asl a
    tay
    lda.l enemy_animation_bank,x
    sta.w script_part_pointers,y
    lda.w #$00CD
    sta.w script_part_pointers+2,y
    ply
.L15:
    inx
    inx
.L16:
    iny
    cpy.w #$0010
    bne .L14
    tdc
    sep #$20
    lda.w second_script_mark
    beq .L17
    stz.w second_script_mark
    ldy.b gfx_work_2
    sty.b gfx_work_1
    bra .L13
.L17:
    jmp.w BattleGfxLoadAction

; @routine C1:45A0 BattleGfxStartTech
; WHAT IT DOES: Begins the animation of a tech, the party's or an enemy's.
; HOW: The tech's number picks seven bytes: script, pictures, layouts, colours, frames and the effect
; on the layers behind. The two sides have tables of their own.
; WAITS: for the loading.
; Entry: A's high byte. Exit: nothing.
    %at($C145A0, $C14625)
BattleGfxStartTech:
    lda.w number_records+245
    cmp.b #$03
    bcc .L1
    jmp.w .L7
.L1:
    lda.w shown_action_number
    rep #$20
    sta.b gfx_work_1
    asl a
    asl a
    asl a
    sec
    sbc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.l party_tech_looks,x
    sta.w look_script
    lda.l party_tech_looks+1,x
    sta.w look_pictures
    lda.l party_tech_looks+2,x
    sta.w look_pictures_2
    lda.l party_tech_looks+3,x
    sta.w look_layouts
    lda.l party_tech_looks+4,x
    sta.w look_colours
    lda.l party_tech_looks+5,x
    sta.w look_frames
    lda.l party_tech_looks+6,x
    sta.w look_layer_effect
    rep #$20
    lda.w look_layouts
    asl a
    tax
    lda.l effect_layout_pointers,x
    sta.w look_layouts_pointer
    lda.w look_colours
    asl a
    tax
    lda.l party_tech_colour_list_pointers,x
    sta.w action_colour_list
    lda.w look_frames
    asl a
    tax
    lda.l party_tech_frame_pointers,x
    sta.w look_frames_pointer
    lda.w look_script
    asl a
    tax
    lda.l party_tech_script_pointers,x
    sta.w look_script_pointer
    tax
    tay
    tdc
    sep #$20
    lda.l party_animation_bank,x
    sta.b gfx_work_1+1
    lda.l party_animation_bank+1,x
    sta.b gfx_work_1
    lda.l party_animation_bank+2,x
    sta.b gfx_work_2+1
    lda.l party_animation_bank+3,x
    sta.b gfx_work_2
    iny
    iny
    iny
    iny
    tyx
.L2:
    tdc
    tay
    rep #$20
.L3:
    asl.b gfx_work_1
    bcc .L5
    lda.w second_script_mark
    bne .L4
    lda.w #$0001
    sta.w script_part_active,y
    phy
    tya
    asl a
    asl a
    tay
    lda.l party_animation_bank,x
    sta.w script_part_pointers,y
    lda.w #$00CE
    sta.w script_part_pointers+2,y
    ply
.L4:
    inx
    inx
.L5:
    iny
    cpy.w #$0010
    bne .L3
    tdc
    sep #$20
    lda.w second_script_mark
    beq .L6
    stz.w second_script_mark
    ldy.b gfx_work_2
    sty.b gfx_work_1
    bra .L2
.L6:
    jmp.w BattleGfxLoadAction
.L7:
    lda.w shown_action_number
    rep #$20
    sta.b gfx_work_1
    asl a
    asl a
    asl a
    sec
    sbc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.l enemy_tech_looks,x
    sta.w look_script
    lda.l enemy_tech_looks+1,x
    sta.w look_pictures
    lda.l enemy_tech_looks+2,x
    sta.w look_pictures_2
    lda.l enemy_tech_looks+3,x
    sta.w look_layouts
    lda.l enemy_tech_looks+4,x
    sta.w look_colours
    lda.l enemy_tech_looks+5,x
    sta.w look_frames
    lda.l enemy_tech_looks+6,x
    sta.w look_layer_effect
    rep #$20
    lda.w look_layouts
    asl a
    tax
    lda.l effect_layout_pointers,x
    sta.w look_layouts_pointer
    lda.w look_colours
    asl a
    tax
    lda.l enemy_colour_list_pointers,x
    sta.w action_colour_list
    lda.w look_frames
    asl a
    tax
    lda.l enemy_frame_pointers,x
    sta.w look_frames_pointer
    lda.w look_script
    asl a
    tax
    lda.l enemy_tech_script_pointers,x
    sta.w look_script_pointer
    tax
    tay
    tdc
    sep #$20
    lda.l enemy_animation_bank,x
    sta.b gfx_work_1+1
    lda.l enemy_animation_bank+1,x
    sta.b gfx_work_1
    lda.l enemy_animation_bank+2,x
    sta.b gfx_work_2+1
    lda.l enemy_animation_bank+3,x
    sta.b gfx_work_2
    iny
    iny
    iny
    iny
    tyx
.L8:
    tdc
    tay
    rep #$20
.L9:
    asl.b gfx_work_1
    bcc .L11
    lda.w second_script_mark
    bne .L10
    lda.w #$0001
    sta.w script_part_active,y
    phy
    tya
    asl a
    asl a
    tay
    lda.l enemy_animation_bank,x
    sta.w script_part_pointers,y
    lda.w #$00CD
    sta.w script_part_pointers+2,y
    ply
.L10:
    inx
    inx
.L11:
    iny
    cpy.w #$0010
    bne .L9
    tdc
    sep #$20
    lda.w second_script_mark
    beq .L12
    stz.w second_script_mark
    ldy.b gfx_work_2
    sty.b gfx_work_1
    bra .L8
.L12:
    jmp.w BattleGfxLoadAction

; @routine C1:475A BattleGfxStartNothing
; WHAT IT DOES: Stands for an action without an animation.
; HOW: Does nothing.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1475A, $C147DF)
BattleGfxStartNothing:
    rts

; @routine C1:475B BattleGfxStartItem
; WHAT IT DOES: Begins the animation of using an item.
; HOW: As a tech, by the item's number counted from the first item that can be used up.
; WAITS: for the loading.
; Entry: A's high byte. Exit: nothing.
    %at($C1475B, $C147E0)
BattleGfxStartItem:
    sec
    lda.w shown_action_number
    sbc.b #$BC
    rep #$20
    sta.b gfx_work_1
    asl a
    asl a
    asl a
    sec
    sbc.b gfx_work_1
    tax
    tdc
    sep #$20
    lda.l item_looks,x
    sta.w look_script
    lda.l item_looks+1,x
    sta.w look_pictures
    lda.l item_looks+2,x
    sta.w look_pictures_2
    lda.l item_looks+3,x
    sta.w look_layouts
    lda.l item_looks+4,x
    sta.w look_colours
    lda.l item_looks+5,x
    sta.w look_frames
    lda.l item_looks+6,x
    sta.w look_layer_effect
    rep #$20
    lda.w look_layouts
    asl a
    tax
    lda.l effect_layout_pointers,x
    sta.w look_layouts_pointer
    lda.w look_colours
    asl a
    tax
    lda.l item_colour_list_pointers,x
    sta.w action_colour_list
    lda.w look_frames
    asl a
    tax
    lda.l party_tech_frame_pointers,x
    sta.w look_frames_pointer
    lda.w look_script
    asl a
    tax
    lda.l item_script_pointers,x
    sta.w look_script_pointer
    tax
    tay
    tdc
    sep #$20
    lda.l party_animation_bank,x
    sta.b gfx_work_1+1
    lda.l party_animation_bank+1,x
    sta.b gfx_work_1
    lda.l party_animation_bank+2,x
    sta.b gfx_work_2+1
    lda.l party_animation_bank+3,x
    sta.b gfx_work_2
    iny
    iny
    iny
    iny
    tyx
.L1:
    tdc
    tay
    rep #$20
.L2:
    asl.b gfx_work_1
    bcc .L4
    lda.w second_script_mark
    bne .L3
    lda.w #$0001
    sta.w script_part_active,y
    phy
    tya
    asl a
    asl a
    tay
    lda.l party_animation_bank,x
    sta.w script_part_pointers,y
    lda.w #$00CE
    sta.w script_part_pointers+2,y
    ply
.L3:
    inx
    inx
.L4:
    iny
    cpy.w #$0010
    bne .L2
    tdc
    sep #$20
    lda.w second_script_mark
    beq BattleGfxLoadAction
    stz.w second_script_mark
    ldy.b gfx_work_2
    sty.b gfx_work_1
    bra .L1

; @routine C1:4833 BattleGfxLoadAction
; WHAT IT DOES: Loads what the animation shows: the pictures of its sprites, its effect on the layers
; behind, the frames, and how each picture is put together from sprites.
; HOW: A piece at a time, with a frame's display work between, so that the battle goes on moving. The
; layouts are packed; they are unpacked to the working buffer, ended with two zeros, and turned into
; sprites by eight calls, which make room for 32 of them. Sixteen more, of a single sprite each, are
; the same for every action and follow behind. The effect on the layers is left out for the second set
; of scripts, except for one act.
; WAITS: at least twelve frames.
; Entry: A's high byte. Exit: nothing.
    %at($C14833, $C148B8)
BattleGfxLoadAction:
    lda.w look_pictures
    jsl BattleGfxFourSpriteSetsEntry
    lda.w look_pictures_2
    jsl BattleGfxTwoSpriteSetsEntry
    jsr.w BattleGfxWaitFrame
    lda.w shown_action_number
    cmp.b #$37
    beq .L1
    lda.w action_script_flags
    bne .L2
.L1:
    lda.w look_layer_effect
    cmp.b #$FF
    beq .L2
    jsl BattleGfxScreenEffectEntry
.L2:
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxMenuAndEffectStep
    jsr.w BattleGfxFindFrameLists
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxMenuAndEffectStep
    ldx.w look_layouts_pointer
    stx.w unpack_source
    lda.b #$D1
    sta.w unpack_source_bank
    ldx.w #$2D00
    stx.w unpack_target
    lda.b #$7E
    sta.w unpack_target_bank
    jsl SystemUnpackDataEntry
    ldx.w unpacked_size
    stz.w effect_tile_buffer,x
    stz.w effect_tile_buffer+1,x
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxMenuAndEffectStep
    tdc
    tax
    stx.w layout_number
    stx.w layout_from
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    jsr.w BattleGfxBuildLayouts
    tdc
    tax
    tay
    sty.b gfx_work_1
.L3:
    lda.b gfx_work_1
    jsr.w BattleGfxTimes8
    tay
    tdc
    sta.w single_sprite_layouts,y
    sta.w single_sprite_layouts+1,y
    lda.l single_sprite_records,x
    sta.w single_sprite_layouts+2,y
    lda.l single_sprite_records+1,x
    ora.w sprite_priority_bits
    sta.w single_sprite_layouts+3,y
    ldy.b gfx_work_1
    lda.b #$01
    sta.w layout_sprite_counts+32,y
    inx
    inx
    inx
    inx
    inx
    inx
    inc.b gfx_work_1
    lda.b gfx_work_1
    cmp.b #$10
    bne .L3
    rts

; @routine C1:48EC BattleGfxFindFrameLists
; WHAT IT DOES: Finds the sixteen lists of frames that an animation's sprites can play.
; HOW: The lists follow one another, four bytes a step. The top three bits of a step are marks: one
; ends the list, one ends it and lets it start over, and one stands in the middle of a list. Kept are
; where each list begins and the number of the step with the middle mark, or 0.
; WAITS: no.
; Entry: nothing. Exit: A's high byte zero.
    %at($C148EC, $C14971)
BattleGfxFindFrameLists:
    ldx.w look_frames_pointer
    stx.w frame_lists
    tdc
    tay
    sty.b gfx_work_1
    sty.b gfx_work_2
.L1:
    lda.l party_animation_bank,x
    and.b #$E0
    beq .L4
    bmi .L3
    and.b #$40
    bne .L2
    lda.b gfx_work_2
    tay
    tdc
    sta.w frame_list_marks,y
    bra .L3
.L2:
    inx
    inx
    inx
    inx
    inc.b gfx_work_1
    lda.b gfx_work_2
    tay
    lda.b gfx_work_1
    sta.w frame_list_marks,y
    stz.b gfx_work_1
    bra .L1
.L3:
    inx
    inx
    inx
    inx
    inc.b gfx_work_2
    lda.b gfx_work_2
    cmp.b #$10
    beq .L5
    asl a
    tay
    rep #$20
    txa
    sta.w frame_lists,y
    tdc
    sep #$20
    stz.b gfx_work_1
.L4:
    inx
    inx
    inx
    inx
    inc.b gfx_work_1
    bra .L1
.L5:
    rts

; @routine C1:4943 BattleGfxBuildLayouts
; WHAT IT DOES: Turns up to four of the unpacked layouts into lists of sprites.
; HOW: A layout begins with a byte whose low half is the number of rows; then comes a byte for each
; row whose eight bits say where in the row a sprite is, then a word for each sprite, its tile and
; attributes. Every sprite becomes four bytes: across, down, tile, attributes with the battle's
; priority bits. A first byte of 0 ends the layouts.
; WAITS: one frame.
; Entry: A's high byte. Exit: A's high byte zero.
    %at($C14943, $C149C8)
BattleGfxBuildLayouts:
    jsr.w BattleGfxWaitFrame
    jsr.w BattleGfxMenuAndEffectStep
    stz.b gfx_work_10
.L1:
    rep #$20
    lda.w layout_number
    asl a
    tax
    lda.l layout_offsets,x
    sta.b gfx_work_3
    tdc
    sep #$20
    ldx.w layout_number
    stz.w layout_sprite_counts,x
    ldx.w layout_from
    lda.w effect_tile_buffer,x
    bne .L2
    jmp.w .L7
.L2:
    and.b #$0F
    sta.b gfx_work_1+1
    sta.b gfx_work_2
    lda.w effect_tile_buffer,x
    lsr a
    lsr a
    lsr a
    lsr a
    sta.b gfx_work_1
    inx
    tdc
    tay
.L3:
    lda.w effect_tile_buffer,x
    sta.w layout_rows,y
    inx
    iny
    dec.b gfx_work_2
    bne .L3
    stx.w layout_from
    tdc
    tay
    sty.b gfx_work_2
.L4:
    tdc
    tay
    sty.b gfx_work_4
.L5:
    ldy.b gfx_work_2
    lda.w layout_rows,y
    asl a
    sta.w layout_rows,y
    bcc .L6
    ldx.w layout_from
    ldy.b gfx_work_3
    lda.w effect_tile_buffer,x
    sta.w effect_layouts+2,y
    lda.w effect_tile_buffer+1,x
    ora.w sprite_priority_bits
    sta.w effect_layouts+3,y
    ldx.b gfx_work_2
    lda.l layout_cells,x
    sta.w effect_layouts+1,y
    ldx.b gfx_work_4
    lda.l layout_cells,x
    sta.w effect_layouts,y
    ldx.w layout_from
    inx
    inx
    stx.w layout_from
    iny
    iny
    iny
    iny
    sty.b gfx_work_3
    ldx.w layout_number
    inc.w layout_sprite_counts,x
.L6:
    inc.b gfx_work_4
    lda.b gfx_work_4
    cmp.b #$08
    bne .L5
    inc.b gfx_work_2
    dec.b gfx_work_1+1
    bne .L4
    ldx.w layout_from
    inx
    inx
    stx.w layout_from
    inc.w layout_number
    inc.b gfx_work_10
    lda.b gfx_work_10
    cmp.b #$04
    beq .L7
    jmp.w .L1
.L7:
    rts

; The jump table of BattleGfxStartAction.
    %at($C17A63, $C17AE8)
BattleGfxActionStart:
    dw lo16(BattleGfxStartNothing)
    dw lo16(BattleGfxStartAttack)
    dw lo16(BattleGfxStartTech)
    dw lo16(BattleGfxStartItem)
