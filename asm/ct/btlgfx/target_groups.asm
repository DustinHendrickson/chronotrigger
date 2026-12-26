; Finding whom an attack, a tech or an item can go to: one routine for each kind of target. They
; leave a list of up to eleven fighters, the place of the hand in it, and whom to point at.

; @routine C1:1F79 BattleGfxFindTargets
; WHAT IT DOES: Finds the targets that can be chosen for what was picked in the menu.
; HOW: Both lists are emptied, then the routine for the kind of target fills them; kinds above 32
; count as 32. For a kind with the top bit set the menu is put aside first: its level is kept and
; the panel is shown. If nobody was found that is noted.
; WAITS: as the kind's routine does.
; Entry: the high byte of A; the kind has a place of its own. Exit: 0, and the carry: true if
; nobody was found, else as the kind's routine or the last compare leaves it.
    %at($C11F79, $C11FFE)
BattleGfxFindTargets:
    lda.w active_menu_member
    tax
    stx.w targeting_member
    stz.w no_target_mark
    stz.w whole_group_mark
    stz.w one_target_only
    stz.w target_mark_cleared
    stz.w target_mark_cleared_too
    ldx.w #$000B
    lda.b #$FF
.L1:
    sta.w area_fighters_found,x
    sta.w targets_shown,x
    dex
    bpl .L1
    lda.w target_kind
    bpl .L2
    lda.w menu_to_return_to
    bne .L2
    lda.w open_window_kind
    inc a
    sta.w menu_to_return_to
    stz.w open_window_kind
    lda.b #$FE
    sta.w drawn_window
    inc.w panel_held
    jsr.w BattleGfxClearWindowLayer
.L2:
    lda.w target_kind
    and.b #$7F
    cmp.b #$21
    bcc .L3
    lda.b #$20
.L3:
    asl a
    tax
    jsr.w (BattleGfxTargetKind,x)
    tdc
    tax
.L4:
    lda.w targets_shown,x
    bpl .L5
    inx
    cpx.w #$000B
    bne .L4
    sta.w no_target_mark
.L5:
    rts

; @routine C1:1FDD BattleGfxFindGroup
; WHAT IT DOES: Service 7: finds the targets of a shape on the field for the battle's logic: a
; line, a circle, a triangle, a band.
; HOW: Seven shapes; other numbers do nothing.
; WAITS: no.
; Entry: the high byte of A; the shape has a place of its own. Exit: the high byte of A, and the
; carry.
    %at($C11FDD, $C12062)
BattleGfxFindGroup:
    lda.w search_area_shape
    cmp.b #$07
    bcs .L1
    asl a
    tax
    jsr.w (BattleGfxAreaShape,x)
.L1:
    rts

; @routine C1:203A BattleGfxTargetOneMember
; WHAT IT DOES: Kind: one member of the party.
; HOW: Goes through the first three fighters.
; WAITS: no.
; Entry: nothing. Exit: the carry of the list's routine.
    %at($C1203A, $C120BF)
BattleGfxTargetOneMember:
    ldx.w #$0003
    stx.b gfx_work_1
    ldx.w #$0000
    inc.w one_target_only

; @routine C1:2045 BattleGfxListFighters
; WHAT IT DOES: Lists the fighters that can be chosen, from a first one to a last one.
; HOW: One counts if he is there, not hidden and not barred; one marked as out only for kind 4.
; The active member goes to the front of the list, the others follow.
; If he is not among them the list moves up by one. The one at the hand's place is pointed at,
; or all of them if the kind takes the whole group.
; WAITS: no.
; Entry: x, the first fighter; the one after the last has a place of its own. Exit: the high byte
; of A, and the carry.
    %at($C12045, $C120CA)
BattleGfxListFighters:
    tdc
    tay
.L1:
    lda.w fighter_present,x
    beq .L4
    lda.w fighter_hidden,x
    bmi .L4
    lda.w fighter_is_out,x
    beq .L2
    lda.w target_kind
    and.b #$7F
    cmp.b #$04
    bne .L4
