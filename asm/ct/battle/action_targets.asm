; Whom a tech, attack or item strikes: from the target chosen to the full list, by the action's kind of
; reach.

; @routine C1:C1DD BattleChooseActionTargets
; WHAT IT DOES: Makes the list of all whom an action strikes, and says so if it cannot be done.
; HOW: It fails if the actor or a partner is down or held by a state. The action's kind of reach makes the
; first list: the one chosen, one side, a fallen friend, one by chance. If the action has a list of areas,
; each is looked up on the ground and gives the fighters in it. Then those who no longer stand go out and the
; rest are counted. The high byte of the place of the area list is used for a mark as well, so in a list of
; more than one area all but the first are read from a wrong place. Some kinds of reach add the chosen target
; at the end. A list with all 11 places filled counts as a failure.
; WAITS: only when a member's action hits nobody, until its picture is over.
; Entry: the actor, the action and the chosen target; the carry goes into a product's leftover. Exit: the
; list and the failure mark; A's high byte is 0 or as the last call left it.
    %at($C1C1DD, $C1C1DD)
BattleChooseActionTargets:
    tdc
    sta.w action_failed
    lda.w turn_action
    jsr.w BattleTechCharacters
    lda.w turn_actor
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w turn_actor
    tay
    cpy.w #$0003
    bcc .L1
    lda.w enemy_falls_by_fighter,y
    bne .L2
.L1:
    lda.w fighter_down_state,x
    and.b #$80
    beq .L2
    jmp.w .L94
.L2:
    lda.w fighter_ailments,x
    and.b #$86
    beq .L3
    jmp.w .L94
.L3:
    lda.w fighter_third_states,x
    and.b #$18
    beq .L4
    jmp.w .L94
.L4:
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    and.b #$80
    beq .L5
    jmp.w .L94
.L5:
    tdc
    lda.w turn_action
    rep #$20
    asl a
    tax
    tdc
    sep #$20
    tdc
    lda.w turn_actor
    cmp.b #$03
    bcs .L7
    ldy.w #$0003
    sty.b battle_work_record
    ldy.w #$000B
    sty.b battle_work_fifth
    stz.b battle_work_third
    ldy.b battle_work_item
    lda.w figure_page_byte,y
    bit.b #$40
    bne .L6
    lda.l tech_reach+1,x
    sta.b battle_work_fourth
    lda.l tech_reach,x
    and.b #$7F
    bra .L8
.L6:
    txa
    lsr a
    tax
    lda.l item_reach,x
    and.b #$7F
    sta.b battle_work_first
    jmp.w .L20
.L7:
    ldy.w #$0003
    sty.b battle_work_record
    ldy.w #$000B
    sty.b battle_work_fifth
    lda.b #$01
    sta.b battle_work_third
    lda.l enemy_tech_reach+1,x
    sta.b battle_work_fourth
    lda.l enemy_tech_reach,x
    sta.b battle_work_first
    lda.w action_partners
    cmp.b #$FF
    bne .L10
    jmp.w .L20
.L8:
    sta.b battle_work_first
    tdc
    lda.w tech_characters+1
    cmp.b #$FF
    bne .L9
    jmp.w .L20
.L9:
    tax
    lda.w member_place_of,x
    cmp.b #$FF
    bne .L10
    jmp.w .L20
.L10:
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    and.b #$80
    beq .L11
    jmp.w .L94
.L11:
    lda.w fighter_ailments,x
    and.b #$86
    beq .L12
    jmp.w .L94
.L12:
    lda.w fighter_third_states,x
    and.b #$18
    beq .L13
    jmp.w .L94
.L13:
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    and.b #$80
    beq .L14
    jmp.w .L94
.L14:
    lda.w turn_actor
    cmp.b #$03
    bcc .L15
    lda.w action_partners
    cmp.b #$FF
    bne .L16
    jmp.w .L20
.L15:
    tdc
    lda.w tech_characters+2
    cmp.b #$FF
    beq .L20
    tax
    lda.w member_place_of,x
    cmp.b #$FF
    bne .L16
    jmp.w .L20
