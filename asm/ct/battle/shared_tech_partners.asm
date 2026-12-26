; Whether the partners of a double or triple tech that waits can still take part.

; @routine C1:B575 BattleDropOrdersWithoutPartner
; WHAT IT DOES: Takes orders back from members who wait for a shared tech whose partner can no longer act.
; HOW: Three groups of three are made, one for each member: himself and the partners his menu entry names,
; two in the halves of one byte. If anybody in a group is down, asleep, confused or stopped, everybody in it
; is marked, and a routine elsewhere takes the marked ones' menus and orders back. A member without partners
; is checked too.
; WAITS: as long as closing the menus does.
; Entry: the menu entries. Exit: A's high byte as the last call left it.
    %at($C1B575, $C1B575)
BattleDropOrdersWithoutPartner:
    tdc
    tax
    lda.b #$FF
.L1:
    sta.w order_groups,x
    inx
    cpx.w #$0009
    bcc .L1
    tdc
    sta.w order_groups
    inc a
    sta.w order_groups+3
    inc a
    sta.w order_groups+6
    stz.w members_to_withdraw
    stz.w members_to_withdraw+1
    stz.w members_to_withdraw+2
    lda.w member_menu_entries+5
    and.b #$0F
    cmp.b #$0F
    beq .L3
    cmp.b #$01
    bne .L2
    sta.w order_groups+1
    bra .L3
.L2:
    cmp.b #$02
    bne .L3
    sta.w order_groups+2
.L3:
    lda.w member_menu_entries+12
    and.b #$0F
    cmp.b #$0F
    beq .L5
    cmp.b #$00
    bne .L4
    sta.w order_groups+5
    bra .L5
.L4:
    cmp.b #$02
    bne .L5
    sta.w order_groups+4
.L5:
    lda.w member_menu_entries+19
    and.b #$0F
    cmp.b #$0F
    beq .L7
    cmp.b #$00
    bne .L6
    sta.w order_groups+7
    bra .L7
.L6:
    cmp.b #$01
    bne .L7
    sta.w order_groups+8
.L7:
    lda.w member_menu_entries+5
    and.b #$F0
    cmp.b #$F0
    beq .L9
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$01
    bne .L8
    sta.w order_groups+1
    bra .L9
.L8:
    cmp.b #$02
    bne .L9
    sta.w order_groups+2
.L9:
    lda.w member_menu_entries+12
    and.b #$F0
    cmp.b #$F0
    beq .L11
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$00
    bne .L10
    sta.w order_groups+5
    bra .L11
.L10:
    cmp.b #$02
    bne .L11
    sta.w order_groups+4
.L11:
    lda.w member_menu_entries+19
    and.b #$F0
    cmp.b #$F0
    beq .L13
    lsr a
    lsr a
    lsr a
    lsr a
    cmp.b #$00
    bne .L12
    sta.w order_groups+7
    bra .L13
.L12:
    cmp.b #$01
    bne .L13
    sta.w order_groups+8
.L13:
    tdc
    tax
.L14:
    lda.w order_groups,x
    bmi .L15
    jsl BattleCanTakePart
    lda.w fighter_cannot_act
    bne .L16
.L15:
    inx
    cpx.w #$0003
    bcc .L14
    bra .L18
.L16:
    lda.b #$01
    sta.w members_to_withdraw
    lda.w order_groups+1
    bmi .L17
    lda.b #$01
    sta.w members_to_withdraw+1
.L17:
    lda.w order_groups+2
    bmi .L18
    lda.b #$01
    sta.w members_to_withdraw+2
.L18:
    tdc
    tax
.L19:
    lda.w order_groups+3,x
    bmi .L20
    jsl BattleCanTakePart
    lda.w fighter_cannot_act
    bne .L21
.L20:
    inx
    cpx.w #$0003
    bcc .L19
    bra .L23
.L21:
    lda.b #$01
    sta.w members_to_withdraw+1
    lda.w order_groups+4
    bmi .L22
    lda.b #$01
    sta.w members_to_withdraw+2
.L22:
    lda.w order_groups+5
    bmi .L23
    lda.b #$01
    sta.w members_to_withdraw
.L23:
    tdc
    tax
.L24:
    lda.w order_groups+6,x
    bmi .L25
    jsl BattleCanTakePart
    lda.w fighter_cannot_act
    bne .L26
.L25:
    inx
    cpx.w #$0003
    bcc .L24
    bra .L28
.L26:
    lda.b #$01
    sta.w members_to_withdraw+2
    lda.w order_groups+7
    bmi .L27
    lda.b #$01
    sta.w members_to_withdraw
.L27:
    lda.w order_groups+8
    bmi .L28
    lda.b #$01
    sta.w members_to_withdraw+1
.L28:
    jsl BattlePartnersActedClose
    rts