.L2:
    lda.w fighter_sits_out,x
    bne .L4
    cpx.w targeting_member
    bne .L3
    lda.w targeting_member
    sta.w area_fighters_found
    bra .L4
.L3:
    txa
    sta.w area_fighters_found+1,y
    iny
.L4:
    inx
    cpx.b gfx_work_1
    bne .L1
    jsr.w BattleGfxCloseListGap
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w targets_shown
    lda.w whole_group_mark
    bpl .L6
    ldx.w #$000A
.L5:
    lda.w area_fighters_found,x
    sta.w targets_shown,x
    dex
    bpl .L5
.L6:
    rts

; @routine C1:209A BattleGfxTargetParty
; WHAT IT DOES: Kind: the whole party.
; HOW: Goes through the first three fighters and takes them all.
; WAITS: no.
; Entry: nothing. Exit: the carry of the list's routine.
    %at($C1209A, $C1211F)
BattleGfxTargetParty:
    ldx.w #$0003
    stx.b gfx_work_1
    ldx.w #$0000
    lda.b #$80
    sta.w whole_group_mark
    bra BattleGfxListFighters

; @routine C1:20A9 BattleGfxTargetOneEnemy
; WHAT IT DOES: Kind: one enemy.
; HOW: Goes through the eight fighters after the party.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A, and the carry of the list's routine.
    %at($C120A9, $C1212E)
BattleGfxTargetOneEnemy:
    ldx.w #$000B
    stx.b gfx_work_1
    ldx.w #$0003
    inc.w one_target_only
    bra BattleGfxListFighters

; @routine C1:20B6 BattleGfxTargetEnemies
; WHAT IT DOES: Kind: all enemies.
; HOW: Goes through the eight fighters after the party and takes them all.
; WAITS: no.
; Entry: nothing. Exit: the carry of the list's routine.
    %at($C120B6, $C1213B)
BattleGfxTargetEnemies:
    ldx.w #$000B
    stx.b gfx_work_1
    ldx.w #$0003
    lda.b #$80
    sta.w whole_group_mark
    jmp.w BattleGfxListFighters

; @routine C1:20C6 BattleGfxTargetEveryone
; WHAT IT DOES: Kind: everyone on the field.
; HOW: Goes through all eleven fighters and takes them all.
; WAITS: no.
; Entry: nothing. Exit: the carry of the list's routine.
    %at($C120C6, $C1214B)
BattleGfxTargetEveryone:
    ldx.w #$000B
    stx.b gfx_work_1
    ldx.w #$0000
    lda.b #$80
    sta.w whole_group_mark
    jmp.w BattleGfxListFighters

; @routine C1:20D6 BattleGfxTargetSelf
; WHAT IT DOES: Kind: the active member himself.
; HOW: Puts him at the front of the list and points at him.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C120D6, $C1215B)
BattleGfxTargetSelf:
    lda.w active_menu_member
    sta.w area_fighters_found
    sta.w targets_shown
    rts

; @routine C1:20E0 BattleGfxTargetFallen
; WHAT IT DOES: Kind: one member who has fallen.
; HOW: Each of the three counts if he is there, not barred, and the top bit of his state is set.
; With nobody found that is noted at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C120E0, $C12165)
BattleGfxTargetFallen:
    inc.w one_target_only
    tdc
    tax
    lda.w fighter_present
    beq .L1
    lda.w fighter_sits_out
    bne .L1
    lda.w fighter_down_state
    bpl .L1
    stz.w area_fighters_found
    inx
.L1:
    lda.w fighter_present+1
    beq .L2
    lda.w fighter_sits_out+1
    bne .L2
    lda.w fighter_down_state_second
    bpl .L2
    lda.b #$01
    sta.w area_fighters_found,x
    inx
.L2:
    lda.w fighter_present+2
    beq .L3
    lda.w fighter_sits_out+2
    bne .L3
    lda.w fighter_down_state_third
    bpl .L3
    lda.b #$02
    sta.w area_fighters_found,x
.L3:
    lda.w area_fighters_found
    bpl .L4
    lda.b #$80
    sta.w no_target_mark
