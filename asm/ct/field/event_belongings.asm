; Event commands for menus, items and money, and for the hit and magic points of the party.

; @routine C0:3757 EventOpenMenu
; WHAT IT DOES: Event command $C8: opens one of the menu screens, such as a shop or the naming of somebody,
; and waits until it is left again.
; HOW: Notes which one and sets a flag for the main loop; when the screen has been left another flag is
; set, which this command clears.
; WAITS: for the menu, by stopping the script for the frame.
; Entry: y = the command. Exit: x = this command again, carry clear; or the next one, carry set.
    %at($C03757, $C03757)
EventOpenMenu:
    lda.b field_requests
    bit.b #$40
    bne .L2
    lda.b field_requests_done
    bit.b #$40
    bne .L1
    tyx
    inx
    lda.l script_data,x
    sta.b script_menu_wanted
    lda.b #$40
    tsb.b field_requests
    trb.b field_requests_done
    tyx
    clc
    rts
.L1:
    lda.b #$40
    trb.b field_requests_done
    tyx
    inx
    inx
    sec
    rts
.L2:
    tyx
    clc
    rts

; @routine C0:3780 EventIfItem
; WHAT IT DOES: Event command $C9: goes on if the party has an item, and jumps ahead if not.
; HOW: The battle bank is asked; it hands back 0 for no.
; WAITS: no.
; Entry: y = the command. Exit: x = where the script goes on, y's low byte = the item, carry set.
    %at($C03780, $C03780)
EventIfItem:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    lda.b #$00
    jsl BattleGiveOutside
    cmp.b #$00
    beq .L1
    ldx.b script_position_kept
    inx
    sec
    rts
.L1:
    ldx.b script_position_kept
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:37B1 EventAddItem
; WHAT IT DOES: Event command $CA: gives the party an item.
; HOW: The item's number is in the command; the common part does the rest.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte = the item, carry set.
    %at($C037B1, $C037B1)
EventAddItem:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept

; @routine C0:37BC EventGiveItem
; WHAT IT DOES: The common part of the two commands that give an item.
; HOW: The battle bank's service adds one to those the party has.
; WAITS: no.
; Entry: a = the item; the next command's place is kept. Exit: x = the next command, y's low byte = the
; item, carry set.
    %at($C037BC, $C037BC)
EventGiveItem:
    tay
    lda.b #$01
    jsl BattleGiveOutside
    ldx.b script_position_kept
    sec
    rts

; @routine C0:37C7 EventAddItemByVariable
; WHAT IT DOES: Event command $C7: gives the party the item whose number is in one of the script's variables.
; HOW: Reads the variable and goes on like the command with a number.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte = the item, carry set.
    %at($C037C7, $C037C7)
EventAddItemByVariable:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    tdc
    xba
    lda.l event_script_variables,x
    bra EventGiveItem

; @routine C0:37E3 EventRemoveItem
; WHAT IT DOES: Event command $CB: takes an item from the party.
; HOW: The battle bank's service takes one from those the party has.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte = the item, carry set.
    %at($C037E3, $C037E3)
EventRemoveItem:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tay
    lda.b #$02
    jsl BattleGiveOutside
    ldx.b script_position_kept
    sec
    rts

; @routine C0:37F9 EventCountItem
; WHAT IT DOES: Event command $D7: writes how many of an item the party has into one of the script's
; variables.
; HOW: The menu bank counts them.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y's low byte as the service leaves it, carry set.
    %at($C037F9, $C037F9)
EventCountItem:
    tyx
    inx
    tdc
    xba
    lda.l script_data,x
    inx
    stx.b script_position_kept
    tax
    lda.b #$0C
    jsl MenuFieldHelperEntry
    sta.b field_scratch_word
    ldx.b script_position_kept
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    asl a
    tax
    sep #$20
    lda.b field_scratch_word
    sta.l event_script_variables,x
    ldx.b script_position_kept
    inx
    sec
    rts

