; The lists of techs in the battle menu: alone, with one partner, with two; who takes part, and what it
; costs.

; @routine C1:C96A BattleListSingleTechs
; WHAT IT DOES: Makes the menu's list of the techs a party member can use alone.
; HOW: Each character has a range of tech numbers and a byte of bits for those he knows. An entry of 7 bytes
; holds the tech, its reach, its area and what it costs. Techs he does not know leave their entry as it is.
; WAITS: no.
; Entry: the member in the scratch place. Exit: nothing.
    %at($C1C96A, $C1C96A)
BattleListSingleTechs:
    tdc
    tax
    stx.b battle_work_first
    stx.b battle_work_second
    stx.b battle_work_table
    lda.b battle_work_item
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L1
    jmp.w .L4
.L1:
    sta.b battle_work_first
    tax
    lda.l character_tech_ranges,x
    sta.b battle_work_second
    lda.l character_tech_ranges+1,x
    sta.b battle_work_table
    lda.b battle_work_second
    rep #$20
    asl a
    sta.b battle_work_fighter
    tdc
    sep #$20
    lda.b battle_work_item
    rep #$20
    asl a
    tax
    lda.l member_tech_list_places,x
    sta.b battle_work_record
    tdc
    sep #$20
    ldx.b battle_work_first
    lda.w techs_known,x
    sta.b battle_work_fourth
.L2:
    lda.b battle_work_fourth
    and.b #$80
    beq .L3
    lda.b battle_work_second
    jsr.w BattleTechCharacters
    tdc
    ldx.b battle_work_fighter
    lda.l tech_reach+1,x
    and.b #$3F
    ldx.b battle_work_record
    sta.w battle_work_fighter,x
    ldx.b battle_work_fighter
    lda.l tech_reach,x
    ldx.b battle_work_record
    sta.w figure_page_byte,x
    ldx.b battle_work_record
    lda.b battle_work_second
    sta.w battle_work_first,x
    ldx.b battle_work_record
    lda.b #$FF
    sta.w battle_work_fighter+1,x
    sta.w saved_most_hit_points,x
    sta.w battle_work_item,x
    tdc
    lda.b battle_work_second
    jsr.w BattleTechCostFirst
    tay
    tdc
    lda.w tech_characters
    jsr.w BattleEnterSingleCost
    lda.b #$FF
    ldx.b battle_work_record
    sta.w battle_work_record,x
.L3:
    lda.b battle_work_fourth
    asl a
    sta.b battle_work_fourth
    rep #$20
    lda.b battle_work_record
    clc
    adc.w #$0007
    sta.b battle_work_record
    inc.b battle_work_fighter
    inc.b battle_work_fighter
    tdc
    sep #$20
    inc.b battle_work_second
    lda.b battle_work_second
    cmp.b battle_work_table
    bcc .L2
.L4:
    rts

; @routine C1:CA1A BattleListDoubleTechs
; WHAT IT DOES: Makes the menu's list of the double techs a party member can use with those who are there.
; HOW: Goes through all 45 of them, three to a byte of the bits for those that are known. At most six are
; listed, with both costs and the partner's number.
; WAITS: no.
; Entry: the member in the scratch place. Exit: nothing.
    %at($C1CA1A, $C1CA1A)
BattleListDoubleTechs:
    tdc
    tax
    stx.b battle_work_second
    stx.b battle_work_first
    stx.b battle_work_fifth
    stx.b battle_work_table
    stx.b partner_in_hand
    lda.b battle_work_item
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L1
    jmp.w .L8
.L1:
    lda.b #$39
    sta.b battle_work_second
    lda.b #$66
    sta.b battle_work_table
    lda.b battle_work_second
    rep #$20
    asl a
    sta.b battle_work_fighter
    tdc
    sep #$20
    lda.b battle_work_item
    rep #$20
    asl a
    tax
    lda.l member_tech_list_places,x
    sta.b battle_work_record
    tdc
    sep #$20
    ldx.b battle_work_first
    lda.w group_techs_known,x
    sta.b battle_work_fourth
.L2:
    lda.b battle_work_fourth
    and.b #$80
    beq .L3
    lda.b battle_work_second
    jsr.w BattleTechCharacters
    tdc
    lda.w tech_characters
    cmp.b #$FF
    beq .L3
    tax
    lda.w member_place_of,x
    bmi .L3
    tdc
    lda.w tech_characters+1
    cmp.b #$FF
    beq .L3
    tax
    lda.w member_place_of,x
    bmi .L3
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    cmp.b battle_work_item
    beq .L4
    lda.w tech_characters+1
    tax
    lda.w member_place_of,x
    cmp.b battle_work_item
    beq .L4