.L4:
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w targets_shown
    rts

; @routine C1:2136 BattleGfxTargetAyla
; WHAT IT DOES: Kind: character 5 (Ayla), wherever she stands in the party.
; HOW: Puts her number down and runs on into the search.
; WAITS: no.
; Entry: the carry. Exit: the carry, true if she was found.
    %at($C12136, $C121BB)
BattleGfxTargetAyla:
    lda.b #$05
    sta.b gfx_work_1

; @routine C1:213A BattleGfxTargetCharacter
; WHAT IT DOES: Finds a certain character in the party and points at him.
; HOW: Looks at the three members from the last to the first. If he is not there, or barred, it is
; noted that nobody was found.
; WAITS: no.
; Entry: the carry; the character's number has a place of its own. Exit: the carry of the last
; compare: true if he was found.
    %at($C1213A, $C121BF)
BattleGfxTargetCharacter:
    inc.w one_target_only
    ldx.w #$0002
.L1:
    lda.w fighter_present,x
    beq .L2
    lda.w fighter_sits_out,x
    bne .L2
    lda.w party_members,x
    cmp.b gfx_work_1
    beq .L3
.L2:
    dex
    bpl .L1
    lda.b #$80
    sta.w no_target_mark
    bra .L4
.L3:
    txa
    sta.w area_fighters_found
    sta.w targets_shown
.L4:
    rts

; @routine C1:2163 BattleGfxTargetFrog
; WHAT IT DOES: Kind: character 4 (Frog), wherever he stands in the party.
; HOW: Puts his number down and goes to the search.
; WAITS: no.
; Entry: the carry. Exit: the carry, true if he was found.
    %at($C12163, $C121E8)
BattleGfxTargetFrog:
    lda.b #$04
    sta.b gfx_work_1
    bra BattleGfxTargetCharacter

; @routine C1:2169 BattleGfxTargetLine
; WHAT IT DOES: Kind: a line from the active member through an enemy, and all who stand on it.
; HOW: The buttons choose the enemy. The line begins at the member; the search takes everybody
; between its two edges, 16 dots to either side.
; WAITS: for the sound program, when the hand moves.
; Entry: nothing. Exit: the carry of the search.
    %at($C12169, $C121EE)
BattleGfxTargetLine:
    jsr.w BattleGfxTargetOneEnemy
    stz.w one_target_only
    lda.b #$80
    sta.w whole_group_mark
    lda.b battle_presses+1
    and.b #$09
    beq .L1
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
    bra .L2
.L1:
    lda.b battle_presses+1
    and.b #$06
    beq .L2
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
.L2:
    stz.w search_area_figures
    lda.w targeting_member
    sta.w search_area_figures+1
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w search_area_figures+2
    lda.b #$02
    sta.w search_area_figures+3
    stz.w search_area_figures+4
    jsr.w BattleGfxFindInLine
    jmp.w BattleGfxTakeAllTargets

; @routine C1:21AF BattleGfxTargetLineFromRobo
; WHAT IT DOES: Kind: a line from character 3 (Robo) through an enemy, whoever the active member
; is.
; HOW: As the line from the active member; nothing if he is not in the party.
; WAITS: for the sound program, when the hand moves.
; Entry: nothing. Exit: the carry of the search, or true.
    %at($C121AF, $C12234)
BattleGfxTargetLineFromRobo:
    jsr.w BattleGfxTargetOneEnemy
    stz.w one_target_only
    lda.b #$80
    sta.w whole_group_mark
    lda.b battle_presses+1
    and.b #$09
    beq .L1
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
    bra .L2
.L1:
    lda.b battle_presses+1
    and.b #$06
    beq .L2
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
.L2:
    tdc
    tax
.L3:
    lda.w party_members,x
    cmp.b #$03
    beq .L4
    inx
    cpx.w #$0003
    bne .L3
    rts
.L4:
    txa
    sta.w search_area_figures+1
    stz.w search_area_figures
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w search_area_figures+2
    lda.b #$02
    sta.w search_area_figures+3
    stz.w search_area_figures+4
    jsr.w BattleGfxFindInLine
    jmp.w BattleGfxTakeAllTargets