; @routine C0:3827 EventIfMoney
; WHAT IT DOES: Event command $CC: goes on if the party has at least so much money, and jumps ahead if not.
; HOW: The battle bank is asked; it hands back 0 for no.
; WAITS: no.
; Entry: y = the command. Exit: x = where the script goes on, y = the amount's low byte, carry set.
    %at($C03827, $C03827)
EventIfMoney:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    inx
    inx
    stx.b script_position_kept
    tay
    sep #$20
    lda.b #$03
    jsl BattleGiveOutside
    cmp.b #$00
    beq .L1
    ldx.b script_position_kept
    inx
    sec
    rts
.L1:
    ldx.b script_position_kept
    lda.l script_data,x
    rep #$20
    and.w #$00FF
    sta.b field_scratch_word
    txa
    clc
    adc.b field_scratch_word
    tax
    sep #$20
    sec
    rts

; @routine C0:385B EventAddMoney
; WHAT IT DOES: Event command $CD: gives the party money.
; HOW: The battle bank's service adds it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = the amount's low byte, carry set.
    %at($C0385B, $C0385B)
EventAddMoney:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    inx
    inx
    stx.b script_position_kept
    tay
    sep #$20
    lda.b #$04
    jsl BattleGiveOutside
    ldx.b script_position_kept
    sec
    rts

; @routine C0:3874 EventRemoveMoney
; WHAT IT DOES: Event command $CE: takes money from the party.
; HOW: The battle bank's service subtracts it.
; WAITS: no.
; Entry: y = the command. Exit: x = the next command, y = the amount's low byte, carry set.
    %at($C03874, $C03874)
EventRemoveMoney:
    tyx
    inx
    rep #$20
    lda.l script_data,x
    inx
    inx
    stx.b script_position_kept
    tay
    sep #$20
    lda.b #$05
    jsl BattleGiveOutside
    ldx.b script_position_kept
    sec
    rts

; @routine C0:3E5C EventRestoreAll
; WHAT IT DOES: Event command $F8: fills up everybody's hit points and magic points.
; HOW: Two services of the menu bank, one after the other.
; WAITS: no.
; Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
    %at($C03E5C, $C03E5C)
EventRestoreAll:
    iny
    sty.b script_position_kept
    lda.b #$06
    jsl MenuFieldHelperEntry
    lda.b #$07

; @routine C0:3E67 EventCallMenuService
; WHAT IT DOES: Calls a service of the menu bank and goes on with the script.
; HOW: The next command's place was kept by who came here.
; WAITS: no.
; Entry: a = the service, x and y go on to it. Exit: x = the next command, y as the service leaves it.
    %at($C03E67, $C03E67)
EventCallMenuService:
    jsl MenuFieldHelperEntry
    ldx.b script_position_kept
    rts

; @routine C0:3E6E EventRestoreHitPoints
; WHAT IT DOES: Event command $F9: fills up everybody's hit points.
; HOW: A service of the menu bank.
; WAITS: no.
; Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
    %at($C03E6E, $C03E6E)
EventRestoreHitPoints:
    iny
    sty.b script_position_kept
    lda.b #$06
    bra EventCallMenuService

; @routine C0:3E75 EventRestoreMagicPoints
; WHAT IT DOES: Event command $FA: fills up everybody's magic points.
; HOW: A service of the menu bank.
; WAITS: no.
; Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
    %at($C03E75, $C03E75)
EventRestoreMagicPoints:
    iny
    sty.b script_position_kept
    lda.b #$07
    bra EventCallMenuService

; @routine C0:3E7C EventMarkSaveMemory
; WHAT IT DOES: Event command $FF $9F: sets a mark in the cartridge's save memory.
; HOW: A service of the menu bank writes $FF to a place outside the saved games.
; WAITS: no.
; Entry: y = the command; a's high byte and x go on to the service. Exit: x = the next command, y's low byte.
    %at($C03E7C, $C03E7C)
EventMarkSaveMemory:
    iny
    iny
    sty.b script_position_kept
    lda.b #$08
    bra EventCallMenuService