.L16:
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    and.b #$80
    beq .L17
    jmp.w .L94
.L17:
    lda.w fighter_ailments,x
    and.b #$86
    beq .L18
    jmp.w .L94
.L18:
    lda.w fighter_third_states,x
    and.b #$18
    beq .L19
    jmp.w .L94
.L19:
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    and.b #$80
    beq .L20
    jmp.w .L94
.L20:
    stz.b target_spread_or_accuracy
    lda.b battle_work_first
    cmp.b #$00
    beq .L21
    cmp.b #$05
    beq .L21
    cmp.b #$06
    beq .L21
    jmp.w .L24
.L21:
    lda.b #$01
    sta.b battle_work_third
    lda.w turn_actor
    cmp.b #$03
    bcc .L22
    stz.b battle_work_third
.L22:
    tdc
    lda.w chosen_target
    jsr.w BattleStandInForTarget
    sta.w turn_targets
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bit.b #$80
    beq .L23
    jmp.w .L94
.L23:
    lda.b #$01
    sta.w targets_left
    stz.b target_spread_or_accuracy
    jmp.w .L61
.L24:
    cmp.b #$01
    bne .L31
.L25:
    lda.b #$01
    sta.b battle_work_third
    lda.w turn_actor
    cmp.b #$03
    bcc .L26
    stz.b battle_work_third
    jmp.w .L43
.L26:
    tdc
    tax
    tay
.L27:
    lda.w who_stands,x
    cmp.b #$FF
    beq .L28
    txa
    sta.w turn_targets,y
    iny
.L28:
    inx
    cpx.b battle_work_record
    bcs .L29
    bra .L27
.L29:
    cpy.w #$0000
    bne .L30
    jmp.w .L94
.L30:
    tya
    sta.w targets_left
    lda.b #$01
    sta.b target_spread_or_accuracy
    jmp.w .L61
.L31:
    cmp.b #$04
    bne .L34
    tdc
    tax
    tay
.L32:
    lda.w who_stands,x
    txa
    sta.w turn_targets,y
    iny
    inx
    cpx.w #$0003
    bcc .L32
    tya
    sta.w targets_left
    bne .L33
    jmp.w .L94
.L33:
    lda.b #$05
    sta.b target_spread_or_accuracy
    jmp.w .L61
.L34:
    cmp.b #$03
    bne .L39
    tdc
    lda.w chosen_target
    jsr.w BattleStandInForTarget
    sta.w turn_targets
    rep #$20
    xba
    lsr a
    tax
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bit.b #$80
    bne .L35
    jmp.w .L94
.L35:
    lda.b #$01
    sta.w targets_left
    lda.w turn_targets
    cmp.b #$03
    bcs .L36
    lda.b #$01
    sta.b battle_work_third
    bra .L38
.L36:
    tax
    lda.w enemy_place_flags,x
    bit.b #$80
    beq .L37
    jmp.w .L94
.L37:
    stz.b battle_work_third
.L38:
    lda.b #$05
    sta.b target_spread_or_accuracy
    jmp.w .L61
.L39:
    cmp.b #$07
    bne .L41
    jsr.w BattleReplaceFallenTarget
    lda.w action_failed
    beq .L40
    jmp.w .L94
.L40:
    stz.b target_spread_or_accuracy
    jmp.w .L61
.L41:
    cmp.b #$08
    bne .L48
.L42:
    lda.b #$01
    sta.b battle_work_third
    lda.w turn_actor
    cmp.b #$03
    bcc .L43
    stz.b battle_work_third
    jmp.w .L26
.L43:
    tdc
    tax
    tay
    ldx.w #$0003
.L44:
    lda.w who_stands,x
    cmp.b #$FF
    beq .L45
    txa
    sta.w turn_targets,y
    iny
.L45:
    inx
    cpx.b battle_work_fifth
    bcs .L46
    bra .L44
.L46:
    cpy.w #$0000
    bne .L47
    jmp.w .L94