; @routine C1:2203 BattleGfxTargetBand
; WHAT IT DOES: Kind: the band between the active member and an enemy.
; HOW: As the line, but the area ends at the enemy instead of going on behind him.
; WAITS: for the sound program, when the hand moves.
; Entry: nothing. Exit: the carry of the search.
    %at($C12203, $C12288)
BattleGfxTargetBand:
    jsr.w BattleGfxTargetOneEnemy
    stz.w one_target_only
    lda.b #$80
    sta.w whole_group_mark
    lda.b battle_presses+1
    and.b #$09
    beq .L1
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
    bra .L2
.L1:
    lda.b battle_presses+1
    and.b #$06
    beq .L2
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
.L2:
    stz.w search_area_figures
    lda.w targeting_member
    sta.w search_area_figures+1
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w search_area_figures+2
    lda.b #$02
    sta.w search_area_figures+3
    lda.b #$01
    sta.w search_area_figures+4
    jsr.w BattleGfxFindInLine
    jmp.w BattleGfxTakeAllTargets

; @routine C1:224B BattleGfxTargetAroundSelf
; WHAT IT DOES: Kind: the enemies near the active member.
; HOW: A circle around him, of size 16.
; WAITS: no.
; Entry: the high byte of A. Exit: the carry of the search.
    %at($C1224B, $C122D0)
BattleGfxTargetAroundSelf:
    stz.w search_area_figures
    lda.w targeting_member
    sta.w search_area_figures+1
    lda.b #$10
    sta.w search_area_figures+3
    jsr.w BattleGfxFindInCircle
    jmp.w BattleGfxTakeAllTargets

; @routine C1:225F BattleGfxTargetAroundEnemy
; WHAT IT DOES: Kind: an enemy and those near it.
; HOW: The buttons choose the enemy. The circle around it has size 9, or 25 for kind 26.
; WAITS: for the sound program, when the hand moves.
; Entry: nothing. Exit: the carry of the search.
    %at($C1225F, $C122E4)
BattleGfxTargetAroundEnemy:
    jsr.w BattleGfxTargetOneEnemy
    stz.w one_target_only
    lda.b battle_presses+1
    and.b #$09
    beq .L1
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
    bra .L2
.L1:
    lda.b battle_presses+1
    and.b #$06
    beq .L2
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandBack
.L2:
    stz.w search_area_figures
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w search_area_figures+1
    lda.w target_kind
    and.b #$7F
    cmp.b #$1A
    bne .L3
    lda.b #$19
    bra .L4
.L3:
    lda.b #$09
.L4:
    sta.w search_area_figures+3
    jsr.w BattleGfxFindInCircle
    jmp.w BattleGfxTakeAllTargets

; @routine C1:22A4 BattleGfxTargetAroundRobo
; WHAT IT DOES: Kind: the enemies near character 3 (Robo), whoever the active member is.
; HOW: A circle around him, of size 16, or 25 for kind 20. Nothing if he is not in the party.
; WAITS: no.
; Entry: nothing. Exit: the carry of the search, or true.
    %at($C122A4, $C12329)
BattleGfxTargetAroundRobo:
    stz.w search_area_figures
    tdc
    tax
.L1:
    lda.w party_members,x
    cmp.b #$03
    beq .L2
    inx
    cpx.w #$0003
    bne .L1
    rts
.L2:
    txa
    sta.w search_area_figures+1
    lda.w target_kind
    and.b #$7F
    cmp.b #$14
    bne .L3
    lda.b #$19
    bra .L4
.L3:
    lda.b #$10
.L4:
    sta.w search_area_figures+3
    jsr.w BattleGfxFindInCircle
    jmp.w BattleGfxTakeAllTargets

; @routine C1:22D3 BattleGfxTargetAroundMagus
; WHAT IT DOES: Kind: the enemies near character 6 (Magus), whoever the active member is.
; HOW: A circle around him, of size 25. Nothing if he is not in the party.
; WAITS: no.
; Entry: nothing. Exit: the carry of the search, or true.
    %at($C122D3, $C12358)
