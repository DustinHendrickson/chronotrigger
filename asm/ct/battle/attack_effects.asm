; The effects an attack or a weapon adds to its damage: each has a number, and a record of three bytes with
; that number and two values.

; @routine C1:EA6F BattleAddedEffects
; WHAT IT DOES: Lets the attack's added effect act on the damage, and then the one of the attacker's
; weapon if the attack uses it.
; HOW: The number of the attack's effect is put aside while the weapon's is in its place. The weapon's
; effect only acts if its mark says that it is one for attacks.
; WAITS: no.
; Entry: the effect's number, attacker, target and damage in their places; Y and the carry go through.
; Exit: Y's low byte, the carry.
    %at($C1EA6F, $C1EA6F)
BattleAddedEffects:
    lda.w step_effect
    sta.w effect_number_kept
    lda.w step_effect
    beq .L1
    jsr.w BattleRunEffect
.L1:
    lda.w attack_switches_more
    and.b #$80
    beq .L2
    jsr.w BattleFetchGearEffect
    lda.b added_effect_kept
    sta.w step_effect
    lda.b added_effect_value_2
    and.b #$01
    beq .L2
    jsr.w BattleRunEffect
.L2:
    lda.w effect_number_kept
    sta.w step_effect
    rts

; @routine C1:EA9C BattleEffectsUnusedReturn
; WHAT IT DOES: Nothing. Nothing is known to call it.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EA9C, $C1EA9C)
BattleEffectsUnusedReturn:
    rts

; @routine C1:EB0E BattleFetchAttackFlags
; WHAT IT DOES: Takes the two bytes of flags out of the record of the attack in hand.
; HOW: Two copies.
; WAITS: no.
; Entry: the attack's record in place. Exit: A only its high byte.
    %at($C1EB0E, $C1EB0E)
BattleFetchAttackFlags:
    tdc
    lda.w attack_step+7
    sta.w attack_flags
    lda.w attack_step+8
    sta.w attack_switches_more
    rts

; @routine C1:EB1C BattleRunEffect
; WHAT IT DOES: Runs one added effect.
; HOW: Its record of three bytes gives the kind and two values; the kind picks the routine.
; WAITS: no.
; Entry: the effect's number in its place; Y and the carry go through. Exit: Y and the carry as the
; effect's routine left them.
    %at($C1EB1C, $C1EB1C)
BattleRunEffect:
    tdc
    lda.b #$03
    tax
    stx.b battle_factor_or_divisor
    lda.w step_effect
    tax
    stx.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l added_effect_records+1,x
    sta.b added_effect_value_1
    ldx.b battle_product_or_quotient
    lda.l added_effect_records+2,x
    sta.b added_effect_value_2
    ldx.b battle_product_or_quotient
    lda.l added_effect_records,x
    sta.b added_effect_kept
    asl a
    tax
    jsr.w (BattleAddedEffect,x)
    rts

; @routine C1:EB49 BattleGiveBackByMagicPower
; WHAT IT DOES: Gives the target hit points by the attacker's magic power and takes a guard away. Nothing
; is known to reach it.
; HOW: A strength of 5 for the routine that gives points back. The guard is always taken from the first
; party member: the target's place is fetched and then not used.
; WAITS: no.
; Entry: attacker and target chosen. Exit: nothing.
    %at($C1EB49, $C1EB49)
BattleGiveBackByMagicPower:
    ldx.w attacker_record
    lda.w fighter_magic_power,x
    sta.b attack_number_1
    lda.b #$05
    sta.b attack_number_2
    lda.b #$80
    sta.b attack_number_3
    jsr.w BattleGiveBackPoints
    ldx.w target_record
    lda.w fighter_guards_fallen
    and.b #$7F
    sta.w fighter_guards_fallen
    rts

; @routine C1:ED89 BattleEffectCritical
; WHAT IT DOES: Makes a blow a critical one by chance.
; HOW: A random number below 100 against the attacker's chance. When it comes the damage is multiplied by
; the second value, and the attack is marked as critical.
; WAITS: no.
; Entry: attacker chosen, the damage and the values in place. Exit: Y only its high byte, the carry.
    %at($C1ED89, $C1ED89)
