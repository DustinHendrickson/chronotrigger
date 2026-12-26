; The lists of results: what an attack takes from or gives to each fighter, for the battle and for the
; numbers shown, and entering it in the fighters' points at the end.

; @routine C1:DCAD BattleDamageTarget
; WHAT IT DOES: Turns the strength of an attack and the target's defence into damage and enters it.
; HOW: The strength times 256 less the defence, over 256, plus the random extra, and at least 1. The
; added effect of the attack or weapon may change it. The target's two barriers each leave seven tenths,
; but only one of them counts, and an attack may go through either; damage that an effect has set is not
; weakened. The most is 9999. If the target takes in this element, the damage is turned into a gain.
; Nothing is entered for a target without hit points. One who is struck down and one who stands go on in
; the routines that follow. A test for damage of 0 comes too late to be of use: whoever has hit points left
; has more than 0 and is already dealt with. The target's sleep and confusion end first.
; WAITS: no.
; Entry: strength and defence in the first two numbers, attacker and target chosen; Y goes through.
; Exit: Y's low byte, which is the target or a place in the list.
    %at($C1DCAD, $C1DCAD)
BattleDamageTarget:
    tdc
    ldx.w target_record
    lda.w fighter_ailments,x
    and.b #$F9
    sta.w fighter_ailments,x
    rep #$20
    lda.w #$0100
    sec
    sbc.b attack_number_2
    sep #$20
    tax
    stx.b battle_factor_or_dividend
    ldx.b attack_number_1
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0100
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    rep #$20
    lda.b battle_product_or_quotient
    sta.w points_in_hand
    lda.w random_spread
    and.w #$00FF
    clc
    adc.w points_in_hand
    sta.w points_in_hand
    tdc
    sep #$20
    ldx.w points_in_hand
    bne .L1
    inx
    stx.w points_in_hand
.L1:
    tdc
    tax
    stx.b attack_number_1
    jsr.w BattleAddedEffects
    tdc
    ldx.w target_record
    lda.w fighter_barrier_states,x
    ora.w fighter_gear_barriers,x
    sta.b battle_work_table
    sep #$20
    lda.w attack_marks
    and.b #$01
    beq .L2
    jmp.w .L4
.L2:
    lda.w attack_flags
    and.b #$40
    bne .L3
    lda.b battle_work_table
    and.b #$04
    beq .L3
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0007
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    bra .L4
.L3:
    lda.w attack_flags
    and.b #$80
    bne .L4
    lda.b battle_work_table
    and.b #$40
    beq .L4
    ldx.w points_in_hand
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0007
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w points_in_hand
    bra .L4
.L4:
    jsr.w BattleTargetSlot
    ldx.w points_in_hand
    cpx.w #$270F
    bcc .L5
    ldx.w #$270F
    stx.w points_in_hand
.L5:
    lda.w attack_marks
    and.b #$40
    beq .L6
    tdc
    lda.w targets_left
    dec a
    tay
    lda.w turn_targets,y
    tay
    lda.b #$80
    sta.w points_kind
    jsr.w BattleEnterResult
    ldx.b battle_work_table
    lda.b #$01
    sta.w shown_points+2,x
    lda.b #$40
    eor.b #$FF
    and.w attack_marks
    sta.w attack_marks
    rep #$20
    lda.w points_in_hand
    eor.w #$FFFF
    inc a
    sta.w points_in_hand
    tdc
    sep #$20
    jmp.w BattleShowPoints
.L6:
    ldx.w target_record
    rep #$20
    lda.w fighter_hp,x
    cmp.w #$0000
    bne .L7
    jmp.w BattleDamageDone
.L7:
    cmp.w points_in_hand
    beq .L8
    bcc .L8
    jmp.w BattleTargetSurvives
.L8:
    ldx.w points_in_hand
    cpx.w #$0000
    beq BattleTargetStruckDown
    sep #$20
    tdc
    lda.w targets_left
    dec a
    tay
    lda.w turn_targets,y
    tay
    sty.b battle_work_table
    lda.b #$00
    sta.w points_kind
    jsr.w BattleEnterResult
    ldx.b battle_work_table
    cpx.w #$0003
    bcc BattleTargetStruckDown
    lda.b #$01
    sta.w any_enemy_falls
    sta.w enemy_falls_by_fighter,x
    tdc
    sta.w fighter_wanted_moves,x