BattleGfxTargetAroundMagus:
    stz.w search_area_figures
    tdc
    tax
.L1:
    lda.w party_members,x
    cmp.b #$06
    beq .L2
    inx
    cpx.w #$0003
    bne .L1
    rts
.L2:
    txa
    sta.w search_area_figures+1
    lda.b #$19
    sta.w search_area_figures+3
    jsr.w BattleGfxFindInCircle
    jmp.w BattleGfxTakeAllTargets

; @routine C1:22F5 BattleGfxTargetRow
; WHAT IT DOES: Kind: an enemy and all that stand at about its height.
; HOW: The buttons choose the enemy, the search takes those up to 32 dots above or below it.
; WAITS: for the sound program, when the hand moves.
; Entry: nothing. Exit: the carry of the search.
    %at($C122F5, $C1237A)
BattleGfxTargetRow:
    jsr.w BattleGfxTargetOneEnemy
    stz.w one_target_only
    lda.b battle_presses+1
    and.b #$09
    beq .L1
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandForward
    bra .L2
.L1:
    lda.b battle_presses+1
    and.b #$06
    beq .L2
    jsr.w BattleGfxHandSound
    jsr.w BattleGfxHandBack
.L2:
    stz.w search_area_figures
    lda.w target_hand
    tax
    lda.w area_fighters_found,x
    sta.w search_area_figures+1
    jsr.w BattleGfxFindInRow
    jmp.w BattleGfxTakeAllTargets

; @routine C1:2328 BattleGfxTargetNothing
; WHAT IT DOES: Nothing. No code is known to come here.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C12328, $C123AD)
BattleGfxTargetNothing:
    rts

; @routine C1:2329 BattleGfxTargetTriangle
; WHAT IT DOES: Kind: the enemies inside the triangle the three members stand in.
; HOW: The search does it, and all it finds are taken.
; WAITS: no.
; Entry: nothing. Exit: the carry of the search.
    %at($C12329, $C123AE)
BattleGfxTargetTriangle:
    stz.w search_area_figures
    jsr.w BattleGfxFindInTriangle
    jmp.w BattleGfxTakeAllTargets

; @routine C1:27AD BattleGfxPutMiddleFirst
; WHAT IT DOES: Puts the fighter an area was measured from at the front of the list, if he is one
; of those looked for.
; HOW: When enemies are looked for he must be an enemy, when members are, a member. Runs on into
; the routine that closes the gap if he is not.
; WAITS: no.
; Entry: the high byte of A; the fighter has a place of its own. Exit: the high byte of A, and the
; carry.
    %at($C127AD, $C12832)
BattleGfxPutMiddleFirst:
    lda.w search_area_figures
    bne .L1
    lda.b gfx_work_8
    cmp.b #$03
    bcc BattleGfxCloseListGap
    bra .L2
.L1:
    lda.b gfx_work_8
    cmp.b #$03
    bcs BattleGfxCloseListGap
.L2:
    lda.b gfx_work_8
    sta.w area_fighters_found

; @routine C1:27C5 BattleGfxCloseListGap
; WHAT IT DOES: If the first place in the list of targets is empty, moves the others up by one.
; HOW: Eleven bytes, each from the place after it.
; WAITS: no.
; Entry: the high byte of A, and the carry. Exit: the same if nothing moved; else 0 and true.
    %at($C127C5, $C1284A)
BattleGfxCloseListGap:
    lda.w area_fighters_found
    bpl .L2
    tdc
    tax
.L1:
    lda.w area_fighters_found+1,x
    sta.w area_fighters_found,x
    inx
    cpx.w #$000B
    bne .L1
.L2:
    rts

; @routine C1:27D9 BattleGfxEmptyTargets
; WHAT IT DOES: Empties both lists of targets: those that can be chosen and those pointed at.
; HOW: Twelve bytes of $FF in each.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C127D9, $C1285E)
BattleGfxEmptyTargets:
    ldx.w #$000B
    lda.b #$FF