.L3:
    jmp.w .L6
.L4:
    tdc
    ldx.b battle_work_fighter
    lda.l tech_reach+1,x
    and.b #$3F
    ldx.b battle_work_record
    sta.w record_armour_defence,x
    ldx.b battle_work_fighter
    lda.l tech_reach,x
    ldx.b battle_work_record
    sta.w double_tech_entry+1,x
    ldx.b battle_work_record
    lda.b battle_work_second
    sta.w double_tech_entry,x
    ldx.b battle_work_record
    lda.b #$FF
    sta.w double_tech_entry+3,x
    sta.w double_tech_entry+5,x
    sta.w record_accessory_switches,x
    tdc
    lda.b battle_work_second
    jsr.w BattleTechCostFirst
    tay
    tdc
    lda.w tech_characters
    jsr.w BattleEnterDoubleCost
    tdc
    lda.b battle_work_second
    jsr.w BattleTechCostSecond
    tay
    tdc
    lda.w tech_characters+1
    jsr.w BattleEnterDoubleCost
    lda.w tech_characters+1
    tax
    lda.w member_place_of,x
    cmp.b battle_work_item
    bne .L5
    lda.w tech_characters
    tax
    lda.w member_place_of,x
.L5:
    ora.b #$F0
    ldx.b battle_work_record
    sta.w double_tech_entry+4,x
    inc.b partner_in_hand
    lda.b partner_in_hand
    cmp.b #$06
    bcs .L8
    rep #$20
    lda.b battle_work_record
    clc
    adc.w #$0007
    sta.b battle_work_record
    tdc
    sep #$20
.L6:
    lda.b battle_work_fourth
    asl a
    sta.b battle_work_fourth
    inc.b battle_work_second
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$03
    bcc .L7
    ldx.b battle_work_first
    inx
    stx.b battle_work_first
    lda.w group_techs_known,x
    sta.b battle_work_fourth
    stz.b battle_work_fifth
.L7:
    rep #$20
    inc.b battle_work_fighter
    inc.b battle_work_fighter
    lda.b battle_work_third
    clc
    adc.w #$000C
    sta.b battle_work_third
    tdc
    sep #$20
    lda.b battle_work_second
    cmp.b battle_work_table
    bcs .L8
    jmp.w .L2
.L8:
    rts

; @routine C1:CB48 BattleTechCostFirst
; WHAT IT DOES: Gives the MP the first of those who use a tech pays.
; HOW: The sixth byte of the tech's 11 names an entry in the table of costs.
; WAITS: no.
; Entry: A the tech; the carry goes into the product's leftover. Exit: A the cost, high byte 0.
    %at($C1CB48, $C1CB48)
BattleTechCostFirst:
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l tech_data_records+5,x
    and.b #$7F
    tax
    lda.l tech_costs,x
    rts

; @routine C1:CB61 BattleTechCostSecond
; WHAT IT DOES: Gives the MP the second of those who use a tech pays.
; HOW: As for the first, with the seventh byte.
; WAITS: no.
; Entry: A the tech; the carry goes into the product's leftover. Exit: A the cost, high byte 0.
    %at($C1CB61, $C1CB61)
BattleTechCostSecond:
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l tech_data_records+6,x
    and.b #$7F
    tax
    lda.l tech_costs,x
    rts

; @routine C1:CB7A BattleTechCostThird
; WHAT IT DOES: Gives the MP the third of those who use a tech pays.
; HOW: As for the first, with the eighth byte.
; WAITS: no.
; Entry: A the tech; the carry goes into the product's leftover. Exit: A the cost, high byte 0.
    %at($C1CB7A, $C1CB7A)
BattleTechCostThird:
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l tech_data_records+7,x
    and.b #$7F
    tax
    lda.l tech_costs,x
    rts

; @routine C1:CB93 BattleTechCharacters
; WHAT IT DOES: Finds the characters who take part in a tech.
; HOW: The first byte of the tech's 11 names one of the groups of three; 255 is nobody.
; WAITS: no.
; Entry: A the tech; the carry goes into the product's leftover. Exit: the three characters; A's high byte 0;
; the carry of three times the group's number as a byte.
    %at($C1CB93, $C1CB93)
BattleTechCharacters:
    tax
    stx.b battle_factor_or_dividend
    lda.b #$0B
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    lda.l tech_data_records,x
    and.b #$7F
    sta.b battle_product_or_quotient
    asl a
    clc
    adc.b battle_product_or_quotient
    tax
    lda.l tech_groups,x
    sta.w tech_characters
    lda.l tech_groups+1,x
    sta.w tech_characters+1
    lda.l tech_groups+2,x
    sta.w tech_characters+2
    rts