; @routine C1:DE0A BattleTargetStruckDown
; WHAT IT DOES: Marks a target who loses his last hit points, and goes on to enter the damage.
; HOW: His turn is taken from him. For a party member, whatever enemies were aiming at him is marked as
; without an aim.
; The test for a blow of no damage would come here with A still 16 bits wide, and then the same bytes say
; something else (that test never succeeds, so this is not known to happen): the turns' marks are written
; two at a time, the look at who was aiming at him changes nothing (the store has become an instruction
; that does nothing), and in place of the last mark the processor is told to wait for the next interrupt;
; after that the bytes run on into the routine for a target who lives.
; WAITS: no; for a blow of no damage, the next interrupt.
; Entry: the target chosen, his number at $0E. Exit: Y's low byte the target.
    %at($C1DE0A, $C1DE0A)
BattleTargetStruckDown:
    tdc
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    tax
    tdc
    sta.w turn_clock_marks,x
    cpx.w #$0003
    bcs .L3
    stz.w turn_clock_marks,x
    tdc
    tay
    ldx.b battle_work_table
.L1:
    txa
    cmp.w enemy_aims,y
    bne .L2
    lda.b #$FF
    sta.w enemy_script_marks,y
.L2:
    iny
    cpy.w #$0008
    bcc .L1
.L3:
    lda.b #$01
    sta.w chosen_count
    bra BattleShowDamage

; @routine C1:DE3C BattleTargetSurvives
; WHAT IT DOES: Enters damage that leaves the target standing.
; HOW: At most 9999 again, then a loss of hit points in the battle's list, then the list shown.
; WAITS: no.
; Entry: the damage in its place, the target chosen. Exit: Y's low byte the target.
    %at($C1DE3C, $C1DE3C)
BattleTargetSurvives:
    sep #$20
    ldx.w #$270F
    cpx.w points_in_hand
    bcs .L1
    stx.w points_in_hand
.L1:
    tdc
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    tay
    lda.b #$00
    sta.w points_kind
    jsr.w BattleEnterResult

; @routine C1:DE5B BattleShowDamage
; WHAT IT DOES: Marks the target's place in the list shown as a loss of hit points and enters it.
; HOW: Kind 3 is that loss.
; WAITS: no.
; Entry: the damage in its place, the target chosen. Exit: Y's low byte the target.
    %at($C1DE5B, $C1DE5B)
BattleShowDamage:
    tdc
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    tay
    jsr.w BattleTargetSlot
    ldx.b battle_work_table
    lda.b #$03
    sta.w shown_points+2,x

; @routine C1:DE6F BattleShowPoints
; WHAT IT DOES: Enters the points in the list shown, and adds them to the attack's whole damage.
; HOW: The whole is what draining attacks and those that hit again and again ask for afterwards.
; WAITS: no.
; Entry: the points in their place, the target's place in the list at $0E. Exit: nothing.
    %at($C1DE6F, $C1DE6F)
BattleShowPoints:
    rep #$20
    lda.w points_in_hand
    ldx.b battle_work_table
    sta.w shown_points,x
    clc
    adc.w action_whole_damage
    sta.w action_whole_damage
    tdc
    sep #$20

; @routine C1:DE83 BattleDamageDone
; WHAT IT DOES: Nothing: the common end of the routines that enter damage.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1DE83, $C1DE83)
BattleDamageDone:
    tdc
    sep #$20
    rts

; @routine C1:E895 BattleFetchMissKind
; WHAT IT DOES: Fetches how a miss of this attack looks and enters it as a miss.
; HOW: Two calls. Nothing is known to reach it.
; WAITS: no.
; Entry: the target chosen. Exit: nothing.
    %at($C1E895, $C1E895)
BattleFetchMissKind:
    jsr.w BattleFetchMissFlags
    jsr.w BattleEnterMiss

; @routine C1:E89B BattleDrainDone
; WHAT IT DOES: Nothing: the end of the draining attack.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E89B, $C1E89B)
BattleDrainDone:
    tdc
    sep #$20
    rts

; @routine C1:E89F BattleTargetSlot
; WHAT IT DOES: Finds the target's place in the list of numbers shown.
; HOW: 4 bytes for each fighter, 44 for each page of the list.
; WAITS: no.
; Entry: target and page in their places. Exit: the place at $0E; A only its high byte; the carry of the
; sum.
    %at($C1E89F, $C1E89F)
