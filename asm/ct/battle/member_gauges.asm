; The party's gauges and menu entries: starting them, taking them back, and how long the next wait is.

; @routine C1:B3F9 BattleTakeMenuFromMember
; WHAT IT DOES: Closes the menu of a party member who can no longer act: down, asleep, confused or stopped.
; HOW: Only if the menu was given to him. His gauge, his entry in the menu and an item already chosen are
; taken back, and the display closes the window.
; WAITS: as long as the display's service does.
; Entry: x the member; A's high byte makes the low bits of the offset of his record. Exit: nothing.
    %at($C1B3F9, $C1B3F9)
BattleTakeMenuFromMember:
    txa
    rep #$20
    xba
    lsr a
    tay
    tdc
    sep #$20
    lda.w fighter_down_state,y
    bit.b #$80
    bne .L1
    lda.w fighter_barrier_states,y
    ora.w fighter_gear_barriers,y
    bit.b #$80
    bne .L1
    lda.w fighter_ailments,y
    bit.b #$86
    beq .L2
.L1:
    lda.w member_ready,x
    cmp.b #$00
    beq .L2
    stz.w member_ready,x
    txa
    sta.b menu_member
    tdc
    stx.b partner_in_hand
    lda.b partner_in_hand
    stz.w turn_clock_marks,x
    asl a
    asl a
    asl a
    sec
    sbc.b partner_in_hand
    tax
    stz.w member_menu_entries,x
    lda.b #$02
    jsr.w BattleGfxServiceEntry
    jsr.w BattleGiveBackChosenItem
.L2:
    rts

; @routine C1:B70D BattleMenuNothing
; WHAT IT DOES: Nothing. Nothing is known to reach it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B70D, $C1B70D)
BattleMenuNothing:
    rts

; @routine C1:B70E BattleGiveAllMenus
; WHAT IT DOES: Lets all three party members act at once.
; HOW: Marks the gauges as full and the three menu entries as open with an order given.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1B70E, $C1B70E)
BattleGiveAllMenus:
    lda.b #$81
    sta.w member_ready
    sta.w member_ready+1
    sta.w member_ready+2
    lda.b #$41
    sta.w member_menu_entries
    sta.w member_menu_entries+7
    sta.w member_menu_entries+14
    rts

; @routine C1:B725 BattleSetUpFixedOrders
; WHAT IT DOES: Sets the menu entries of the party for a battle whose first orders are given by the game.
; HOW: 21 bytes, three entries of 7, out of one of several tables, by the number the event gave.
; WAITS: no.
; Entry: A's high byte goes into the index. Exit: nothing.
    %at($C1B725, $C1B725)
BattleSetUpFixedOrders:
    stz.w command_queue
    lda.b #$01
    sta.w command_queue_length
    lda.b #$00
    sta.w gauge_wait_shown
    sta.w gauge_wait_shown+1
    sta.w gauge_wait_shown+2
    lda.b #$30
    sta.w gauge_length_shown
    sta.w gauge_length_shown+1
    sta.w gauge_length_shown+2
    lda.w fixed_orders_number
    asl a
    tax
    rep #$20
    lda.l fixed_order_places,x
    tax
    tdc
    sep #$20
    tay
.L1:
    lda.l extra_layer_3_tiles,x
    sta.w member_menu_entries,y
    inx
    iny
    cpy.w #$0015
    bcc .L1
    rts

; @routine C1:B7F2 BattleCloseAllMenus
; WHAT IT DOES: Closes the command windows of all three party members.
; HOW: The display's service, once for each.
; WAITS: as long as the service does.
; Entry: nothing. Exit: A's high byte as the last call left it.
    %at($C1B7F2, $C1B7F2)
BattleCloseAllMenus:
    tdc
    sta.b menu_member
    lda.b #$02
    jsr.w BattleGfxServiceEntry
    lda.b #$01
    sta.b menu_member
    lda.b #$02
    jsr.w BattleGfxServiceEntry
    lda.b #$02
    sta.b menu_member
    lda.b #$02
    jsr.w BattleGfxServiceEntry
    rts

; @routine C1:B961 BattleCloseMenuFar
; WHAT IT DOES: Closes one member's command window, for code in another bank.
; HOW: The display's service.
; WAITS: as long as the service does.
; Entry: the member in the service's place; A's high byte goes on. Exit: A's high byte as the service left
; it.
    %at($C1B961, $C1B961)
BattleCloseMenuFar:
    lda.b #$02
    jsr.w BattleGfxServiceEntry
    rtl

; @routine C1:BD6F BattleSpeedStatesOnWait
; WHAT IT DOES: Shortens or lengthens a fighter's wait for the next turn by the states that change speed.
; HOW: Bit 7 of the fourth state byte, from the state or from equipment, halves it; the slow state doubles
; it, up to 255. It is never 0. For party members the display's two copies follow.
; WAITS: no.
; Entry: x the fighter. Exit: A the wait, high byte 0; y the low byte of the record's offset; carry false for
; a party member.
    %at($C1BD6F, $C1BD6F)
BattleSpeedStatesOnWait:
    rep #$20
    txa
    xba
    lsr a
    tay
    tdc
    sep #$20
    lda.w fighter_help_states,y
    ora.w fighter_gear_help,y
    bit.b #$80
    beq .L1
    lda.w turn_waits,x
    lsr a
    sta.w turn_waits,x
