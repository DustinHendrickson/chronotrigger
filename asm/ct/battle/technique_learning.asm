; What the party learns from technique points after a battle: a member's own techniques, and those that two
; or three members have together.

; @routine C1:F205 BattleLearnTechniques
; WHAT IT DOES: Gives the party the technique points of a battle and finds the techniques they bring.
; HOW: Each member present who has not learned all takes the points for himself. Then the pairs the party
; can form and the whole three are looked up in a list of groups; for a group that is found, the
; techniques its members know enough for are added. What is new is left in lists for the messages.
; WAITS: no.
; Entry: the points of the battle, the party's records. Exit: the carry set.
    %at($C1F205, $C1F205)
BattleLearnTechniques:
    tdc
    tax
    lda.b #$FF
.L1:
    sta.w pair_techniques_new,x
    inx
    cpx.w #$000A
    bcc .L1
    sta.w triple_technique_new
    stz.w pair_techniques_place
    tdc
    sta.w battle_count_in_hand
.L2:
    tax
    lda.w who_stands,x
    cmp.b #$FF
    beq .L3
    lda.w battle_count_in_hand
    asl a
    asl a
    asl a
    tax
    stx.w tech_news_place
    lda.w battle_count_in_hand
    rep #$20
    sta.w attacker_record
    xba
    lsr a
    tax
    sta.b battle_work_first
    tdc
    sep #$20
    lda.w fighter_marks,x
    and.b #$10
    bne .L3
    lda.w fighter_record,x
    sta.w learning_character
    jsr.w BattleMemberTechniquePoints
.L3:
    inc.w battle_count_in_hand
    lda.w battle_count_in_hand
    cmp.b #$03
    bcc .L2
    jsr.w BattlePartyGroups
    tdc
    sta.w battle_count_in_hand
.L4:
    tdc
    ldx.w #ver($2778,$2435)
    stx.b battle_work_fighter
    stz.w group_in_hand
.L5:
    ldx.b battle_work_fighter
    lda.l battle_data_bank,x
    cmp.b #$FF
    beq .L7
    sta.b battle_work_second
    lda.w battle_count_in_hand
    tay
    lda.b battle_work_second
    cmp.w group_character_bits,y
    beq .L6
    inx
    inx
    inx
    inx
    inx
    stx.b battle_work_fighter
    inc.w group_in_hand
    bra .L5
.L6:
    ldx.b battle_work_fighter
    lda.l item_entry_1,x
    cmp.b #$FF
    beq .L7
    tdc
    lda.w group_in_hand
    rep #$20
    clc
    adc.w #$283E
    sta.b battle_work_first
    tdc
    sep #$20
    lda.w battle_count_in_hand
    tax
    lda.w group_character_bits,x
    sta.w group_bits_in_hand
    ldx.b battle_work_fighter
    lda.l item_entry_1,x
    sta.w group_technique_number
    ldx.b battle_work_fighter
    lda.l item_entry_2,x
    sta.w group_techniques_left
    ldx.b battle_work_fighter
    rep #$20
    lda.l item_entry_3,x
    sta.b battle_work_record
    tdc
    sep #$20
    jsr.w BattleLearnGroupTechniques
.L7:
    inc.w battle_count_in_hand
    lda.w battle_count_in_hand
    cmp.b #$04
    bcc .L4
    rts

; @routine C1:F2DB BattlePartyGroups
; WHAT IT DOES: Finds the groups the party can form: the three pairs and all three together.
; HOW: Each character has a bit, the first the highest. The three bits are put in order, the smallest first,
; and combined to four bytes.
; WAITS: no.
; Entry: the party's three characters, 255 for an empty place. Exit: nothing.
    %at($C1F2DB, $C1F2DB)
BattlePartyGroups:
    tdc
    sta.w fighter_checked_or_character_bits
    sta.w fighter_checked_or_character_bits+1
    sta.w walk_kept_for_answer
    lda.b #$80
    sta.b battle_work_third
    lda.w who_stands
    cmp.b #$FF
    beq .L3
.L1:
    cmp.b #$00
    beq .L2
    lsr.b battle_work_third
    dec a
    bra .L1
