; What experience brings after a battle: levels, and the figures that grow with them.

; @routine C1:F623 BattleGainLevel
; WHAT IT DOES: Puts the experience in hand toward a character's next level, and if he reaches it raises his
; figures.
; HOW: Hit points and magic points grow by steps from their own tables. The other figures are worked out
; from their first value and the character's growth in hundredths of a point for each level, so nothing is
; lost by rounding. Speed does not grow with levels. The figures stop at 99, speed at 50.
; WAITS: no.
; Entry: the experience left to give, the place of the character's record. Exit: what is left in its place.
    %at($C1F623, $C1F623)
BattleGainLevel:
    jsr.w BattleSpendExperience
    lda.w level_reached
    cmp.b #$00
    beq .L1
    jmp.w .L4
.L1:
    jsr.w BattleRaiseMostPoints
    tdc
    ldx.w growing_record
    lda.w battle_work_first,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0007
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    lda.b battle_product_or_quotient
    rep #$20
    clc
    adc.w #ver($25FA,$22B7)
    sta.w growth_place
    tdc
    sep #$20
    ldx.w growth_place
    lda.l battle_data_bank,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w growing_record
    lda.w battle_work_sixth,x
    dec a
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w growing_record
    lda.w saved_first_strength,x
    tax
    stx.b battle_factor_or_dividend
    clc
    adc.b battle_product_or_quotient
    ldx.w growing_record
    sta.w saved_strength,x
    ldx.w growth_place
    lda.l item_entry_1,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w growing_record
    lda.w battle_work_sixth,x
    dec a
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w growing_record
    lda.w battle_kept_number,x
    tax
    stx.b battle_factor_or_dividend
    clc
    adc.b battle_product_or_quotient
    ldx.w growing_record
    sta.w battle_work_fourth,x
    ldx.w growth_place
    lda.l item_entry_3,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w growing_record
    lda.w battle_work_sixth,x
    dec a
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w growing_record
    lda.w battle_division_rest,x
    tax
    stx.b battle_factor_or_dividend
    clc
    adc.b battle_product_or_quotient
    ldx.w growing_record
    sta.w saved_accuracy,x
    ldx.w growth_place
    lda.l item_entry_4,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w growing_record
    lda.w battle_work_sixth,x
    dec a
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w growing_record
    lda.w saved_first_evasion,x
    tax
    stx.b battle_factor_or_dividend
    clc
    adc.b battle_product_or_quotient
    ldx.w growing_record
    sta.w battle_work_fifth,x
    ldx.w growth_place
    lda.l battle_data_bank+5,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w growing_record
    lda.w battle_work_sixth,x
    dec a
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w growing_record
    lda.w saved_first_magic,x
    tax
    stx.b battle_factor_or_dividend
    clc
    adc.b battle_product_or_quotient
    ldx.w growing_record
    sta.w battle_work_table,x
    ldx.w growth_place
    lda.l battle_data_bank+6,x
    tax
    stx.b battle_factor_or_dividend
    ldx.w growing_record
    lda.w battle_work_sixth,x
    dec a
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0064
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.w growing_record
    lda.w saved_first_magic_defence,x
    tax
    stx.b battle_factor_or_dividend
    clc
    adc.b battle_product_or_quotient
    ldx.w growing_record
    sta.w saved_magic_defence,x
    tdc
    tay
    ldx.w growing_record
.L2:
    lda.w saved_strength,x
    cmp.b #$63
    bcc .L3
    lda.b #$63
    sta.w saved_strength,x
.L3:
    inx
    iny
    cpy.w #$0007
    bcc .L2
    lda.b #$32
    ldx.w growing_record
    cmp.w saved_speed,x
    bcs .L4
    lda.b #$32
    sta.w saved_speed,x
.L4:
    rts

; @routine C1:F7B9 BattleSpendExperience
; WHAT IT DOES: Takes the experience in hand off what a character still wants for his next level, and raises
; the level when it is enough.
; HOW: One level at a time; what is left stays in hand for another call. A new level sets what the next one
; takes, from a table, marks the member for the messages and counts his levels. At level 99 the rest is
; thrown away and nothing more is wanted. For a fallen character nothing happens at all.
; WAITS: no.
; Entry: the experience left to give, the place of the character's record. Exit: the answer in its place, 0
; for a new level, 255 for none.
    %at($C1F7B9, $C1F7B9)
BattleSpendExperience:
    lda.b #$FF
    sta.w level_reached
    ldx.w growing_record
    lda.w saved_states,x
    and.b #$80
    beq .L1
    jmp.w .L5
.L1:
    ldx.w growing_record
    lda.w battle_work_sixth,x
    cmp.b #$63
    bcc .L2
    tdc
    tax
    stx.w spoils_experience
    lda.w spoils_to_tell
    ora.b #$80
    sta.w spoils_to_tell
    jmp.w .L6