BattleEffectCritical:
    ldx.w attacker_record
    lda.w fighter_critical_chance,x
    sta.b added_effect_value_1
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetweenAside
    cmp.b added_effect_value_1
    beq .L1
    bcs .L2
.L1:
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    lda.b added_effect_value_2
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    lda.w action_look_mark
    ora.b #$80
    sta.w action_look_mark
.L2:
    rts

; @routine C1:EDB9 BattleEffectNone
; WHAT IT DOES: Nothing: an effect that adds nothing.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EDB9, $C1EDB9)
BattleEffectNone:
    rts

; @routine C1:EDBA BattleEffectScale
; WHAT IT DOES: Multiplies the damage by the first value and divides it by the second.
; HOW: The product is cut to 16 bits in between.
; WAITS: no.
; Entry: the damage and the values in place; the carry goes through. Exit: the carry.
    %at($C1EDBA, $C1EDBA)
BattleEffectScale:
    tdc
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    lda.b added_effect_value_1
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    lda.b added_effect_value_2
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    rts

; @routine C1:EDDA BattleEffectAgainstKind
; WHAT IT DOES: Makes the damage stronger against enemies of a kind.
; HOW: If the target's kind has one of the bits of the first value, the damage is multiplied by the second
; value and halved.
; WAITS: no.
; Entry: target chosen, damage and values in place; A only its high byte; the carry goes through. Exit:
; the carry.
    %at($C1EDDA, $C1EDDA)
BattleEffectAgainstKind:
    ldx.w target_record
    lda.w fighter_enemy_kind,x
    and.b added_effect_value_1
    beq .L1
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    lda.b added_effect_value_2
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    lsr a
    sta.w points_in_hand
    tdc
    sep #$20
.L1:
    rts

; @routine C1:EDFD BattleEffectForTheFallen
; WHAT IT DOES: Multiplies the damage by one more than the number of party members missing or fallen.
; HOW: Counts the empty places among the three of the party.
; WAITS: no.
; Entry: the damage in place. Exit: the carry.
    %at($C1EDFD, $C1EDFD)
BattleEffectForTheFallen:
    tdc
    tax
    sta.w fallen_partners
.L1:
    lda.w who_stands,x
    cmp.b #$FF
    bne .L2
    inc.w fallen_partners
.L2:
    inx
    cpx.w #$0003
    bcc .L1
    lda.w fallen_partners
    inc a
    tax
    stx.b battle_factor_or_dividend
    ldx.w points_in_hand
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    rts

; @routine C1:EE27 BattleEffectByClock
; WHAT IT DOES: Makes the damage anything from a small part to three times itself, by the last figure of a
; number that runs all the time.
; HOW: The figure, from 0 to 9: at 0 the damage is about a tenth of itself, at 1 and 2 half, at 3 and 4
; unchanged, at 5 and 6 raised, at 7 and 8 double, at 9 treble. For 5 and 6 one half as much again must
; have been meant, but half of another word is added.
; WAITS: no.
; Entry: the damage in place; A, Y and the carry go through. Exit: Y and the carry.
    %at($C1EE27, $C1EE27)
BattleEffectByClock:
    jsl MenuReadPadEntry
    lda.w play_time_digit
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_division_rest
    bne .L1
    rep #$20
    lda.w points_in_hand
    sep #$20
    jsr.w BattleTenthOfWord
    ldx.b battle_kept_number
    stx.w points_in_hand
    bra .L6
.L1:
    cmp.b #$03
    bcs .L2
    rep #$20
    lda.w points_in_hand
    lsr a
    sta.w points_in_hand
    tdc
    sep #$20
    bra .L6
.L2:
    cmp.b #$05
    bcs .L3
    bra .L6
