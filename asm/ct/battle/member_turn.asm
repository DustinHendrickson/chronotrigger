; A party member's turn: the order given in the menu is taken, carried out, and forgotten again.

; @routine C1:B967 BattleMemberTurn
; WHAT IT DOES: Carries out the next order a party member was given: attack, item or tech.
; HOW: The members are asked in turn, beginning with the one after the last who acted; if nobody has an order
; the search never ends, but the caller comes here only when somebody has. If the member or a partner cannot
; act, the orders of all of them are taken back. Else bit 7 of the order means attack, bit 6 item, bit 5
; tech; an order with none of them, or one taken back, ends the turn at once.
; WAITS: until the action has been shown.
; Entry: the menu entries and orders. Exit: nothing.
    %at($C1B967, $C1B967)
BattleMemberTurn:
    tdc
    lda.b #$01
    sta.w member_turn_runs
    lda.w turn_actor
    beq .L1
    cmp.b #$01
    beq .L2
    bra .L3
.L1:
    lda.w member_menu_entries
    bit.b #$40
    beq .L2
    tdc
    sta.w turn_actor
    lda.w member_menu_entries
    and.b #$BF
    sta.w member_menu_entries
    bra .L4
.L2:
    lda.w member_menu_entries+7
    bit.b #$40
    beq .L3
    lda.b #$01
    sta.w turn_actor
    lda.w member_menu_entries+7
    and.b #$BF
    sta.w member_menu_entries+7
    bra .L4
.L3:
    lda.w member_menu_entries+14
    bit.b #$40
    beq .L1
    lda.b #$02
    sta.w turn_actor
    lda.w member_menu_entries+14
    and.b #$BF
    sta.w member_menu_entries+14
.L4:
    tdc
    stz.w members_to_withdraw
    stz.w members_to_withdraw+1
    stz.w members_to_withdraw+2
    lda.w turn_actor
    sta.w last_member_to_act
    tax
    inc.w members_to_withdraw,x
    tdc
    lda.w turn_actor
    asl a
    asl a
    asl a
    sec
    sbc.w turn_actor
    tax
    lda.w member_menu_entries+5,x
    sta.b area_shape_or_attack
    and.b #$0F
    cmp.b #$0F
    beq .L5
    tax
    lda.b #$01
    sta.w members_to_withdraw,x
.L5:
    lda.b area_shape_or_attack
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    cmp.b #$0F
    beq .L6
    tax
    lda.b #$01
    sta.w members_to_withdraw,x
.L6:
    lda.w members_to_withdraw
    beq .L7
    lda.b #$00
    jsl BattleCanTakePart
    lda.w fighter_cannot_act
    bne .L9
.L7:
    lda.w members_to_withdraw+1
    beq .L8
    lda.b #$01
    jsl BattleCanTakePart
    lda.w fighter_cannot_act
    bne .L9
.L8:
    lda.w members_to_withdraw+2
    beq .L10
    lda.b #$02
    jsl BattleCanTakePart
    lda.w fighter_cannot_act
    bne .L9
    bra .L10
.L9:
    jsl BattlePartnersActed
    jmp.w BattleMemberTurnOver
.L10:
    tdc
    tay
    sty.b battle_work_first
    sta.w turn_cleared_byte
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    sta.b battle_work_item
    tdc
    sep #$20
    lda.w figure_page_byte,x
    sta.w member_order_kind
    bmi .L14
    asl a
    bpl .L11
    jmp.w .L16
.L11:
    asl a
    bpl .L12
    jmp.w .L24
.L12:
    asl a
    bpl .L13
    jmp.w BattleWeaponChangeSkipped
.L13:
    jmp.w BattleEndMemberTurn
.L14:
    tdc
    ldx.b battle_work_item
    lda.w figure_page_byte,x
    bit.b #$10
    beq .L15
    jsr.w BattleWeaponChangeSkipped
.L15:
    ldx.b battle_work_item
    lda.w battle_work_fighter+1,x
    sta.w turn_targets
    jsr.w BattleMemberAttack
    jmp.w BattleEndMemberTurn
.L16:
    tdc
    tax
    lda.b #$FF
.L17:
    sta.w turn_targets,x
    inx
    cpx.w #$000B
    bcc .L17
    tdc
    tax
    stx.b battle_work_fourth
    lda.w attack_marks
    and.b #$FD
    sta.w attack_marks
    tdc
    lda.b #$01
    sta.w targets_left
    ldx.b battle_work_item
    lda.w battle_work_fighter+1,x
    sta.w turn_targets
    lda.w battle_work_item,x
    sec
    sbc.b #$BC
    sta.w turn_action
    sta.w action_number
    ldx.b battle_work_item
    lda.w battle_work_fighter+1,x
    sta.w chosen_target
    jsr.w BattleChooseActionTargets
    lda.w action_failed
    beq .L18
    jmp.w .L21
