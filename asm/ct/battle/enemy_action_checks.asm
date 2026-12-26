; What is tested or set up for each action of an enemy's script when it is prepared, before the enemy's
; turn comes.

; @routine C1:9810 BattleActionCheckWalk
; WHAT IT DOES: Prepares action 00: the enemy starts his walk.
; HOW: Operands: one that is passed over, the target choice, the way of walking.
; WAITS: no.
; Entry: the script's position. Exit: nothing.
    %at($C19810, $C19810)
BattleActionCheckWalk:
    ldx.w script_place
    inx
    stx.w script_place
    jsr.w BattleTargetFromScript
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.w script_action_reach
    tdc
    lda.w script_enemy
    tax
    lda.w script_action_reach
    sta.w fighter_wanted_moves+3,x
    lda.w chosen_targets
    sta.w enemy_aims,x
    rts

; @routine C1:983A BattleActionCheckStrike
; WHAT IT DOES: Prepares actions 01 and 02, an attack or a technique: its target is chosen now.
; HOW: Of several targets one is drawn with the shuffled order of the enemies. For an attack the enemy
; starts to walk to him; for a technique the target is kept until the enemy's turn. Without a target the
; failure mark says that there is nothing to do. The shuffled order holds the numbers 0 to 7 of the enemies
; while the targets are numbered with the party in front, so of several targets the last three enemies are
; never drawn.
; WAITS: no.
; Entry: the script's position. Exit: nothing.
    %at($C1983A, $C1983A)
BattleActionCheckStrike:
    ldx.w script_place
    inx
    stx.w script_place
    jsr.w BattleTargetFromScript
    lda.w chosen_count
    beq .L5
    cmp.b #$01
    beq .L3
    tdc
    tax
    tay
.L1:
    lda.w enemy_search_order,x
    cmp.w chosen_targets,y
    beq .L2
    iny
    tya
    cmp.w chosen_count
    bcc .L1
    tdc
    tay
    inx
    txa
    cmp.b #$08
    bcc .L1
    bra .L5
.L2:
    lda.w chosen_targets,y
    sta.w chosen_targets
.L3:
    lda.w script_action_kind
    cmp.b #$02
    beq .L4
    ldx.w script_place
    inx
    stx.w script_place
    lda.l battle_data_bank,x
    sta.w script_action_reach
    tdc
    lda.w script_enemy
    tax
    stx.b battle_work_fourth
    lda.w script_action_reach
    sta.w fighter_wanted_moves+3,x
    lda.w chosen_targets
    sta.w enemy_aims,x
    bra .L6
.L4:
    tdc
    lda.w script_enemy
    tax
    lda.w chosen_targets
    sta.w script_places,x
    ldx.w script_place
    inx
    stx.w script_place
    ldx.w script_place
    inx
    stx.w script_place
    bra .L6
.L5:
    tdc
    lda.w script_enemy
    tax
    lda.b #$FF
    sta.w enemy_script_marks,x
    lda.b #$02
    sta.w script_result
.L6:
    rts

; @routine C1:98C4 BattleActionCheckNothing3
; WHAT IT DOES: Nothing: action 03 needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C198C4, $C198C4)
BattleActionCheckNothing3:
    rts

; @routine C1:98C5 BattleActionCheckRandom
; WHAT IT DOES: Prepares action 04: one of the four actions that follow it is drawn, each with the same
; chance.
; HOW: A random number below 100 says how many actions are passed over: none below 25, one below 50, two
; below 75, else three. The place found becomes the enemy's next action, which is prepared in turn; the
; routine that called this one is left out. The script's position itself is then set to a wrong number,
; what the random draw left or the code of the last action passed over; nothing comes of it, because the
; right place is kept in another word and that one is used.
; WAITS: no.
; Entry: the script's position. Exit: true, for the caller returns at once too.
    %at($C198C5, $C198C5)
BattleActionCheckRandom:
    tdc
    tax
    ldx.w script_place
    inx
    stx.w script_place
    stx.w script_action_found
    tdc
    tax
    lda.b #$64
    jsr.w BattleRandomBetween
    sta.b battle_work_third
    cmp.b #$19
    bcs .L1
    bra .L4
.L1:
    tdc
    ldx.w script_place
    lda.l battle_data_bank,x
    tax
    lda.l script_action_lengths,x
    rep #$20
    clc
    adc.w script_place
    sta.w script_place
    sta.w script_action_found
    tdc
    sep #$20
    lda.b battle_work_third
    cmp.b #$32
    bcs .L2
    bra .L4
.L2:
    tdc
    ldx.w script_place
    lda.l battle_data_bank,x
    tax
    lda.l script_action_lengths,x
    rep #$20
    clc
    adc.w script_place
    sta.w script_place
    sta.w script_action_found
    tdc
    sep #$20
    lda.b battle_work_third
    cmp.b #$4B
    bcs .L3
    bra .L4