.L2:
    lda.w spoils_to_tell
    ora.b #$80
    sta.w spoils_to_tell
    rep #$20
    ldx.w growing_record
    lda.w spoils_experience
    cmp.w record_experience_wanted,x
    bcc .L4
    tdc
    sep #$20
    lda.b #$00
    sta.w level_reached
    rep #$20
    lda.w spoils_experience
    sec
    sbc.w record_experience_wanted,x
    sta.w spoils_experience
    tdc
    sep #$20
    lda.w battle_work_sixth,x
    inc a
    sta.w battle_work_sixth,x
    ldx.w attacker_record
    lda.w member_level_news,x
    ora.b #$80
    sta.w member_level_news,x
    ldx.w growing_record
    lda.b #$63
    cmp.w battle_work_sixth,x
    bcs .L3
    sta.w battle_work_sixth,x
    ldx.w attacker_record
.L3:
    ldx.w growing_record
    lda.w battle_work_sixth,x
    asl a
    tax
    rep #$20
    lda.l experience_for_level,x
    ldx.w growing_record
    sta.w record_experience_wanted,x
    ldx.w attacker_record
    inc.w levels_reached,x
    bra .L5
.L4:
    lda.w record_experience_wanted,x
    sec
    sbc.w spoils_experience
    sta.w record_experience_wanted,x
    stz.w spoils_experience
.L5:
    tdc
    sep #$20
    ldx.w growing_record
    lda.w battle_work_sixth,x
    cmp.b #$63
    bcc .L6
    tdc
    sta.w record_experience_wanted,x
    sta.w battle_product_or_quotient,x
.L6:
    rts

; @routine C1:F871 BattleRaiseMostPoints
; WHAT IT DOES: Raises the most hit points and magic points of a character for his new level.
; HOW: Two tables with four steps for each character: up to which level, and how many points a level gives.
; At most 999 hit points and 99 magic points.
; WAITS: no.
; Entry: the place of the character's record, the new level in it. Exit: the carry set if the magic points
; reached 99.
    %at($C1F871, $C1F871)
BattleRaiseMostPoints:
    tdc
    tax
    stx.b battle_work_fifth
.L1:
    tdc
    ldx.w growing_record
    lda.w battle_work_first,x
    asl a
    asl a
    asl a
    clc
    adc.b battle_work_fifth
    tax
    stx.b battle_work_first
    lda.l hit_point_growth,x
    ldx.w growing_record
    cmp.w battle_work_sixth,x
    bcc .L3
    tdc
    ldx.b battle_work_first
    lda.l hit_point_growth+1,x
    rep #$20
    ldx.w growing_record
    clc
    adc.w saved_most_hit_points,x
    sta.w saved_most_hit_points,x
    cmp.w #$03E7
    bcc .L2
    lda.w #$03E7
    sta.w saved_most_hit_points,x
.L2:
    tdc
    tax
    stx.b battle_work_fifth
    bra .L4
.L3:
    sep #$20
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    bra .L1
.L4:
    tdc
    sep #$20
.L5:
    tdc
    ldx.w growing_record
    lda.w battle_work_first,x
    asl a
    asl a
    asl a
    clc
    adc.b battle_work_fifth
    tax
    stx.b battle_work_first
    lda.l magic_point_growth,x
    ldx.w growing_record
    cmp.w battle_work_sixth,x
    bcc .L6
    tdc
    ldx.b battle_work_first
    lda.l magic_point_growth+1,x
    rep #$20
    ldx.w growing_record
    clc
    adc.w saved_most_magic_points,x
    sta.w saved_most_magic_points,x
    cmp.w #$0063
    bcc .L7
    lda.w #$0063
    sta.w saved_most_magic_points,x
    bra .L7
.L6:
    sep #$20
    inc.b battle_work_fifth
    inc.b battle_work_fifth
    bra .L5
.L7:
    tdc
    sep #$20
    rts

; @routine C1:F908 BattleAddExperience
; WHAT IT DOES: Adds the experience of the battle to all a character has.
; HOW: A number of three bytes that is meant to stop at 9999999. When it goes past, the high byte is set to
; that of the limit, and the two low ones only if they are higher than the limit's.
; WAITS: no.
; Entry: X the place of the character's record, the experience in its place. Exit: nothing.
    %at($C1F908, $C1F908)
BattleAddExperience:
    rep #$20
    lda.w saved_experience,x
    clc
    adc.w spoils_experience
    sta.w saved_experience,x
    bcc .L1
    sep #$20
    inc.w saved_experience_high,x