.L18:
    tdc
    sta.w action_order_start
    sta.w action_attack_look
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    sta.w action_actor
    lda.b #$03
    sta.w action_kind
    ldx.b battle_work_item
    lda.w battle_work_item,x
    sta.b battle_work_first
    sta.w action_number
    tdc
    tax
    sta.w chosen_count
.L19:
    lda.w turn_targets,x
    cmp.b #$FF
    beq .L20
    sta.w chosen_targets,x
    inx
    inc.w chosen_count
    lda.w chosen_count
    cmp.w targets_left
    beq .L20
    bra .L19
.L20:
    jsr.w BattleOrderMainTarget
    jsr.w BattleOrderOtherTargets
    jsr.w BattleItemEffect
    lda.w turn_actor
    sta.w action_actor
    lda.b #$03
    sta.w action_kind
    lda.w turn_action
    clc
    adc.b #$BC
    sta.w action_number
    stz.w action_attack_look
    jsr.w BattleShowActionAndSettle
    jsl BattleClearShownResults
.L21:
    lda.w chosen_targets
    cmp.b #$03
    bcc .L22
    lda.b #$01
    sta.w answers_due
.L22:
    tdc
    ldx.b battle_work_item
    lda.w figure_page_byte,x
    bit.b #$10
    beq .L23
    jsr.w BattleWeaponChangeSkipped
.L23:
    jmp.w BattleEndMemberTurn
.L24:
    tdc
    ldx.b battle_work_item
    lda.w figure_page_byte,x
    bit.b #$10
    beq .L25
    jsr.w BattleWeaponChangeSkipped
.L25:
    ldx.b battle_work_item
    lda.w battle_work_fighter,x
    cmp.b #$01
    beq .L26
    cmp.b #$03
    beq .L26
    jmp.w BattleEndMemberTurn
.L26:
    lda.w attack_marks
    and.b #$FD
    sta.w attack_marks
    tdc
    lda.b #$01
    sta.w targets_left
    lda.w battle_work_fighter+1,x
    sta.w turn_targets
    lda.w battle_work_item,x
    sta.w turn_action
    ldx.b battle_work_item
    lda.w battle_work_fighter+1,x
    sta.w chosen_target
    jsr.w BattleChooseActionTargets
    lda.w action_failed
    beq .L27
    jmp.w .L33
.L27:
    tdc
    sta.w action_order_start
    sta.w action_attack_look
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    sta.w action_actor
    lda.b #$02
    sta.w action_kind
    ldx.b battle_work_item
    lda.w battle_work_item,x
    sta.w action_number
    tdc
    tax
    sta.w chosen_count
.L28:
    lda.w turn_targets,x
    cmp.b #$FF
    beq .L29
    sta.w chosen_targets,x
    inx
    inc.w chosen_count
    lda.w chosen_count
    cmp.w targets_left
    beq .L29
    bra .L28
.L29:
    jsr.w BattleOrderMainTarget
    jsr.w BattleOrderOtherTargets
    jsr.w BattleTechEffect
    lda.w action_failed
    bne .L33
    lda.w tech_cannot_be_used
    bne .L33
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    sta.w action_actor
    lda.b #$02
    sta.w action_kind
    lda.w turn_action
    sta.w action_number
    tdc
    lda.w turn_action
    jsr.w BattleTechCostFirst
    tay
    lda.w tech_characters
    jsr.w BattlePayMp
    lda.w turn_action
    jsr.w BattleTechCostSecond
    tay
    lda.w tech_characters+1
    jsr.w BattlePayMp
    lda.w turn_action
    jsr.w BattleTechCostThird
    tay
    lda.w tech_characters+2
    jsr.w BattlePayMp
    jsr.w BattleShowActionAndSettle
    lda.w theft_outcome
    beq .L31
    bmi .L30
    lda.b battle_work_item
    sta.l message_value
    lda.b #$03
    jsl BattleGfxMessageEntry
    tdc
    lda.w turn_actor
    tax
    lda.b #$01
    sta.w stolen_item_shown,x
    bra .L31
.L30:
    cmp.b #$FF
    bne .L31
    lda.b #$0D
    jsl BattleGfxMessageEntry
.L31:
    lda.w chosen_targets
    cmp.b #$03
    bcc .L32
    lda.b #$01
    sta.w answers_due
.L32:
    jsl BattleClearShownResults