BattleTargetSlot:
    tdc
    tax
    stx.b battle_work_table
    lda.w struck_fighter
    asl a
    asl a
    sta.b battle_work_table
    lda.w shown_page
    tax
    stx.b battle_factor_or_divisor
    ldx.w #$002C
    stx.b battle_factor_or_dividend
    jsr.w BattleMultiply
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_table
    sta.b battle_work_table
    rts

; @routine C1:E8C0 BattleAttackerSlot
; WHAT IT DOES: Finds the attacker's place in the list of numbers shown.
; HOW: As for the target.
; WAITS: no.
; Entry: attacker and page in their places. Exit: the place at $10; the carry of the sum.
    %at($C1E8C0, $C1E8C0)
BattleAttackerSlot:
    tdc
    tax
    stx.b battle_work_fifth
    lda.w turn_actor
    asl a
    asl a
    sta.b battle_work_fifth
    lda.w shown_page
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$002C
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_fifth
    sta.b battle_work_fifth
    rts

; @routine C1:E8E1 BattleUnusedReturn
; WHAT IT DOES: Nothing. Nothing is known to call it.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1E8E1, $C1E8E1)
BattleUnusedReturn:
    rts

; @routine C1:E8E2 BattleEnterMiss
; WHAT IT DOES: Enters for the target that the attack missed or did nothing.
; HOW: Of the attack's two bits for this, one is for a target the attack does nothing to and one for a
; plain miss; if the one asked about is set, the display is told to show something else as well.
; WAITS: no.
; Entry: the two bits in the third number, 1 at $1C to ask for the first of them; the target chosen.
; Exit: nothing.
    %at($C1E8E2, $C1E8E2)
BattleEnterMiss:
    tdc
    lda.b added_effect_value_1
    cmp.b #$01
    bne .L1
    lda.b attack_number_3
    and.b #$40
    sta.b attack_number_3
    bra .L2
.L1:
    lda.b attack_number_3
    and.b #$80
    sta.b attack_number_3
.L2:
    tdc
    lda.b attack_number_3
    bit.b #$80
    beq .L3
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    lda.b #$05
    sta.w shown_points+2,x
    tdc
    sta.w shown_points,x
    sta.w shown_points+1,x
    tdc
    lda.w struck_fighter
    tay
    lda.b #$20
    sta.w points_kind
    jsr.w BattleEnterResult
    lda.w action_attack_look
    ora.b #$40
    sta.w action_attack_look
    bra .L5
.L3:
    lda.b attack_number_3
    bit.b #$40
    beq .L4
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    lda.b #$05
    sta.w shown_points+2,x
    tdc
    sta.w shown_points,x
    sta.w shown_points+1,x
    tdc
    lda.w struck_fighter
    tay
    lda.b #$20
    sta.w points_kind
    jsr.w BattleEnterResult
    lda.w action_attack_look
    ora.b #$40
    sta.w action_attack_look
    bra .L5
.L4:
    jsr.w BattleTargetSlot
    lda.b battle_work_table
    tax
    lda.b #$05
    sta.w shown_points+2,x
    tdc
    sta.w shown_points,x
    sta.w shown_points+1,x
    tdc
    lda.w struck_fighter
    tay
    lda.b #$20
    sta.w points_kind
    jsr.w BattleEnterResult
.L5:
    rts

; @routine C1:E9A3 BattleFindAttacker
; WHAT IT DOES: Finds the record of the fighter who acts.
; HOW: 128 bytes for each fighter.
; WAITS: no.
; Entry: the fighter's number in its place; the carry goes through the product. Exit: the offset in its
; place; the carry.
    %at($C1E9A3, $C1E9A3)
BattleFindAttacker:
    tdc
    lda.w turn_actor
    tax
    stx.b battle_factor_or_divisor
    lda.b #$80
    tax
    stx.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w attacker_record
    rts

; @routine C1:E9B8 BattleFindTarget
; WHAT IT DOES: Takes the last of the targets still to be dealt with and finds his record.
; HOW: The count of targets is the place in the list; the caller lowers it.
; WAITS: no.
; Entry: the list of targets; the carry goes through the product. Exit: number and offset in their
; places; A only its high byte; the carry.
    %at($C1E9B8, $C1E9B8)