.L2:
    lda.b battle_work_third
    sta.w fighter_checked_or_character_bits
.L3:
    lda.b #$80
    sta.b battle_work_third
    lda.w who_stands+1
    cmp.b #$FF
    beq .L6
.L4:
    cmp.b #$00
    beq .L5
    lsr.b battle_work_third
    dec a
    bra .L4
.L5:
    lda.b battle_work_third
    sta.w fighter_checked_or_character_bits+1
.L6:
    lda.b #$80
    sta.b battle_work_third
    lda.w who_stands+2
    cmp.b #$FF
    beq .L9
.L7:
    cmp.b #$00
    beq .L8
    lsr.b battle_work_third
    dec a
    bra .L7
.L8:
    lda.b battle_work_third
    sta.w walk_kept_for_answer
.L9:
    lda.w fighter_checked_or_character_bits
    cmp.w fighter_checked_or_character_bits+1
    bcc .L10
    lda.w fighter_checked_or_character_bits
    tax
    lda.w fighter_checked_or_character_bits+1
    sta.w fighter_checked_or_character_bits
    txa
    sta.w fighter_checked_or_character_bits+1
.L10:
    lda.w fighter_checked_or_character_bits
    cmp.w walk_kept_for_answer
    bcc .L11
    lda.w fighter_checked_or_character_bits
    tax
    lda.w walk_kept_for_answer
    sta.w fighter_checked_or_character_bits
    txa
    sta.w walk_kept_for_answer
.L11:
    lda.w fighter_checked_or_character_bits+1
    cmp.w walk_kept_for_answer
    bcc .L12
    lda.w fighter_checked_or_character_bits+1
    tax
    lda.w walk_kept_for_answer
    sta.w fighter_checked_or_character_bits+1
    txa
    sta.w walk_kept_for_answer
.L12:
    lda.w fighter_checked_or_character_bits
    ora.w fighter_checked_or_character_bits+1
    sta.w group_character_bits
    lda.w fighter_checked_or_character_bits
    ora.w walk_kept_for_answer
    sta.w group_character_bits+1
    lda.w fighter_checked_or_character_bits+1
    ora.w walk_kept_for_answer
    sta.w group_character_bits+2
    lda.w fighter_checked_or_character_bits
    ora.w fighter_checked_or_character_bits+1
    ora.w walk_kept_for_answer
    sta.w group_character_bits+3
    rts

; @routine C1:F39A BattleMemberTechniquePoints
; WHAT IT DOES: Gives one member the technique points of the battle, and with them as many techniques as they
; are enough for.
; HOW: The record holds how many points are still wanted for the next technique. Each time that is reached
; the technique is learned and the rest counts for the one after it. The sum of all his points grows by the
; points of the battle and stops at 9999999. The battle's points are as before afterwards.
; WAITS: no.
; Entry: the character's number and the place of his record. Exit: A only its high byte.
    %at($C1F39A, $C1F39A)
BattleMemberTechniquePoints:
    ldx.w spoils_technique_points
    stx.b battle_kept_number
.L1:
    lda.b #$FF
    sta.w technique_learnt
    jsr.w BattleTryTechnique
    tdc
    lda.w technique_learnt
    cmp.b #$FF
    beq .L4
    lda.w learning_character
    rep #$20
    clc
    adc.w #$2830
    sta.b battle_work_fighter
    tdc
    sep #$20
    lda.w learning_character
    asl a
    rep #$20
    clc
    adc.w #ver($276A,$2427)
    sta.b battle_work_record
    tdc
    sep #$20
    ldx.b battle_work_first
    lda.w fighter_marks,x
    and.b #$10
    bne .L4
    jsr.w BattleLearnTechnique
    tdc
    lda.w learning_character
    rep #$20
    asl a
    asl a
    asl a
    asl a
    sta.b battle_work_third
    tdc
    sep #$20
    ldx.b battle_work_fighter
    lda.w battle_work_first,x
    asl a
    rep #$20
    clc
    adc.b battle_work_third
    tax
    lda.l points_for_technique,x
    ldx.b battle_work_first
    cmp.w fighter_points_wanted,x
    bcs .L2
    sta.b battle_factor_or_dividend
    lda.w fighter_points_wanted,x
    sta.w spoils_technique_points
    lda.b battle_factor_or_dividend
    sta.w fighter_points_wanted,x
    bra .L3