; @routine C1:CBC3 BattleEnterSingleCost
; WHAT IT DOES: Enters the cost of a tech used alone into the member's list.
; HOW: Which byte of the entry depends on his place in the party.
; WAITS: no.
; Entry: A the character, y the cost. Exit: nothing.
    %at($C1CBC3, $C1CBC3)
BattleEnterSingleCost:
    tax
    lda.w member_place_of,x
    bne .L1
    lda.w member_accessories
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w battle_work_fighter+1,x
    bra .L3
.L1:
    cmp.b #$01
    bne .L2
    lda.w member_accessories+1
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w saved_most_hit_points,x
    bra .L3
.L2:
    lda.w member_accessories+2
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w battle_work_item,x
.L3:
    rts

; @routine C1:CBF6 BattleSaveMp
; WHAT IT DOES: Lowers an MP cost for one who wears something that saves MP.
; HOW: Accessory A2 halves it, A3 makes it a quarter, each half rounded up. With any other it stays.
; WAITS: no.
; Entry: A the accessory, y the cost. Exit: y the cost; carry true only for an accessory above A3.
    %at($C1CBF6, $C1CBF6)
BattleSaveMp:
    cmp.b #$A2
    bne .L1
    tya
    lsr a
    bra .L2
.L1:
    cmp.b #$A3
    bne .L3
    tya
    lsr a
    adc.b #$00
    lsr a
.L2:
    adc.b #$00
    tay
.L3:
    rts

; @routine C1:CC0B BattleEnterDoubleCost
; WHAT IT DOES: Enters what one of two pays for a double tech into the list.
; HOW: Which byte of the entry depends on his place in the party.
; WAITS: no.
; Entry: A the character, y the cost. Exit: the carry of the compare with the accessory.
    %at($C1CC0B, $C1CC0B)
BattleEnterDoubleCost:
    tax
    lda.w member_place_of,x
    bne .L1
    lda.w member_accessories
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w double_tech_entry+3,x
    bra .L3
.L1:
    cmp.b #$01
    bne .L2
    lda.w member_accessories+1
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w double_tech_entry+5,x
    bra .L3
.L2:
    lda.w member_accessories+2
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w record_accessory_switches,x
.L3:
    rts

; @routine C1:CC3E BattleEnterTripleCost
; WHAT IT DOES: Enters what one of three pays for a triple tech into the list.
; HOW: Which byte of the entry depends on his place in the party.
; WAITS: no.
; Entry: A the character, y the cost. Exit: the carry of the compare with the accessory.
    %at($C1CC3E, $C1CC3E)
BattleEnterTripleCost:
    tax
    lda.w member_place_of,x
    bne .L1
    lda.w member_accessories
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w triple_tech_entry+3,x
    bra .L3
.L1:
    cmp.b #$01
    bne .L2
    lda.w member_accessories+1
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w triple_tech_entry+5,x
    bra .L3
.L2:
    lda.w member_accessories+2
    jsr.w BattleSaveMp
    tya
    ldx.b battle_work_record
    sta.w triple_tech_entry+6,x
.L3:
    rts

; @routine C1:CC71 BattlePayMp
; WHAT IT DOES: Takes the MP for a tech from one of those who use it.
; HOW: The cost is lowered by what he wears. Nobody checks here that he has as much.
; WAITS: no.
; Entry: A the character, or 255 for nobody; y the cost. Exit: A's high byte as it was for nobody, else 0;
; the carry false if more was taken than there was.
    %at($C1CC71, $C1CC71)
BattlePayMp:
    cmp.b #$FF
    beq .L3
    tax
    lda.w member_place_of,x
    bne .L1
    lda.w member_accessories
    jsr.w BattleSaveMp
    tya
    rep #$20
    sta.b battle_work_table
    lda.w fighter_mp
    sec
    sbc.b battle_work_table
    sta.w fighter_mp
    tdc
    sep #$20
    bra .L3
.L1:
    cmp.b #$01
    bne .L2
    lda.w member_accessories+1
    jsr.w BattleSaveMp
    tya
    rep #$20
    sta.b battle_work_table
    lda.w second_member_mp
    sec
    sbc.b battle_work_table
    sta.w second_member_mp
    tdc
    sep #$20
    bra .L3