BattleFindTarget:
    tdc
    lda.w targets_left
    dec a
    tax
    lda.w turn_targets,x
    sta.w struck_fighter
    tax
    stx.b battle_factor_or_divisor
    lda.b #$80
    tax
    stx.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.w target_record
    rts

; @routine C1:EB68 BattleAddUpResults
; WHAT IT DOES: Adds up the parts of an action that strikes in several parts, so that one number is shown
; for each fighter.
; HOW: Each page is added to the one before, from the last back to the first. The kind of a result goes
; along if there is one, but a miss on the earlier page stays unless the later page has a miss too. Only
; the enemies are done: the count begins at the fourth fighter. Then each of them is held to 9999; a
; negative number, points given, counts as more and becomes 9999 as well.
; WAITS: no.
; Entry: the number of pages after the first in the third number, not 0; the carry goes through the first
; product. Exit: A only its high byte; the carry set.
    %at($C1EB68, $C1EB68)
BattleAddUpResults:
    tdc
    tax
    stx.b battle_work_fifth
    stx.b battle_work_sixth
    lda.b #$0C
    sta.b battle_work_fifth
    lda.b attack_number_3
    sta.b battle_work_sixth
.L1:
    rep #$20
    lda.b battle_work_sixth
    sta.b battle_factor_or_dividend
    lda.w #$002C
    sta.b battle_factor_or_divisor
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.b battle_work_fifth
    tax
    lda.w shown_points,x
    clc
    adc.w shown_results_before,x
    sta.w shown_results_before,x
    lda.w shown_points+2,x
    cmp.w #$0000
    beq .L3
    lda.w shown_points+2,x
    cmp.w #$0005
    beq .L2
    lda.w shown_results_before+2,x
    cmp.w #$0005
    beq .L3
    lda.w shown_points+2,x
.L2:
    sta.w shown_results_before+2,x
.L3:
    tdc
    sep #$20
    dec.b battle_work_sixth
    lda.b battle_work_sixth
    bne .L1
    lda.b attack_number_3
    sta.b battle_work_sixth
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$2C
    bcc .L1
    ldx.w #$000C
    stx.b battle_work_fifth
.L4:
    ldx.b battle_work_fifth
    rep #$20
    lda.w shown_points,x
    cmp.w #$270F
    bcc .L5
    lda.w #$270F
    sta.w shown_points,x
.L5:
    tdc
    sep #$20
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$2C
    bcc .L4
    rts

; @routine C1:EBF8 BattleEnterResult
; WHAT IT DOES: Enters what a fighter loses or gains in the battle's own list.
; HOW: 4 bytes for each fighter, 44 for each part of the action. A gain is a negative loss. The flags
; share the fourth byte of the entry; the word before them is the points.
; WAITS: no.
; Entry: Y the fighter, points and flags in their places; the carry goes through the product. Exit: A
; only its high byte, Y the place in the list.
    %at($C1EBF8, $C1EBF8)
BattleEnterResult:
    tdc
    lda.w points_kind
    sta.w result_flags_entered
    bit.b #$80
    beq .L1
    rep #$20
    lda.w points_in_hand
    eor.w #$FFFF
    inc a
    sta.w points_in_hand
    tdc
    sep #$20
.L1:
    lda.w attack_step_number
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$002C
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    tya
    asl a
    asl a
    clc
    adc.b battle_product_or_quotient
    tay
    rep #$20
    lda.w points_in_hand
    sta.w fighter_point_changes,y
    tdc
    sep #$20
    lda.w result_flags_entered
    sta.w fighter_point_changes+3,y
    rts

; @routine C1:EC39 BattleDropMisses
; WHAT IT DOES: Takes out of the battle's list all points of a fighter for whom any part of the action
; was without effect.
; HOW: The three parts of the list are looked at side by side. An enemy is also no longer marked as
; struck down.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1EC39, $C1EC39)
BattleDropMisses:
    tdc
    tax
    tay
.L1:
    lda.w fighter_point_changes+3,y
    bit.b #$20
    bne .L2
    lda.w fighter_point_changes+47,y
    bit.b #$20
    bne .L2
    lda.w fighter_point_changes+91,y
    bit.b #$20
    bne .L2
    bra .L3