.L3:
    cmp.b #$07
    bcs .L4
    rep #$20
    lda.w battle_work_first
    lsr a
    clc
    adc.w points_in_hand
    sta.w points_in_hand
    tdc
    sep #$20
    bra .L6
.L4:
    cmp.b #$09
    bcs .L5
    rep #$20
    lda.w points_in_hand
    asl a
    sta.w points_in_hand
    tdc
    sep #$20
    bra .L6
.L5:
    rep #$20
    lda.w points_in_hand
    asl a
    clc
    adc.w points_in_hand
    sta.w points_in_hand
    tdc
    sep #$20
.L6:
    rts

; @routine C1:EE9F BattleEffectRandomState
; WHAT IT DOES: Gives the target one of four states, picked at random.
; HOW: A random number up to 100: below 40 confusion, below 65 the state of bit 7, below 90 sleep, below 100
; poison. At 100 itself no state was picked, and the bits given are the number: poison, slowness and
; confusion at once.
; WAITS: no.
; Entry: target chosen; Y's low byte goes through. Exit: Y and the carry.
    %at($C1EE9F, $C1EE9F)
BattleEffectRandomState:
    lda.b #$64
    sta.b attack_number_3
    jsr.w BattleRandomUpTo
    lda.b #$01
    sta.b attack_number_1
    lda.b attack_number_3
    cmp.b #$28
    bcs .L1
    lda.b #$04
    bra .L4
.L1:
    cmp.b #$41
    bcs .L2
    lda.b #$80
    bra .L4
.L2:
    cmp.b #$5A
    bcs .L3
    lda.b #$02
    bra .L4
.L3:
    cmp.b #$64
    bcs .L4
    lda.b #$40
.L4:
    sta.b attack_number_2
    jsr.w BattleGiveState
    rts

; @routine C1:EED0 BattleEffectStateForKind
; WHAT IT DOES: Gives enemies of a kind a state, by chance.
; HOW: A random number below 100 must be at most 80, and the target's kind must have one of the bits of the
; first value. The second value is the state.
; WAITS: no.
; Entry: target chosen, the values in place; Y's low byte goes through. Exit: Y and the carry.
    %at($C1EED0, $C1EED0)
BattleEffectStateForKind:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b #$50
    beq .L1
    bcs .L2
.L1:
    ldx.w target_record
    lda.w fighter_enemy_kind,x
    and.b added_effect_value_1
    beq .L2
    lda.b #$01
    sta.b attack_number_1
    lda.b added_effect_value_2
    sta.b attack_number_2
    jsr.w BattleGiveState
.L2:
    rts

; @routine C1:EEF7 BattleEffectState
; WHAT IT DOES: Gives the target a state, by chance.
; HOW: The first value is the chance in hundredths, the second the state.
; WAITS: no.
; Entry: target chosen, the values in place; Y's low byte goes through. Exit: Y and the carry.
    %at($C1EEF7, $C1EEF7)
BattleEffectState:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b added_effect_value_1
    beq .L1
    bcs .L2
.L1:
    lda.b #$01
    sta.b attack_number_1
    lda.b added_effect_value_2
    sta.b attack_number_2
    jsr.w BattleGiveState
.L2:
    rts

; @routine C1:EF14 BattleEffectAllButOne
; WHAT IT DOES: Leaves the target one hit point, by chance.
; HOW: The first value is the chance in hundredths. The damage becomes one less than the hit points he
; has, and a mark says that the barriers must not weaken it.
; WAITS: no.
; Entry: target chosen, the value in place. Exit: Y only its high byte, the carry.
    %at($C1EF14, $C1EF14)
BattleEffectAllButOne:
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b added_effect_value_1
    beq .L1
    bcs .L2
.L1:
    ldx.w target_record
    rep #$20
    lda.w fighter_hp,x
    dec a
    sta.w points_in_hand
    tdc
    sep #$20
    lda.w attack_marks
    ora.b #$01
    sta.w attack_marks
.L2:
    rts