.L2:
    sec
    sbc.w fighter_points_wanted,x
    sta.w fighter_points_wanted,x
.L3:
    tdc
    sep #$20
    bra .L1
.L4:
    ldx.b battle_kept_number
    stx.w spoils_technique_points
    tdc
    rep #$20
    lda.w spoils_technique_points
    ldx.b battle_work_first
    clc
    adc.w fighter_technique_points,x
    sta.w fighter_technique_points,x
    bcc .L5
    sep #$20
    inc.w fighter_technique_points+2,x
.L5:
    sep #$20
    tdc
    rep #$20
    ldx.b battle_work_first
    lda.w fighter_technique_points,x
    cmp.w #$967F
    bcc .L6
    sep #$20
    lda.w fighter_technique_points+2,x
    cmp.b #$98
    bcc .L6
    lda.b #$7F
    sta.w fighter_technique_points,x
    lda.b #$96
    sta.w fighter_technique_points+1,x
    lda.b #$98
    sta.w fighter_technique_points+2,x
.L6:
    tdc
    sep #$20
    rts

; @routine C1:F45F BattleTryTechnique
; WHAT IT DOES: Puts the points in hand toward a member's next technique and tells whether he learns it.
; HOW: Some techniques can only be learned once the story has given the character leave; until then the
; points do nothing for them. If the points are enough, the record keeps for the moment what is left over;
; if not, how many are still wanted.
; WAITS: no.
; Entry: the character's number, the place of his record, the points. Exit: the answer in its place, 0 for
; learned, unchanged if not.
    %at($C1F45F, $C1F45F)
BattleTryTechnique:
    tdc
    lda.w learning_character
    asl a
    tax
    lda.l first_technique_numbers,x
    sta.b area_entry_or_evasion
    lda.w learning_character
    tax
    lda.w techniques_counted,x
    clc
    adc.b area_entry_or_evasion
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$000B
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l tech_data_records,x
    and.b #$80
    beq .L3
    tdc
    lda.w learning_character
    tay
    lda.b #$01
.L1:
    cpy.w #$0000
    beq .L2
    asl a
    dey
    bra .L1
.L2:
    and.l magic_taught
    bne .L3
    bra .L7
.L3:
    lda.w spoils_to_tell
    ora.b #$10
    sta.w spoils_to_tell
    tdc
    ldx.b battle_work_first
    rep #$20
    lda.w fighter_points_wanted,x
    cmp.w spoils_technique_points
    beq .L4
    bcs .L5
.L4:
    tdc
    sep #$20
    lda.b #$00
    sta.w technique_learnt
    rep #$20
    lda.w spoils_technique_points
    ldx.b battle_work_first
    sec
    sbc.w fighter_points_wanted,x
    sta.w fighter_points_wanted,x
    bra .L6
.L5:
    lda.w fighter_points_wanted,x
    sec
    sbc.w spoils_technique_points
    sta.w fighter_points_wanted,x
.L6:
    tdc
    sep #$20
.L7:
    rts

; @routine C1:F4DF BattleLearnTechnique
; WHAT IT DOES: Adds the next technique to those a member knows.
; HOW: Sets its bit in the byte of known techniques, notes it for the messages, and counts it. When the
; count reaches the character's number of techniques, he is marked as learning no more.
; WAITS: no.
; Entry: the places of the member's count and of the character's table entry; A only its high byte. Exit:
; nothing.
    %at($C1F4DF, $C1F4DF)
BattleLearnTechnique:
    lda.b #$80
    sta.b battle_work_third
    ldx.b battle_work_fighter
    lda.w battle_work_first,x
.L1:
    beq .L2
    lsr.b battle_work_third
    dec a
    bra .L1