.L47:
    tya
    sta.w targets_left
    lda.b #$01
    sta.b target_spread_or_accuracy
    jmp.w .L61
.L48:
    cmp.b #$09
    beq .L49
    jmp.w .L54
.L49:
    tdc
    tax
    lda.b #$01
    sta.b target_spread_or_accuracy
    lda.b #$64
    jsr.w BattleRandomBetween
    lda.b battle_product_or_quotient
    cmp.b #$08
    bcs .L50
    lda.l bank0(drawn_side_first)
    sta.b battle_work_record
    lda.b #$FF
    sta.b battle_work_item
    lda.b #$01
    sta.b battle_work_second
    jmp.w BattleReplaceFallenTarget
.L50:
    lda.b battle_product_or_quotient
    cmp.b #$0C
    bcs .L51
    lda.l bank0(drawn_side_first)
    sta.b battle_work_record
    lda.b #$00
    sta.b battle_work_item
    lda.b #$02
    sta.b battle_work_second
    jmp.w .L25
.L51:
    lda.b battle_product_or_quotient
    cmp.b #$12
    bcs .L52
    lda.l bank0(drawn_side_second)
    sta.b battle_work_record
    lda.b #$FF
    sta.b battle_work_item
    lda.b #$03
    sta.b battle_work_second
    jmp.w BattleReplaceFallenTarget
.L52:
    lda.b battle_product_or_quotient
    cmp.b #$14
    bcs .L53
    lda.l bank0(drawn_side_second)
    sta.b battle_work_record
    lda.b #$00
    sta.b battle_work_item
    lda.b #$04
    sta.b battle_work_second
    jmp.w .L42
.L53:
    jmp.w .L94
.L54:
    cmp.b #$0B
    beq .L55
    cmp.b #$0C
    beq .L55
    cmp.b #$0D
    beq .L55
    cmp.b #$0E
    beq .L55
    cmp.b #$0F
    beq .L55
    cmp.b #$12
    beq .L55
    cmp.b #$1A
    beq .L55
    bra .L57
.L55:
    jsr.w BattleReplaceFallenTarget
    lda.w action_failed
    beq .L56
    jmp.w .L94
.L56:
    lda.b #$02
    sta.b target_spread_or_accuracy
    jmp.w .L61
.L57:
    cmp.b #$10
    beq .L58
    cmp.b #$15
    beq .L58
    cmp.b #$11
    beq .L58
    cmp.b #$13
    beq .L58
    cmp.b #$14
    beq .L58
    cmp.b #$1B
    beq .L58
    bra .L59
.L58:
    lda.b #$03
    sta.b target_spread_or_accuracy
    bra .L61
.L59:
    cmp.b #$0A
    bne .L60
    lda.b #$01
    sta.b target_spread_or_accuracy
    bra .L61
.L60:
    cmp.b #$32
    bne .L61
    tdc
    lda.w chosen_target
    jsr.w BattleStandInForTarget
    sta.w turn_targets
    lda.b #$01
    sta.w targets_left
    lda.b #$04
    sta.b target_spread_or_accuracy
    lda.b #$01
    sta.b battle_work_third
    bra .L61
.L61:
    lda.b target_spread_or_accuracy
    beq .L62
    cmp.b #$02
    beq .L62
    bra .L63
.L62:
    tdc
    lda.w chosen_target
    jsr.w BattleStandInForTarget
    sta.w turn_targets
.L63:
    cmp.b #$01
    beq .L64
    bra .L64
.L64:
    tdc
    stz.b battle_work_sixth
    stz.w action_failed
    lda.b battle_work_fourth
    bne .L65
    jmp.w .L95
.L65:
    rep #$20
    asl a
    tax
    lda.l area_lists,x
    sta.b area_entry_or_evasion
    tax
    tdc
    sep #$20
    lda.l battle_data_bank,x
    sta.b partner_in_hand
    jsr.w BattleNoteAreaFighters
    lda.b #$01
    sta.b battle_work_fifth
    stz.b battle_work_sixth