; @routine C1:EF39 BattleEffectElement
; WHAT IT DOES: Changes the damage by what the target is to the attack's element.
; HOW: The attack's highest bit of the four elements picks one of the target's four figures: the damage is
; multiplied by 4 and divided by the figure, so 4 is the usual, less is weakness and more is resistance.
; Bit 7 of the figure says that the element does him good; the damage is then turned into a gain later.
; With bit 6 the figure counts 2 less. An attack without an element is left alone.
; WAITS: no.
; Entry: target chosen, the attack's elements and the damage in place; the carry goes through. Exit: the
; carry.
    %at($C1EF39, $C1EF39)
BattleEffectElement:
    tdc
    lda.w attack_note+2
    sta.b battle_product_or_quotient
    bit.b #$80
    beq .L1
    tdc
    bra .L4
.L1:
    bit.b #$40
    beq .L2
    lda.b #$01
    bra .L4
.L2:
    bit.b #$20
    beq .L3
    lda.b #$02
    bra .L4
.L3:
    bit.b #$10
    beq .L7
    lda.b #$03
.L4:
    sta.w element_place
    lda.b #$04
    sta.w element_divisor
    lda.w element_place
    rep #$20
    clc
    adc.w target_record
    tax
    tdc
    sep #$20
    lda.w fighter_element_figures,x
    sta.w element_figure
    bit.b #$80
    beq .L5
    lda.w attack_marks
    ora.b #$40
    sta.w attack_marks
.L5:
    lda.w element_figure
    and.b #$3F
    sta.w element_figure
    lda.w fighter_element_figures,x
    bit.b #$40
    beq .L6
    lda.w element_figure
    sec
    sbc.b #$02
    sta.w element_figure
.L6:
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    lda.w element_divisor
    tax
    sta.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    lda.w element_figure
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
.L7:
    rts

; @routine C1:EFBC BattleEffectScaleAndElement
; WHAT IT DOES: Scales the damage by the two values and then by the element.
; HOW: The two effects one after the other.
; WAITS: no.
; Entry: as for the two. Exit: the carry.
    %at($C1EFBC, $C1EFBC)
BattleEffectScaleAndElement:
    jsr.w BattleEffectScale
    jsr.w BattleEffectElement
    rts

; @routine C1:EFC3 BattleEffectChance
; WHAT IT DOES: Decides by chance whether something is taken from the target as well.
; HOW: The first value is the chance in hundredths; the third number of the attack becomes 1 or 0.
; WAITS: no.
; Entry: the value in place. Exit: the answer in its place; Y only its high byte, the carry.
    %at($C1EFC3, $C1EFC3)
BattleEffectChance:
    stz.b attack_number_3
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b added_effect_value_1
    bcs .L1
    inc.b attack_number_3
.L1:
    rts

; @routine C1:F036 BattleEffectRestore
; WHAT IT DOES: Heals the target wholly, or ends his states, or both.
; HOW: Bit 7 of the first value: he gains as many hit points as he can have, entered as a gain in both
; lists. Bit 6: the harmful states end.
; WAITS: no.
; Entry: target chosen, the value in place; Y and the carry go through. Exit: Y and the carry.
    %at($C1F036, $C1F036)
BattleEffectRestore:
    lda.b added_effect_value_1
    bit.b #$80
    beq .L1
    ldx.w target_record
    rep #$20
    lda.w fighter_max_hp,x
    sta.w points_in_hand
    tdc
    sep #$20
    lda.w struck_fighter
    tay
    lda.b #$80
    sta.w points_kind
    jsr.w BattleEnterResult
    stz.w shown_page
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    rep #$20
    lda.w points_in_hand
    eor.w #$FFFF
    inc a
    sta.w shown_points,x
    tdc
    sep #$20
    lda.b #$01
    sta.w shown_points+2,x
.L1:
    lda.b added_effect_value_1
    bit.b #$40
    beq .L2
    ldx.w target_record
    lda.w fighter_down_state,x
    and.b #$C0
    sta.w fighter_down_state,x
    lda.w fighter_ailments,x
    and.b #$00
    sta.w fighter_ailments,x
    lda.w fighter_third_states,x
    and.b #$C2
    sta.w fighter_third_states,x