.L2:
    tdc
    sta.w fighter_point_changes,y
    sta.w fighter_point_changes+1,y
    sta.w fighter_point_changes+44,y
    sta.w fighter_point_changes+45,y
    sta.w fighter_point_changes+88,y
    sta.w fighter_point_changes+89,y
    cpx.w #$0003
    bcc .L3
    sta.w any_enemy_falls
    sta.w enemy_falls_by_fighter,x
    sta.w enemy_gone_by_fighter,x
.L3:
    inx
    iny
    iny
    iny
    iny
    cpy.w #$002C
    bcc .L1
    rts

; @routine C1:EC7F BattleEnterPoints
; WHAT IT DOES: Takes the losses and gains of an action off the fighters' hit points and magic points.
; HOW: For each of the 11 fighters the three parts of the list are gone through, first those for hit
; points, then those for magic points; if the first part is for magic points, the hit points are left
; alone. The points stay between 0 and the most he can have. A fighter without hit points is marked as
; fallen, an enemy's experience and what he leaves are collected, and his magic points are not looked at.
; The list is empty afterwards.
; WAITS: no.
; Entry: the battle's list. Exit: A only its high byte; the carry.
    %at($C1EC7F, $C1EC7F)
BattleEnterPoints:
    jsr.w BattleDropMisses
    tdc
    tax
    tay
.L1:
    lda.w fighter_point_changes+3,y
    bit.b #$40
    beq .L2
    jmp.w .L10
.L2:
    rep #$20
    lda.w fighter_point_changes+2,y
    bit.w #$4000
    bne .L3
    lda.w fighter_hp,x
    sec
    sbc.w fighter_point_changes,y
    sta.w fighter_hp,x
.L3:
    lda.w fighter_point_changes+46,y
    bit.w #$4000
    bne .L4
    lda.w fighter_hp,x
    sec
    sbc.w fighter_point_changes+44,y
    sta.w fighter_hp,x
.L4:
    lda.w fighter_point_changes+90,y
    bit.w #$4000
    bne .L5
    lda.w fighter_hp,x
    sec
    sbc.w fighter_point_changes+88,y
    sta.w fighter_hp,x
.L5:
    lda.w fighter_hp,x
    bmi .L6
    cmp.w #$0000
    beq .L6
    cmp.w fighter_max_hp,x
    bcc .L9
    lda.w fighter_max_hp,x
    bra .L9
.L6:
    tdc
    sep #$20
    lda.w fighter_down_state,x
    bit.b #$80
    bne .L8
    phy
    tya
    lsr a
    lsr a
    tay
    lda.w who_stands,y
    ply
    cmp.b #$FF
    beq .L8
    cpy.w #$000C
    bcc .L7
    phx
    phy
    tya
    lsr a
    lsr a
    sta.b battle_work_table
    jsl BattleCollectSpoils
    ply
    plx
.L7:
    lda.w fighter_down_state,x
    ora.b #$80
    sta.w fighter_down_state,x
.L8:
    rep #$20
    tdc
    sta.w fighter_hp,x
    tdc
    sep #$20
    bra .L16
.L9:
    sta.w fighter_hp,x
    tdc
    sep #$20
.L10:
    rep #$20
    lda.w fighter_point_changes+2,y
    bit.w #$4000
    beq .L11
    lda.w fighter_mp,x
    sec
    sbc.w fighter_point_changes,y
    sta.w fighter_mp,x
.L11:
    lda.w fighter_point_changes+46,y
    bit.w #$4000
    beq .L12
    lda.w fighter_mp,x
    sec
    sbc.w fighter_point_changes+44,y
    sta.w fighter_mp,x
.L12:
    lda.w fighter_point_changes+90,y
    bit.w #$4000
    beq .L13
    lda.w fighter_mp,x
    sec
    sbc.w fighter_point_changes+88,y
    sta.w fighter_mp,x
.L13:
    lda.w fighter_mp,x
    bmi .L14
    cmp.w fighter_most_magic_points,x
    bcc .L15
    lda.w fighter_most_magic_points,x
    bra .L15
.L14:
    tdc
.L15:
    sta.w fighter_mp,x
    tdc
    sep #$20
.L16:
    rep #$20
    tya
    clc
    adc.w #$0004
    tay
    txa
    clc
    adc.w #$0080
    tax
    tdc
    sep #$20
    cpx.w #$0580
    bcs .L17
    jmp.w .L1
.L17:
    jsl BattleClearResults
    rts