.L1:
    sta.w area_fighters_found,x
    sta.w targets_shown,x
    dex
    bpl .L1
    rts

; @routine C1:27E8 BattleGfxTakeAllTargets
; WHAT IT DOES: Points at all targets of the list, as a group.
; HOW: Sets the flag for a group and copies the list.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C127E8, $C1286D)
BattleGfxTakeAllTargets:
    lda.b #$80
    sta.w whole_group_mark
    ldx.w #$000A
.L1:
    lda.w area_fighters_found,x
    sta.w targets_shown,x
    dex
    bpl .L1
    rts

; @routine C1:27FA BattleGfxHandForward
; WHAT IT DOES: Moves the hand to the next target of the list.
; HOW: Nothing with an empty list. Goes on past empty places, from the last to the first.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A.
    %at($C127FA, $C1287F)
BattleGfxHandForward:
    jsr.w BattleGfxIsListEmpty
    beq .L3
.L1:
    inc.w target_hand
    lda.w target_hand
    cmp.b #$0B
    bne .L2
    tdc
    sta.w target_hand
.L2:
    tax
    lda.w area_fighters_found,x
    bmi .L1
.L3:
    rts

; @routine C1:2814 BattleGfxHandBack
; WHAT IT DOES: Moves the hand to the target before this one in the list.
; HOW: Nothing with an empty list. Goes back past empty places, from the first to the last.
; WAITS: no.
; Entry: nothing. Exit: the high byte of A.
    %at($C12814, $C12899)
BattleGfxHandBack:
    jsr.w BattleGfxIsListEmpty
    beq .L3
.L1:
    dec.w target_hand
    lda.w target_hand
    bpl .L2
    lda.b #$0A
    sta.w target_hand
.L2:
    tax
    lda.w area_fighters_found,x
    bmi .L1
.L3:
    rts

; @routine C1:282D BattleGfxIsListEmpty
; WHAT IT DOES: Tells whether the list of targets is empty.
; HOW: Looks for a place that is not $FF.
; WAITS: no.
; Entry: nothing. Exit: 0, and true if the list is empty.
    %at($C1282D, $C128B2)
BattleGfxIsListEmpty:
    tdc
    tax
.L1:
    lda.w area_fighters_found,x
    cmp.b #$FF
    bne .L2
    inx
    cpx.w #$000B
    bne .L1
.L2:
    rts

; The jump table of BattleGfxFindGroup.
    %at($C11FEA, $C1206F)
BattleGfxAreaShape:
    dw lo16(BattleGfxFindInLine)
    dw lo16(BattleGfxFindInCircle)
    dw lo16(BattleGfxFindInCircle)
    dw lo16(BattleGfxFindInTriangle)
    dw lo16(BattleGfxFindInLine)
    dw lo16(BattleGfxFindInTriangle)
    dw lo16(BattleGfxFindInRow)

; The jump table of BattleGfxFindTargets.
    %at($C11FF8, $C1207D)
BattleGfxTargetKind:
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetParty)
    dw lo16(BattleGfxTargetSelf)
    dw lo16(BattleGfxTargetFallen)
    dw lo16(BattleGfxTargetParty)
    dw lo16(BattleGfxTargetAyla)
    dw lo16(BattleGfxTargetFrog)
    dw lo16(BattleGfxTargetOneEnemy)
    dw lo16(BattleGfxTargetEnemies)
    dw lo16(BattleGfxTargetEveryone)
    dw lo16(BattleGfxTargetEnemies)
    dw lo16(BattleGfxTargetLine)
    dw lo16(BattleGfxTargetBand)
    dw lo16(BattleGfxTargetLineFromRobo)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetRow)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetAroundSelf)
    dw lo16(BattleGfxTargetAroundEnemy)
    dw lo16(BattleGfxTargetAroundRobo)
    dw lo16(BattleGfxTargetAroundRobo)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetTriangle)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetAroundEnemy)
    dw lo16(BattleGfxTargetAroundMagus)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetOneMember)
    dw lo16(BattleGfxTargetOneMember)