.L2:
    rts

; @routine C1:F095 BattleEffectHalveLife
; WHAT IT DOES: Takes half of the target's hit points, by chance.
; HOW: The first value is the chance in hundredths. Some fighters are not touched.
; WAITS: no.
; Entry: target chosen, the value in place; Y and the carry go through. Exit: Y only its high byte, the
; carry.
    %at($C1F095, $C1F095)
BattleEffectHalveLife:
    tdc
    ldx.w target_record
    lda.w fighter_kind_bits,x
    and.b #$80
    bne .L2
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b added_effect_value_1
    beq .L1
    bcs .L2
.L1:
    ldx.w target_record
    rep #$20
    lda.w fighter_hp,x
    lsr a
    sta.w points_in_hand
    tdc
    sep #$20
.L2:
    rts

; @routine C1:F0BD BattleEffectClearBits
; WHAT IT DOES: Clears bits in a field of the target's record.
; HOW: The first value is the field, the second the bits. The second value is turned round in its place.
; WAITS: no.
; Entry: target chosen, the values in place. Exit: the carry of the field's address.
    %at($C1F0BD, $C1F0BD)
BattleEffectClearBits:
    lda.b added_effect_value_2
    eor.b #$FF
    sta.b added_effect_value_2
    tdc
    lda.b added_effect_value_1
    rep #$20
    clc
    adc.w target_record
    tax
    tdc
    sep #$20
    lda.w fighter_record,x
    and.b added_effect_value_2
    sta.w fighter_record,x
    rts

; @routine C1:F0D9 BattleEffectLastFigure
; WHAT IT DOES: Scales the damage by the last figure of the attacker's hit points.
; HOW: The rest of his hit points over 10, times the damage, over the second value.
; WAITS: no.
; Entry: attacker chosen, damage and value in place; the carry goes through. Exit: the carry.
    %at($C1F0D9, $C1F0D9)
BattleEffectLastFigure:
    tdc
    ldx.w attacker_record
    rep #$20
    lda.w fighter_hp,x
    sta.b battle_factor_or_dividend
    tdc
    sep #$20
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_division_rest
    stx.b battle_factor_or_dividend
    ldx.w points_in_hand
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    lda.b added_effect_value_2
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    rts

; @routine C1:F10D BattleEffectNoHitPoints
; WHAT IT DOES: Takes all hit points at once: the attacker's own, or the target's.
; HOW: The second value 0 means the attacker. An enemy who is the target is marked as struck down; the
; same is done for a party member, whose mark lies just before the enemies'.
; WAITS: no.
; Entry: attacker and target chosen, the value in place; Y and the carry go through. Exit: Y and the
; carry.
    %at($C1F10D, $C1F10D)
BattleEffectNoHitPoints:
    lda.b added_effect_value_2
    bne .L1
    ldx.w attacker_record
    bra .L2
.L1:
    ldx.w target_record
    rep #$20
    txa
    asl a
    xba
    tay
    tdc
    sep #$20
    lda.b #$01
    sta.w enemy_falls_by_fighter,y
    sta.w any_enemy_falls
.L2:
    tdc
    sta.w fighter_hp+1,x
    sta.w fighter_hp,x
    rts

; @routine C1:F132 BattleEffectFell
; WHAT IT DOES: Fells the target at once, by chance.
; HOW: The first value is the chance in hundredths. When it comes his hit points go to 0. When it does
; not, or he is a fighter this cannot touch, there is no damage, and he is taken out of the two lists of
; those the attack is shown on. If the first of the lists is then empty, one target is moved over from the
; second; if that is empty too, the display is told to show something else.
; WAITS: no.
; Entry: target chosen, the value in place; Y goes through. Exit: Y only its high byte, the carry.
    %at($C1F132, $C1F132)