.L1:
    lda.w fighter_ailments,y
    bit.b #$20
    beq .L3
    lda.w turn_waits,x
    asl a
    bcc .L2
    lda.b #$FF
.L2:
    sta.w turn_waits,x
.L3:
    lda.w turn_waits,x
    bne .L4
    inc a
    sta.w turn_waits,x
.L4:
    cpx.w #$0003
    bcs .L5
    lda.w turn_waits,x
    sta.w gauge_wait_shown,x
    sta.w gauge_length_shown,x
.L5:
    rts

; @routine C1:BDB3 BattleRestartGaugesAfterTech
; WHAT IT DOES: Ends the turn of everybody who took part in a tech: orders forgotten, menus shut, gauges from
; 0.
; HOW: Each one's wait is the usual one plus some tenths of it, as the tech's tables say: a number for the
; first and second in one byte, for the third in another. For the first the 10 to divide by is not stored:
; the product routine leaves 0 there, the division gives 0, and his wait is never longer than usual. The
; display's second copy of the wait is not written for him either.
; WAITS: no.
; Entry: the tech and who takes part. Exit: nothing.
    %at($C1BDB3, $C1BDB3)
BattleRestartGaugesAfterTech:
    tdc
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    asl a
    tax
    rep #$20
    lda.l member_order_places,x
    tax
    tdc
    sep #$20
    stz.w battle_work_first,x
    stz.w figure_page_byte,x
    stz.w battle_work_fighter,x
    stz.w battle_work_fighter+1,x
    stz.w battle_work_item,x
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    tax
    lda.b #$01
    sta.w member_ready,x
    stz.w member_ready,x
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    jsr.w BattleSpeedStatesOnWait
    txy
    tdc
    lda.w turn_action
    tax
    lda.l two_member_waits,x
    lsr a
    lsr a
    lsr a
    lsr a
    and.b #$0F
    tax
    lda.w turn_waits,y
    cmp.b #$FF
    beq .L2
    tdc
    stx.b battle_factor_or_dividend
    lda.w turn_waits,y
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.w turn_waits,y
    bcc .L1
    lda.b #$FF
.L1:
    sta.w turn_waits,y
.L2:
    sta.w gauge_length_shown,y
    lda.w turn_clock_marks,y
    beq .L3
    lda.b #$01
    sta.w turn_clock_marks,y
    tdc
    sta.w member_ready,y
    sty.b battle_factor_or_divisor
    ldy.w #$0007
    sty.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldy.b battle_product_or_quotient
    tdc
    sta.w member_menu_entries,y
.L3:
    lda.w tech_characters+1
    cmp.b #$FF
    bne .L4
    jmp.w .L11
.L4:
    tax
    lda.w member_place_of,x
    tax
    lda.b #$01
    sta.w member_ready,x
    stz.w member_ready,x
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    jsr.w BattleSpeedStatesOnWait
    txy
    tdc
    lda.w turn_action
    tax
    lda.l two_member_waits,x
    and.b #$0F
    tax
    lda.w turn_waits,y
    cmp.b #$FF
    beq .L6
    tdc
    stx.b battle_factor_or_dividend
    lda.w turn_waits,y
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.w turn_waits,y
    bcc .L5
    lda.b #$FF
.L5:
    sta.w turn_waits,y
.L6:
    sta.w gauge_wait_shown,y
    sta.w gauge_length_shown,y
    lda.w turn_clock_marks,y
    beq .L7
    lda.b #$01
    sta.w turn_clock_marks,y
    tdc
    sta.w member_ready,y
    sty.b battle_factor_or_divisor
    ldy.w #$0007
    sty.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldy.b battle_product_or_quotient
    tdc
    sta.w member_menu_entries,y
.L7:
    lda.w tech_characters+2
    cmp.b #$FF
    bne .L8
    jmp.w .L11
.L8:
    tax
    lda.w member_place_of,x
    tax
    lda.b #$01
    sta.w member_ready,x
    stz.w member_ready,x
    lda.w usual_turn_waits,x
    sta.w turn_waits,x
    jsr.w BattleSpeedStatesOnWait
    txy
    tdc
    lda.w turn_action
    tax
    lda.l third_member_waits,x
    and.b #$0F
    tax
    lda.w turn_waits,y
    cmp.b #$FF
    beq .L10
    tdc
    stx.b battle_factor_or_dividend
    lda.w turn_waits,y
    tax
    stx.b battle_factor_or_divisor
    jsr.w BattleMultiply
    ldx.b battle_product_or_quotient
    stx.b battle_factor_or_dividend
    ldx.w #$000A
    stx.b battle_factor_or_divisor
    jsr.w BattleDivide
    lda.b battle_product_or_quotient
    clc
    adc.w turn_waits,y
    bcc .L9
    lda.b #$FF
.L9:
    sta.w turn_waits,y
.L10:
    sta.w gauge_wait_shown,y
    sta.w gauge_length_shown,y
    lda.w turn_clock_marks,y
    beq .L11
    lda.b #$01
    sta.w turn_clock_marks,y
    tdc
    sta.w member_ready,y
    sty.b battle_factor_or_divisor
    ldy.w #$0007
    sty.b battle_factor_or_dividend
    jsr.w BattleMultiply
    ldy.b battle_product_or_quotient
    tdc
    sta.w member_menu_entries,y
.L11:
    rts