.L2:
    lda.w member_accessories+2
    jsr.w BattleSaveMp
    tya
    rep #$20
    sta.b battle_work_table
    lda.w third_member_mp
    sec
    sbc.b battle_work_table
    sta.w third_member_mp
    tdc
    sep #$20
    bra .L3
.L3:
    rts

; @routine C1:CCCB BattleListTripleTechs
; WHAT IT DOES: Finds the one triple tech the party can use and puts it into the member's list.
; HOW: Goes through all 15 of them until the first whose three characters are all there and that is known.
; Its three costs are entered, and the two partners in the halves of one byte.
; WAITS: no.
; Entry: the member in the scratch place. Exit: nothing.
    %at($C1CCCB, $C1CCCB)
BattleListTripleTechs:
    tdc
    tax
    stx.b battle_work_second
    stx.b battle_work_table
    stx.b battle_work_first
    stx.b battle_work_fifth
    stx.b partner_in_hand
    lda.b battle_work_item
    tax
    lda.w who_stands,x
    cmp.b #$FF
    bne .L1
    jmp.w .L10
.L1:
    tax
    lda.b #$66
    sta.b battle_work_second
    lda.b #$75
    sta.b battle_work_table
    lda.b battle_work_second
    rep #$20
    asl a
    sta.b battle_work_fighter
    tdc
    sep #$20
    lda.b battle_work_item
    rep #$20
    asl a
    tax
    lda.l member_tech_list_places,x
    sta.b battle_work_record
    tdc
    sep #$20
    ldx.b battle_work_first
    lda.w group_techs_known+15,x
    sta.b battle_work_fourth
.L2:
    lda.b battle_work_fourth
    and.b #$80
    bne .L3
    jmp.w .L8
.L3:
    lda.b battle_work_second
    jsr.w BattleTechCharacters
    tdc
    lda.w tech_characters
    cmp.b #$FF
    beq .L4
    tax
    lda.w member_place_of,x
    bmi .L4
    tdc
    lda.w tech_characters+1
    cmp.b #$FF
    beq .L4
    tax
    lda.w member_place_of,x
    bmi .L4
    lda.w tech_characters+2
    cmp.b #$FF
    beq .L4
    tax
    lda.w member_place_of,x
    bpl .L5
.L4:
    jmp.w .L8
.L5:
    ldx.b battle_work_fighter
    lda.l tech_reach+1,x
    and.b #$3F
    ldx.b battle_work_record
    sta.w triple_tech_entry+2,x
    ldx.b battle_work_fighter
    lda.l tech_reach,x
    ldx.b battle_work_record
    sta.w triple_tech_entry+1,x
    ldx.b battle_work_record
    lda.b battle_work_second
    sta.w triple_tech_entry,x
    ldx.b battle_work_record
    lda.b #$FF
    sta.w triple_tech_entry+3,x
    sta.w triple_tech_entry+5,x
    sta.w triple_tech_entry+6,x
    tdc
    lda.b battle_work_second
    jsr.w BattleTechCostFirst
    tay
    tdc
    lda.w tech_characters
    jsr.w BattleEnterTripleCost
    tdc
    lda.b battle_work_second
    jsr.w BattleTechCostSecond
    tay
    tdc
    lda.w tech_characters+1
    jsr.w BattleEnterTripleCost
    tdc
    lda.b battle_work_second
    jsr.w BattleTechCostThird
    tay
    tdc
    lda.w tech_characters+2
    jsr.w BattleEnterTripleCost
    lda.w tech_characters+2
    tax
    lda.w member_place_of,x
    cmp.b battle_work_item
    bne .L6
    lda.w tech_characters
    tax
    lda.w member_place_of,x
.L6:
    asl a
    asl a
    asl a
    asl a
    sta.b battle_work_first
    lda.w tech_characters+1
    tax
    lda.w member_place_of,x
    cmp.b battle_work_item
    bne .L7
    lda.w tech_characters
    tax
    lda.w member_place_of,x
.L7:
    ora.b battle_work_first
    ldx.b battle_work_record
    sta.w triple_tech_entry+4,x
    bra .L10
.L8:
    rep #$20
    lda.b battle_work_record
    clc
    adc.w #$0007
    inc.b battle_work_fighter
    inc.b battle_work_fighter
    tdc
    sep #$20
    inc.b battle_work_second
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$01
    bcc .L9
    ldx.b battle_work_first
    inx
    stx.b battle_work_first
    lda.w group_techs_known+15,x
    sta.b battle_work_fourth
    stz.b battle_work_fifth
.L9:
    lda.b battle_work_second
    cmp.b battle_work_table
    bcs .L10
    jmp.w .L2
.L10:
    rts