BattleEffectFell:
    tdc
    ldx.w target_record
    lda.w fighter_kind_bits,x
    bit.b #$80
    bne .L2
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    cmp.b added_effect_value_1
    beq .L1
    bcs .L2
.L1:
    tdc
    ldx.w target_record
    stz.w fighter_hp,x
    stz.w fighter_hp+1,x
    bra .L5
.L2:
    lda.w struck_fighter
    tax
    rep #$20
    lda.w action_main_target
    ora.w action_all_targets
    sta.w shown_targets_together
    lda.w #$8000
.L3:
    cpx.w #$0000
    beq .L4
    lsr a
    dex
    bra .L3
.L4:
    eor.w #$FFFF
    sta.b battle_product_or_quotient
    and.w action_main_target
    sta.w action_main_target
    lda.b battle_product_or_quotient
    and.w action_all_targets
    sta.w action_all_targets
    tdc
    tax
    stx.w points_in_hand
    sep #$20
.L5:
    ldx.w action_main_target
    cpx.w #$0000
    bne .L9
    ldx.w action_all_targets
    cpx.w #$0000
    beq .L8
    rep #$20
    lda.w #$8000
.L6:
    bit.w action_all_targets
    bne .L7
    lsr a
    cmp.w #$0000
    bne .L6
    bra .L8
.L7:
    sta.w action_main_target
    eor.w action_all_targets
    sta.w action_all_targets
    bra .L9
.L8:
    tdc
    sep #$20
    lda.w action_attack_look
    ora.b #$40
    sta.w action_attack_look
.L9:
    tdc
    sep #$20
    rts

; @routine C1:F1C7 BattleEffectStrongerCritical
; WHAT IT DOES: Makes a critical hit stronger still: double, or 9999.
; HOW: Only if the attack is marked as critical. The second value 1 means 9999.
; WAITS: no.
; Entry: the damage and the value in place; the carry goes through. Exit: the carry.
    %at($C1F1C7, $C1F1C7)
BattleEffectStrongerCritical:
    lda.w action_look_mark
    bit.b #$80
    beq .L2
    lda.b added_effect_value_2
    cmp.b #$01
    beq .L1
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    ldx.w #$0002
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    bra .L2
.L1:
    ldx.w #$270F
    stx.w points_in_hand
.L2:
    rts

; @routine C1:F1EF BattleEffectSetBits
; WHAT IT DOES: Sets bits in a field of the target's record.
; HOW: The first value is the field, the second the bits.
; WAITS: no.
; Entry: target chosen, the values in place. Exit: the carry of the field's address.
    %at($C1F1EF, $C1F1EF)
BattleEffectSetBits:
    tdc
    lda.b added_effect_value_1
    rep #$20
    clc
    adc.w target_record
    tax
    tdc
    sep #$20
    lda.w fighter_record,x
    ora.b added_effect_value_2
    sta.w fighter_record,x
    rts

; The jump table of BattleRunEffect.
    %at($C1FA61, $C1FA61)
BattleAddedEffect:
    dw lo16(BattleEffectCritical)
    dw lo16(BattleEffectNone)
    dw lo16(BattleEffectScale)
    dw lo16(BattleEffectAgainstKind)
    dw lo16(BattleEffectForTheFallen)
    dw lo16(BattleEffectByClock)
    dw lo16(BattleEffectRandomState)
    dw lo16(BattleEffectStateForKind)
    dw lo16(BattleEffectState)
    dw lo16(BattleEffectAllButOne)
    dw lo16(BattleEffectElement)
    dw lo16(BattleEffectScaleAndElement)
    dw lo16(BattleEffectChance)
    dw lo16(BattleEffectRestore)
    dw lo16(BattleEffectHalveLife)
    dw lo16(BattleEffectClearBits)
    dw lo16(BattleEffectLastFigure)
    dw lo16(BattleEffectNoHitPoints)
    dw lo16(BattleEffectFell)
    dw lo16(BattleEffectStrongerCritical)
    dw lo16(BattleEffectSetBits)