.L1:
    tdc
    sep #$20
    lda.w saved_experience_high,x
    cmp.b #$98
    bcc .L2
    lda.b #$98
    sta.w saved_experience_high,x
    rep #$20
    lda.w saved_experience,x
    cmp.w #$9680
    bcc .L2
    lda.w #$967F
    sta.w saved_experience,x
.L2:
    tdc
    sep #$20
    rts

; @routine C1:F93E BattleShareRewards
; WHAT IT DOES: Gives the party the experience and technique points of a battle that was won.
; HOW: Each of the three members who still stands gets all of the experience, not a share. Then come the
; technique points, and at last the characters who stayed behind.
; WAITS: no.
; Entry: the battle's experience and technique points. Exit: A only its high byte.
    %at($C1F93E, $C1F93E)
BattleShareRewards:
    ldx.w spoils_experience
    phx
    stz.w levels_reached
    lda.w who_stands
    bmi .L2
    ldx.w #$5E2D
    jsr.w BattleAddExperience
.L1:
    ldx.w #$0000
    stx.w attacker_record
    ldx.w #$5E2D
    stx.w growing_record
    ldx.w #$5EAD
    stx.w second_growing_record
    ldx.w #$5F2D
    stx.w third_growing_record
    jsr.w BattleGainLevel
    ldx.w spoils_experience
    cpx.w #$0000
    bne .L1
.L2:
    plx
    stx.w spoils_experience
    phx
    stz.w levels_reached+1
    lda.w who_stands+1
    bmi .L4
    ldx.w #$5EAD
    jsr.w BattleAddExperience
.L3:
    ldx.w #$0001
    stx.w attacker_record
    ldx.w #$5EAD
    stx.w growing_record
    ldx.w #$5F2D
    stx.w second_growing_record
    ldx.w #$5E2D
    stx.w third_growing_record
    jsr.w BattleGainLevel
    ldx.w spoils_experience
    cpx.w #$0000
    bne .L3
.L4:
    plx
    stx.w spoils_experience
    phx
    stz.w levels_reached+2
    lda.w who_stands+2
    bmi .L6
    ldx.w #$5F2D
    jsr.w BattleAddExperience
.L5:
    ldx.w #$0002
    stx.w attacker_record
    ldx.w #$5F2D
    stx.w growing_record
    ldx.w #$5E2D
    stx.w second_growing_record
    ldx.w #$5EAD
    stx.w third_growing_record
    jsr.w BattleGainLevel
    ldx.w spoils_experience
    cpx.w #$0000
    bne .L5
.L6:
    plx
    stx.w spoils_experience
    jsr.w BattleLearnTechniques
    jsr.w BattleShareWithReserve
    rts

; @routine C1:F9EA BattleRewardsUnusedReturn
; WHAT IT DOES: Nothing. Nothing is known to call it.
; HOW: It only returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1F9EA, $C1F9EA)
BattleRewardsUnusedReturn:
    rts

; @routine C1:F9EB BattleShareWithReserve
; WHAT IT DOES: Gives the characters who are with the party but not in the battle three quarters of the
; experience.
; HOW: Each has a bit in the byte of characters who have joined; those in the battle are passed over. Their
; saved records are used directly. Only one level is worked out for each, however much experience there
; is; what would be left after it is lost, though it is in the sum of all his experience.
; WAITS: no.
; Entry: the battle's experience; the carry goes through the first product. Exit: A only its high byte.
    %at($C1F9EB, $C1F9EB)
BattleShareWithReserve:
    ldx.w #$0003
    stx.w attacker_record
    tdc
    tax
    stx.w reserve_bits_left
    stx.b battle_work_fighter
    lda.w members_joined
    sta.w reserve_bits_left
.L1:
    lda.w reserve_bits_left
    bpl .L2
    ldx.b battle_work_fighter
    lda.w member_place_of,x
    bpl .L2
    stx.b battle_factor_or_divisor
    ldy.w #$0050
    sty.b battle_factor_or_dividend
    jsr.w BattleMultiply
    rep #$20
    lda.b battle_product_or_quotient
    clc
    adc.w #$2600
    sta.w growing_record
    tdc
    sep #$20
    ldx.w spoils_experience
    phx
    stx.b battle_factor_or_dividend
    lda.b #$0F
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$0014
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    ldx.b battle_product_or_quotient
    stx.w spoils_experience
    ldx.w growing_record
    jsr.w BattleAddExperience
    jsr.w BattleGainLevel
    plx
    stx.w spoils_experience
    tdc
    sep #$20
.L2:
    lda.w reserve_bits_left
    asl a
    sta.w reserve_bits_left
    inc.b battle_work_fighter
    lda.b battle_work_fighter
    cmp.b #$07
    bcc .L1
    rts
