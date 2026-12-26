; What a battle brings: collected as the enemies fall, and told to the player at the end.

; @routine FD:ABA2 BattleCollectSpoils
; WHAT IT DOES: Collects what a fallen enemy leaves: experience, money, technique points and perhaps an item.
; HOW: His record of 7 bytes has them. An enemy with a certain mark, or one already collected, leaves
; nothing. If the item he drops is not the one he can be robbed of, he leaves it nine times out of ten and
; only if he still has it; if both are the same, he always leaves it. Two lists of three items each keep what
; was left, no item twice.
; WAITS: no.
; Entry: the fighter's number at $0E. Exit: nothing.
    %at($FDABA2, $FDABA2)
BattleCollectSpoils:
    tdc
    ldx.b battle_work_table
    lda.w fighter_place_flags,x
    bit.b #$40
    beq .L1
    jmp.w .L10
.L1:
    lda.w who_takes_part,x
    cmp.b #$FF
    bne .L2
    jmp.w .L10
.L2:
    tax
    stx.b battle_factor_or_dividend
    ldx.w #$0007
    stx.b battle_factor_or_divisor
    jsl BattleFarMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_work_item
    tdc
    lda.b battle_work_table
    sec
    sbc.b #$03
    tax
    stx.b battle_work_record
    rep #$20
    ldx.b battle_work_item
    lda.l enemy_loot_records,x
    clc
    adc.w spoils_experience
    sta.w spoils_experience
    lda.l enemy_loot_records+2,x
    clc
    adc.w spoils_money
    sta.w spoils_money
    tdc
    sep #$20
    lda.l enemy_loot_records+6,x
    rep #$20
    clc
    adc.w spoils_technique_points
    bcc .L3
    sep #$20
    inc.w spoils_technique_points+2
    rep #$20
.L3:
    sta.w spoils_technique_points
    tdc
    sep #$20
    lda.l enemy_loot_records+4,x
    beq .L6
    sta.b battle_work_fifth
    cmp.l enemy_loot_records+5,x
    beq .L7
    ldx.b battle_work_record
    lda.w loot_marks_or_member_checked+3,x
    bit.b #$40
    beq .L6
    tdc
    tax
    lda.b #$64
    jsl BattleFarRandom
    cmp.b #$5A
    bcs .L6
    tdc
    tay
.L4:
    lda.w spoils_items,y
    beq .L5
    cmp.b battle_work_fifth
    beq .L6
    iny
    cpy.w #$0003
    bcc .L4
    bra .L6
.L5:
    lda.b battle_work_fifth
    sta.w spoils_items,y
    lda.w spoils_to_tell
    ora.b #$20
    sta.w spoils_to_tell
.L6:
    bra .L10
.L7:
    tdc
    tay
.L8:
    lda.w spoils_items+3,y
    beq .L9
    cmp.b battle_work_fifth
    beq .L10
    iny
    cpy.w #$0003
    bcc .L8
    bra .L10
.L9:
    lda.b battle_work_fifth
    sta.w spoils_items+3,y
    lda.w spoils_to_tell
    ora.b #$20
    sta.w spoils_to_tell
.L10:
    rtl

; @routine FD:AD17 BattleTellSpoils
; WHAT IT DOES: Tells the player what a battle has brought: experience, technique points, money, items, new
; levels and new techniques.
; HOW: A mark says what there is to tell; each number or name goes to the place the display reads before the
; message is asked for. An item's number goes to another place than the rest.
; WAITS: as long as the display's messages do.
; Entry: the spoils, the lists of what is new; A only its high byte. Exit: the carry set.
    %at($FDAD17, $FDAD17)
BattleTellSpoils:
    stz.w pair_techniques_place
    lda.w spoils_to_tell
    bit.b #$80
    beq .L1
    ldx.w spoils_experience
    beq .L1
    stx.w message_number
    stz.w message_number_high
    lda.b #$00
    jsl BattleGfxMessageEntry