.L33:
    jsr.w BattleRestartGaugesAfterTech
    jmp.w BattleForgetOrder

; @routine C1:BC60 BattleWeaponChangeSkipped
; WHAT IT DOES: Nothing now: it goes past a routine that let a member change weapons in battle.
; HOW: A jump to that routine's end.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1BC60, $C1BC60)
BattleWeaponChangeSkipped:
    bra BattleWeaponChangeEnd

; @routine C1:BC62 BattleWeaponChange
; WHAT IT DOES: Puts another weapon into a member's hand in battle and works his figures out anew. Nothing is
; known to reach it.
; HOW: The weapon comes from the battle's short list, 5 bytes for each member. If it is a new one, the last
; of that kind leaves the bag, the equipment's effect is worked out, and the weapon's five bytes are copied
; to the record.
; WAITS: no.
; Entry: the member; A's high byte goes into the index. Exit: nothing.
    %at($C1BC62, $C1BC62)
BattleWeaponChange:
    lda.w turn_actor
    rep #$20
    asl a
    tax
    lda.l fighter_record_places,x
    sta.b battle_work_second
    tdc
    sep #$20
    lda.w turn_actor
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0005
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.w party_equipment,x
    ldx.b battle_work_second
    cmp.w record_weapon,x
    beq BattleWeaponChangeEnd
    sta.w record_weapon,x
    ldx.w #$0000
.L1:
    cmp.w bag_items,x
    beq .L2
    inx
    cpx.w #$0100
    bcc .L1
    bra .L3
.L2:
    lda.w bag_counts,x
    cmp.b #$02
    bcs .L3
    lda.b #$00
    sta.w bag_counts,x
    sta.w bag_items,x
.L3:
    lda.w turn_actor
    tax
    stx.b battle_work_fighter
    jsr.w BattleSetUpMemberFigures
    ldx.b battle_work_item
    stx.b battle_kept_number
    tdc
    tax
    stx.b battle_work_item
    stx.b battle_work_second
    stx.b battle_work_third
    stx.b battle_work_fourth
    lda.b #$29
    sta.b battle_work_item
    lda.b #$43
    sta.b battle_work_second
    lda.b #$05
    sta.b battle_work_third
    lda.b #$04
    sta.b battle_work_fourth
    jsr.w BattleCopyPieceData
    jsl BattleListWeapons
    ldx.b battle_kept_number
    stx.b battle_work_item

; @routine C1:BCE0 BattleWeaponChangeEnd
; WHAT IT DOES: Nothing: the end of the weapon change.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1BCE0, $C1BCE0)
BattleWeaponChangeEnd:
    rts

; @routine C1:BCE1 BattleEndMemberTurn
; WHAT IT DOES: Ends a member's turn: his gauge starts again and his order is forgotten.
; HOW: The wait is his usual one, changed by the states of speed. If his gauge was not standing still it runs
; again.
; WAITS: no.
; Entry: the member; A's high byte goes into the index. Exit: nothing.
    %at($C1BCE1, $C1BCE1)
BattleEndMemberTurn:
    lda.w turn_actor
    tax
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    jsr.w BattleSpeedStatesOnWait
    lda.w turn_clock_marks,x
    beq BattleForgetOrder
    lda.b #$01
    sta.w turn_clock_marks,x

; @routine C1:BCF8 BattleForgetOrder
; WHAT IT DOES: Clears the order that was carried out, and those of the partners bound to it.
; HOW: The partners stand in the halves of one byte of the order; their orders lose their kind and their own
; partners.
; WAITS: no.
; Entry: the member whose turn it was. Exit: nothing.
    %at($C1BCF8, $C1BCF8)
BattleForgetOrder:
    tdc
    lda.w last_member_to_act
    sta.w turn_actor
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    tdc
    sep #$20
    stz.w figure_page_byte,x
    stz.w battle_work_fighter,x
    stz.w battle_work_fighter+1,x
    stz.w battle_work_item,x
    lda.w saved_most_hit_points,x
    cmp.b #$FF
    beq .L1
    sta.b battle_factor_or_dividend
    and.b #$0F
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    tdc
    sep #$20
    stz.w figure_page_byte,x
    lda.b #$FF
    sta.w saved_most_hit_points,x
    lda.b battle_factor_or_dividend
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    cmp.b #$0F
    beq .L1
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    tdc
    sep #$20
    stz.w figure_page_byte,x
    lda.b #$FF
    sta.w saved_most_hit_points,x
.L1:
    tdc
    lda.w turn_actor
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    tdc
    sep #$20
    lda.b #$FF
    sta.w saved_most_hit_points,x