.L66:
    lda.b partner_in_hand
    bne .L67
    jmp.w .L76
.L67:
    tdc
    lda.b battle_work_fifth
    rep #$20
    clc
    adc.b area_entry_or_evasion
    tax
    tdc
    sep #$20
    lda.l battle_data_bank,x
    sta.b area_shape_or_attack
    lda.l item_entry_1,x
    sta.b battle_work_record
    lda.l item_entry_2,x
    and.b #$7F
    sta.b battle_work_second
    lda.l item_entry_2,x
    and.b #$80
    beq .L68
    lda.b #$01
    bra .L69
.L68:
    lda.b #$00
.L69:
    sta.b battle_work_table
    stz.b record_magic_defence
    lda.b battle_work_record
    and.b #$80
    beq .L70
    lda.b #$01
    sta.b record_magic_defence
.L70:
    tdc
    lda.b battle_work_record
    and.b #$7F
    asl a
    tax
    jsr.w BattleSetAreaFigures
    lda.b record_magic_defence
    cmp.b #$01
    bne .L71
    jsr.w BattleSearchByDistance
    bra .L75
.L71:
    jsr.w BattleSearchArea
    tdc
    lda.b battle_work_sixth
    tax
    stx.w battle_factor_or_dividend
    ldx.w #$000B
    stx.w battle_factor_or_divisor
    jsr.w BattleMultiply
    tdc
    tay
    ldx.b battle_product_or_quotient
.L72:
    lda.w area_fighters_found,x
    cmp.b #$03
    bcc .L73
    tax
    lda.w fighter_place_flags,x
    bit.b #$80
    bne .L74
.L73:
    ldx.b battle_product_or_quotient
    lda.w area_fighters_found,x
    sta.w turn_targets,x
    sta.w chosen_targets,x
    cmp.b #$FF
    beq .L74
    iny
.L74:
    inc.b battle_product_or_quotient
    ldx.b battle_product_or_quotient
    cpx.w #$000B
    bcc .L72
    tya
    sta.w chosen_count
    sta.w targets_left
    tdc
    tax
    tay
    lda.w turn_targets,x
.L75:
    lda.b battle_work_fifth
    clc
    adc.b #$03
    sta.b battle_work_fifth
    inc.b battle_work_sixth
    dec.b partner_in_hand
    lda.b partner_in_hand
    beq .L76
    jmp.w .L66
.L76:
    lda.b target_spread_or_accuracy
    cmp.b #$04
    beq .L81
    tdc
    tax
    tay
    ldy.w area_fighters_found
    cpy.w #$FFFF
    bne .L81
    lda.w turn_actor
    cmp.b #$03
    bcs .L80
    sta.w action_actor
    lda.b #$02
    sta.w action_kind
    stz.w action_attack_look
    stz.w action_main_target
    lda.b #$10
    sta.w action_main_target+1
    lda.w tech_characters+2
    bmi .L77
    lda.b #$7D
    sta.w action_number
    bra .L79
.L77:
    lda.w tech_characters+1
    cmp.b #$FF
    beq .L78
    lda.b #$7C
    sta.w action_number
    bra .L79
.L78:
    lda.b #$7B
    sta.w action_number
.L79:
    jsr.w BattleShowActionAndSettle
.L80:
    jmp.w .L94
.L81:
    lda.b target_spread_or_accuracy
    cmp.b #$02
    bne .L82
.L82:
    lda.b target_spread_or_accuracy
    cmp.b #$03
    bne .L83
    lda.w turn_targets
    cmp.b #$FF
    beq .L83
.L83:
    lda.b target_spread_or_accuracy
    cmp.b #$04
    bne .L86
    tdc
    tax
.L84:
    lda.w turn_targets,x
    cmp.b #$FF
    beq .L85
    inx
    cpx.w #$000B
    bcc .L84
    bra .L86
.L85:
    lda.w chosen_target
    sta.w turn_targets,x
    inc.w targets_left