.L3:
    tdc
    ldx.w script_place
    lda.l battle_data_bank,x
    tax
    lda.l script_action_lengths,x
    rep #$20
    clc
    adc.w script_place
    sta.w script_place
    sta.w script_action_found
    tdc
    sep #$20
.L4:
    stx.w script_place
    lda.l battle_data_bank,x
    jsr.w BattleActionReachCode
    lda.w attack_step+2
    and.b #$F0
    ora.b battle_work_table
    sta.w attack_step+2
    ldx.w script_place
    ply
    jmp.w BattleScriptGoOnAt

; @routine C1:995F BattleActionCheckUnreached
; WHAT IT DOES: Nothing. No table names it and nothing is known to reach it.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1995F, $C1995F)
BattleActionCheckUnreached:
    rts

; @routine C1:9960 BattleActionCheckNothing5
; WHAT IT DOES: Nothing: action 05 needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19960, $C19960)
BattleActionCheckNothing5:
    rts

; @routine C1:9961 BattleActionCheckNothing6
; WHAT IT DOES: Nothing: action 06 needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19961, $C19961)
BattleActionCheckNothing6:
    rts

; @routine C1:9962 BattleActionCheckReplace
; WHAT IT DOES: Prepares action 07, another enemy taking this one's place: it can always be done.
; HOW: Clears the failure mark.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19962, $C19962)
BattleActionCheckReplace:
    stz.w script_result
    rts

; @routine C1:9966 BattleActionCheckNothing8
; WHAT IT DOES: Nothing: action 08 needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19966, $C19966)
BattleActionCheckNothing8:
    rts

; @routine C1:9967 BattleActionCheckLeave
; WHAT IT DOES: Prepares action 09, the enemy leaving the battle: keeps the number of the picture for it.
; HOW: The operand is written down. The enemy's number is also fetched, for nothing.
; WAITS: no.
; Entry: the script's position. Exit: nothing.
    %at($C19967, $C19967)
BattleActionCheckLeave:
    ldx.w script_place
    lda.w script_enemy
    asl a
    asl a
    tay
    lda.l item_entry_1,x
    sta.w script_action_number
    rts

; @routine C1:9978 BattleActionCheckNothing10
; WHAT IT DOES: Nothing: action 0A needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19978, $C19978)
BattleActionCheckNothing10:
    rts

; @routine C1:9979 BattleActionCheckSetFigure
; WHAT IT DOES: Prepares action 0B, a change in the enemy's own record: it can always be done.
; HOW: Clears the failure mark.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19979, $C19979)
BattleActionCheckSetFigure:
    stz.w script_result
    rts

; @routine C1:997D BattleActionCheckNothing12
; WHAT IT DOES: Nothing: action 0C needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1997D, $C1997D)
BattleActionCheckNothing12:
    rts

; @routine C1:997E BattleActionCheckNothing13
; WHAT IT DOES: Nothing: action 0D needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1997E, $C1997E)
BattleActionCheckNothing13:
    rts

; @routine C1:997F BattleActionCheckNothing14
; WHAT IT DOES: Nothing: action 0E needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1997F, $C1997F)
BattleActionCheckNothing14:
    rts

; @routine C1:9980 BattleActionCheckNothing15
; WHAT IT DOES: Nothing: action 0F needs no preparing.
; HOW: A bare return.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19980, $C19980)
BattleActionCheckNothing15:
    rts

; @routine C1:9981 BattleActionCheckRaise
; WHAT IT DOES: Prepares actions 10 and 16, which bring enemies back: tests whether there is anybody to
; bring back.
; HOW: Counts the places that had an enemy at the start, have none now, and are not kept back. With none
; the failure mark says that there is nothing to do.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C19981, $C19981)
BattleActionCheckRaise:
    tdc
    tax
    stx.b battle_work_fifth
    stx.b battle_work_fourth
.L1:
    ldx.b battle_work_fifth
    lda.w who_takes_part+3,x
    cmp.b #$FF
    beq .L2
    lda.w who_stands+3,x
    cmp.b #$FF
    bne .L2
    lda.w enemy_place_flags,x
    bit.b #$80
    bne .L2
    inc.b battle_work_fourth
.L2:
    inc.b battle_work_fifth
    lda.b battle_work_fifth
    cmp.b #$08
    bcc .L1
    lda.b battle_work_fourth
    cmp.b #$00
    bne .L3
    lda.b #$02
    sta.w script_result
.L3:
    rts

; @routine C1:99B4 BattleActionCheckAlways
; WHAT IT DOES: Prepares actions 11 to 15: they can always be done.
; HOW: Clears the failure mark.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C199B4, $C199B4)
BattleActionCheckAlways:
    stz.w script_result
    rts