; @routine C1:BD6B BattleMemberTurnOver
; WHAT IT DOES: Says that no member's turn is running any more.
; HOW: Clears the mark.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1BD6B, $C1BD6B)
BattleMemberTurnOver:
    stz.w member_turn_runs
    rts

; @routine C1:BF46 BattleItemEffect
; WHAT IT DOES: Works out what a used item does.
; HOW: The first of the item's 4 bytes tells: bit 7 heals, bit 2 heals and takes states away, bit 6 gives a
; state.
; WAITS: no.
; Entry: the item, counted from the first usable one. Exit: A's high byte 0.
    %at($C1BF46, $C1BF46)
BattleItemEffect:
    tdc
    lda.w turn_action
    asl a
    asl a
    rep #$20
    clc
    adc.w #$05CC
    sta.b battle_work_first
    tdc
    sep #$20
    ldx.b battle_work_first
    lda.l battle_data_bank,x
    bit.b #$80
    beq .L1
    jsr.w BattleItemHeal
    bra .L3
.L1:
    bit.b #$04
    beq .L2
    jsr.w BattleItemCure
    bra .L3
.L2:
    bit.b #$40
    beq .L3
    jsr.w BattleItemState
    bra .L3
.L3:
    rts

; @routine C1:BF79 BattleTechEffect
; WHAT IT DOES: Works out what a member's tech or attack does.
; HOW: Clears the failure mark and goes through the tech's steps.
; WAITS: no.
; Entry: the tech and its targets. Exit: A's high byte and carry as the steps left them.
    %at($C1BF79, $C1BF79)
BattleTechEffect:
    tdc
    sta.w action_failed
    jsr.w BattleMemberTechnique
    rts

; @routine C1:BF81 BattleLoadStep17
; WHAT IT DOES: Loads the figures of an action's step, 17 bytes. Nothing is known to reach it: the steps in
; use have 12 bytes, so this seems left over from another layout of the table.
; HOW: The number times 17 is the place in the table.
; WAITS: no.
; Entry: the step's number. Exit: nothing.
    %at($C1BF81, $C1BF81)
BattleLoadStep17:
    tdc
    tay
    lda.w turn_action
    rep #$20
    sta.b battle_work_table
    asl a
    asl a
    asl a
    asl a
    clc
    adc.b battle_work_table
    tax
    tdc
    sep #$20
.L1:
    lda.l attack_step_records,x
    sta.w attack_step,y
    iny
    inx
    cpy.w #$0011
    bcc .L1
    rts

; @routine C1:BFA4 BattleShowAction
; WHAT IT DOES: Plays the action that stands in the order for the display.
; HOW: The display's service 4.
; WAITS: until the picture of the action is over.
; Entry: the order; A's high byte goes on. Exit: nothing.
    %at($C1BFA4, $C1BFA4)
BattleShowAction:
    lda.b #$04
    jsr.w BattleGfxServiceEntry
    rts

; @routine C1:BFAA BattleMemberAttack
; WHAT IT DOES: A member's plain attack: orders the picture, works out the damage and shows it.
; HOW: The attack counts as a tech whose number depends on the character. A member who no longer stands does
; nothing. If an enemy was struck its answer is due.
; WAITS: until the attack has been shown.
; Entry: the member and the target. Exit: A's high byte as the last call left it.
    %at($C1BFAA, $C1BFAA)
BattleMemberAttack:
    tdc
    lda.w attack_marks
    ora.b #$02
    sta.w attack_marks
    stz.w action_number
    stz.w action_attack_look
    stz.w action_main_target
    stz.w action_main_target+1
    stz.w action_all_targets
    stz.w action_all_targets+1
    stz.w action_look_mark
    lda.b #$FF
    sta.w action_partners
    sta.w action_partners+1
    tdc
    sta.w action_order_start
    lda.w turn_actor
    sta.w action_actor
    lda.b #$01
    sta.w action_kind
    lda.w turn_targets
    sta.w chosen_targets
    lda.b #$01
    sta.w targets_left
    sta.w chosen_count
    jsr.w BattleOrderMainTarget
    sta.w action_attack_look
    lda.w turn_actor
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L2
    tax
    lda.l plain_attack_tech,x
    sta.w turn_action
    jsr.w BattleTechEffect
    lda.w action_failed
    bne .L2
    jsr.w BattleShowActionAndSettle
    lda.w chosen_targets
    cmp.b #$03
    bcc .L1
    lda.b #$01
    sta.w answers_due
.L1:
    jsl BattleClearShownResults
.L2:
    lda.w attack_marks
    and.b #$FD
    sta.w attack_marks
    rts