.L1:
    lda.w spoils_to_tell
    bit.b #$10
    beq .L3
    lda.w spoils_technique_points+2
    ldx.w spoils_technique_points
    bne .L2
    beq .L3
.L2:
    stx.w message_number
    sta.w message_number_high
    lda.b #$01
    jsl BattleGfxMessageEntry
.L3:
    lda.w spoils_to_tell
    bit.b #$40
    beq .L4
    ldx.w spoils_money
    beq .L4
    stx.w message_number
    stz.w message_number_high
    lda.b #$02
    jsl BattleGfxMessageEntry
.L4:
    lda.w spoils_to_tell
    bit.b #$20
    beq .L7
    tdc
    tay
.L5:
    lda.w spoils_items,y
    beq .L6
    sta.l message_value
    lda.b #$03
    phy
    jsl BattleGfxMessageEntry
    ply
.L6:
    iny
    cpy.w #$0006
    bcc .L5
.L7:
    tdc
    tax
    stx.w attacker_record
.L8:
    ldx.w attacker_record
    lda.w who_stands,x
    cmp.b #$FF
    bne .L9
    jmp.w .L15
.L9:
    ldx.w attacker_record
    lda.w member_level_news,x
    bit.b #$80
    beq .L10
    ldx.w attacker_record
    lda.w who_stands,x
    sta.w message_number
    lda.b #$04
    jsl BattleGfxMessageEntry
    ldx.w attacker_record
    dec.w levels_reached,x
    lda.w levels_reached,x
    cmp.b #$00
    bne .L9
.L10:
    ldx.w attacker_record
    lda.w member_tech_news,x
    bit.b #$08
    beq .L12
    tdc
    lda.w attacker_record
    asl a
    asl a
    asl a
    sta.w tech_news_place
.L11:
    lda.w tech_news_place
    tax
    lda.w member_techniques_new,x
    cmp.b #$FF
    beq .L12
    ldx.w attacker_record
    lda.w who_stands,x
    sta.w message_number
    tdc
    lda.w tech_news_place
    tax
    lda.w member_techniques_new,x
    sta.w message_technique
    lda.b #$05
    jsl BattleGfxMessageEntry
    lda.w tech_news_place
    inc a
    sta.w tech_news_place
    and.b #$07
    beq .L12
    bra .L11
.L12:
    ldx.w attacker_record
    lda.w member_tech_news,x
    bit.b #$04
    beq .L14
.L13:
    tdc
    lda.w pair_techniques_place
    tax
    lda.w pair_techniques_new,x
    cmp.b #$FF
    beq .L14
    sta.w message_number
    lda.b #$06
    jsl BattleGfxMessageEntry
    lda.w pair_techniques_place
    inc a
    sta.w pair_techniques_place
    bra .L13
.L14:
    ldx.w attacker_record
    lda.w member_tech_news,x
    bit.b #$02
    beq .L15
    lda.w triple_technique_new
    sta.w message_number
    lda.b #$07
    jsl BattleGfxMessageEntry
.L15:
    lda.w attacker_record
    inc a
    sta.w attacker_record
    cmp.b #$03
    bcs .L16
    jmp.w .L8
.L16:
    rtl

; @routine FD:B201 BattleExperienceToMoney
; WHAT IT DOES: Turns the experience of a battle into money if a member wears the accessory for it.
; HOW: The experience is added to the money, and the marks for the messages are changed to fit.
; WAITS: no.
; Entry: the count of such accessories, the spoils. Exit: nothing.
    %at($FDB201, $FDB201)
BattleExperienceToMoney:
    lda.w money_for_experience
    beq .L1
    rep #$20
    lda.w spoils_experience
    clc
    adc.w spoils_money
    sta.w spoils_money
    tdc
    sta.w spoils_experience
    sep #$20
    lda.w spoils_to_tell
    and.b #$7F
    ora.b #$40
    sta.w spoils_to_tell
.L1:
    rtl