.L2:
    ldx.b battle_work_fighter
    lda.w known_count_to_bits,x
    ora.b battle_work_third
    sta.w known_count_to_bits,x
    ldx.w attacker_record
    lda.w member_tech_news,x
    ora.b #$08
    sta.w member_tech_news,x
    lda.w learning_character
    tax
    lda.w techniques_counted,x
    clc
    adc.b area_entry_or_evasion
    ldx.w tech_news_place
    sta.w member_techniques_new,x
    inc.w tech_news_place
    ldx.b battle_work_fighter
    lda.w battle_work_first,x
    inc a
    sta.w battle_work_first,x
    ldx.b battle_work_record
    cmp.l item_entry_1,x
    bcc .L3
    ldx.b battle_work_first
    lda.w fighter_marks,x
    ora.b #$10
    sta.w fighter_marks,x
.L3:
    rts

; @routine C1:F533 BattleLearnGroupTechniques
; WHAT IT DOES: Finds which techniques of a group of two or three members are new.
; HOW: First the counts of techniques of the group's members are put side by side. Each of the group's
; techniques has three bytes, how many each member must know. One that is not known yet and for which all
; know enough is added, unless its record keeps it back; pairs and threes are noted apart for the messages.
; The note goes to the member who was dealt with last.
; WAITS: no.
; Entry: the group's bits, the place of its known techniques, its first technique, how many there are, and
; where the needs are listed. Exit: nothing.
    %at($C1F533, $C1F533)
BattleLearnGroupTechniques:
    tdc
    tax
    stx.b battle_work_fifth
    stx.b battle_work_sixth
    lda.w group_bits_in_hand
    sta.b battle_work_fourth
.L1:
    lda.b battle_work_fourth
    asl a
    sta.b battle_work_fourth
    bcc .L2
    ldx.b battle_work_sixth
    lda.w techniques_counted,x
    ldx.b battle_work_fifth
    sta.w known_by_character,x
    inc.b battle_work_fifth
.L2:
    inc.b battle_work_sixth
    lda.b battle_work_sixth
    cmp.b #$07
    bcc .L1
    ldx.b battle_work_fifth
    lda.b #$FF
    sta.w known_by_character,x
    lda.b #$80
    sta.w group_technique_bit
.L3:
    ldx.b battle_work_first
    lda.w battle_work_first,x
    and.w group_technique_bit
    beq .L4
    jmp.w .L9
.L4:
    tdc
    tax
    stx.b battle_work_table
    stx.b battle_work_fifth
    lda.b #$00
    sta.w group_knows_too_little
.L5:
    ldx.b battle_work_fifth
    lda.w known_by_character,x
    cmp.b #$FF
    beq .L7
    sta.b battle_work_table
    rep #$20
    lda.b battle_work_record
    clc
    adc.b battle_work_fifth
    tax
    tdc
    sep #$20
    lda.b battle_work_table
    cmp.l battle_data_bank,x
    bcs .L6
    lda.b #$FF
    sta.w group_knows_too_little
    bra .L9
.L6:
    inc.b battle_work_fifth
    bra .L5
.L7:
    tdc
    lda.w group_technique_number
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$000B
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l tech_data_records,x
    and.b #$80
    bne .L9
    ldx.b battle_work_first
    lda.w battle_work_first,x
    ora.w group_technique_bit
    sta.w battle_work_first,x
    lda.b battle_work_fifth
    cmp.b #$02
    bne .L8
    lda.w pair_techniques_place
    tax
    lda.w group_technique_number
    sta.w pair_techniques_new,x
    inc.w pair_techniques_place
    ldx.w attacker_record
    lda.w member_tech_news,x
    ora.b #$04
    sta.w member_tech_news,x
    bra .L9
.L8:
    lda.b battle_work_fifth
    cmp.b #$03
    bne .L9
    lda.w group_technique_number
    sta.w triple_technique_new
    ldx.w attacker_record
    lda.w member_tech_news,x
    ora.b #$02
    sta.w member_tech_news,x
.L9:
    inc.w group_technique_number
    rep #$20
    inc.b battle_work_record
    inc.b battle_work_record
    inc.b battle_work_record
    sep #$20
    lda.w group_technique_bit
    lsr a
    sta.w group_technique_bit
    dec.w group_techniques_left
    lda.w group_techniques_left
    cmp.b #$00
    beq .L10
    jmp.w .L3
.L10:
    rts