.L86:
    lda.b target_spread_or_accuracy
    cmp.b #$05
    beq .L91
    tdc
    tax
    tay
.L87:
    lda.w turn_targets,x
    cmp.b #$FF
    beq .L88
    tay
    lda.w who_stands,y
    cmp.b #$FF
    beq .L89
    inx
    cpx.w #$000B
    bcc .L87
    bra .L91
.L88:
    inx
.L89:
    txy
    cpy.w #$000A
    bcs .L91
.L90:
    lda.w turn_targets+1,y
    sta.w turn_targets,y
    iny
    cpy.w #$000A
    bcc .L90
    bra .L87
.L91:
    stz.w targets_left
    tdc
    tax
.L92:
    lda.w turn_targets,x
    cmp.b #$FF
    beq .L93
    inx
    cpx.w #$000B
    bcc .L92
    bra .L94
.L93:
    txa
    sta.w targets_left
    bra .L95
.L94:
    lda.b #$01
    sta.w action_failed
.L95:
    rts

; @routine C1:C82D BattleReplaceFallenTarget
; WHAT IT DOES: If the chosen target no longer stands, draws another on the same side.
; HOW: A member's action takes an enemy, an enemy's a member. While bit 5 of the battle's switches is set a
; member's action takes the first enemy who stands instead of drawing. If nobody stands there the failure
; mark is set.
; WAITS: no.
; Entry: the actor and the chosen target. Exit: the target; A's high byte 0 or as the draw left it.
    %at($C1C82D, $C1C82D)
BattleReplaceFallenTarget:
    tdc
    stz.w action_failed
    lda.w turn_actor
    cmp.b #$03
    bcc .L1
    jmp.w .L9
.L1:
    ldx.w #$0003
.L2:
    lda.w who_stands,x
    cmp.b #$FF
    bne .L3
    inx
    cpx.w #$000B
    bcc .L2
    jmp.w .L13
.L3:
    tdc
    lda.w chosen_target
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L5
.L4:
    lda.w battle_setup_flags
    bit.b #$20
    bne .L6
    tdc
    ldx.w #$0003
    lda.b #$0B
    jsr.w BattleRandomBetween
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L4
    txa
    sta.w chosen_target
    sta.w turn_targets
    lda.b #$01
    sta.w targets_left
    stz.b battle_work_third
.L5:
    jmp.w .L12
.L6:
    tdc
    sta.w targets_left
    ldx.w #$0002
.L7:
    inx
    cpx.w #$000B
    beq .L8
    lda.w who_stands,x
    cmp.b #$FF
    beq .L7
    txa
    sta.w chosen_target
    sta.w turn_targets
    lda.b #$01
    sta.w targets_left
    stz.b battle_work_third
.L8:
    jmp.w .L12
.L9:
    lda.w who_stands
    cmp.b #$FF
    bne .L10
    lda.w who_stands+1
    cmp.b #$FF
    bne .L10
    lda.w who_stands+2
    cmp.b #$FF
    bne .L10
    jmp.w .L13
.L10:
    tdc
    lda.w chosen_target
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L12
.L11:
    tdc
    tax
    lda.b #$03
    jsr.w BattleRandomBetween
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L11
    txa
    sta.w chosen_target
    sta.w turn_targets
    lda.b #$01
    sta.w targets_left
    sta.b battle_work_third
    jmp.w .L12
.L12:
    stz.w action_failed
    bra .L14
.L13:
    lda.b #$01
    sta.w action_failed
.L14:
    rts

; @routine C1:C8F7 BattleStandInForTarget
; WHAT IT DOES: Gives the fighter who takes the place of a target that no longer stands.
; HOW: A table keeps one for each fighter; a target who stands, or none, comes back as it is.
; WAITS: no.
; Entry: A the target. Exit: the target or the one who stands in.
    %at($C1C8F7, $C1C8F7)
BattleStandInForTarget:
    cmp.b #$FF
    beq .L2
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L1
    lda.w fighter_stand_in,x
    tax
    bra .L2
.L1:
    txa
.L2:
    rts
