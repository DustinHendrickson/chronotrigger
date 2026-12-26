; The steps of the tech screen: choosing a character, one of his techs, and whom to heal with it.

; @routine C2:B35D MenuTechsBegin
; WHAT IT DOES: Step 0 of the tech screen: opens it.
; HOW: A sound, then the opening; the next step is noted before.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B35D, $C2B360)
MenuTechsBegin:
    jsr.w MenuCursorSound
    inc.b menu_step
    jmp.w MenuTechOpen

; @routine C2:B365 MenuTechsDrawWindows
; WHAT IT DOES: Step 1: draws the windows for choosing a character.
; HOW: Goes on into the next step at once.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2B365, $C2B368)
MenuTechsDrawWindows:
    ldx.w #ver($C042,$BE66)
    jsr.w MenuCommandsRun
    inc.b menu_step

; @routine C2:B36D MenuTechsChooseMember
; WHAT IT DOES: Step 2: the player goes along the characters, and between single, dual and triple techs.
; HOW: Confirming goes into the list of techs, or makes the sound of refusal if it is empty. Cancelling goes
; back to the first screen. A sound if the choice has changed.
; WAITS: while the characters scroll.
; Entry: only the high byte of A counts, and it only goes on to other calls. Exit: nothing.
    %at($C2B36D, $C2B370)
MenuTechsChooseMember:
    lda.b place_and_member_before
    sta.b member_before
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L2
    bvs .L4
    jsr.w MenuTechsMoveMember
    lda.b place_and_member_before
    cmp.b member_before
    beq .L1
    sta.b member_before
    jsr.w MenuCursorSound
.L1:
    rts
.L2:
    lda.w techs_listed
    bne .L3
    jmp.w MenuSoundOne
.L3:
    jsr.w MenuCursorSound
    lda.w tech_first_cursor
    sta.b menu_cursor
    inc.b menu_step
    dec.w help_text_part
    jsr.w MenuTechShowUser
    jsr.w MenuTechListBar
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer
.L4:
    jmp.w MenuBackToMain

; @routine C2:B3AE MenuTechsChooseTech
; WHAT IT DOES: Step 3: the player goes along the list of techs and uses one that heals.
; HOW: A tech can be used if the character is in the active party, if it is one for the menu, and if he has
; enough magic points; else there is the sound of refusal. What it does comes from the table of techs, eleven
; bytes and one for each. Its strength is the character's magic. Cancelling goes back to step 2.
; WAITS: while the list scrolls.
; Entry: only the high byte of A counts, and it only goes on to other calls. Exit: nothing.
    %at($C2B3AE, $C2B3B1)
MenuTechsChooseTech:
    lda.b #$6D
    sta.w line_table_marks
if !JP
    lda.w tech_kind
    beq .L1
    lda.b #$75
    sta.w line_table_marks
endif
.L1:
    jsr.w MenuReadButtons
    bit.w menu_buttons
    bmi .L3
    bvs .L2
    jmp.w MenuTechListStep
.L2:
    lda.b #$04
    jsr.w MenuTasksStop
    jsr.w MenuCursorSound
    dec.b menu_step
    jsr.w MenuCharactersHide
    lda.b #$FF
    sta.w tech_figure_hidden
    lda.w tech_member_cursor
    clc
    adc.b #$0B
    sta.b menu_cursor
    stz.w tech_chosen
    jsr.w MenuTechDrawMembers
    ldx.w #ver($FBE3,$FCC2)
    jmp.w MenuQueueTransfer
.L3:
    lda.w tech_first_cursor
    sta.b menu_cursor
    lda.b member_is_waiting
    bpl .L4
    jmp.w MenuSoundOne
.L4:
    lda.b #$0C
    sta.l WRMPYA
    tdc
    lda.w tech_chosen
    sta.l WRMPYB
    tax
    lda.w item_or_tech_flags,x
    bmi .L5
    jmp.w MenuSoundOne
.L5:
    rep #$30
    lda.l RDMPYL
    sta.b menu_work
    sep #$30
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    sta.w tech_user_row
    sta.b member_row
    jsr.w MenuCopyChosenMember
    lda.b #$FF
    sta.w tech_second_user
    jsr.w MenuTechCost
    sta.w tech_cost
    lda.w member_copy+7
    cmp.w tech_cost
    rep #$10
    bcs .L6
    jmp.w MenuSoundOne
.L6:
    jsr.w MenuCursorSound
    ldx.b menu_work
    lda.l tech_effect_kinds,x
    and.b #$C0
    sta.w effect_kind
    lda.l tech_effect_amounts,x
    and.b #$1F
    sta.w effect_amount
    tdc
    lda.w tech_chosen
    asl a
    tax
    lda.l tech_reach,x
    and.b #$01
    inc a
    asl a
    asl a
    ora.w effect_kind
    sta.w effect_kind
    stz.w menu_tasks+32
    lda.w member_copy+57
    sta.w effect_strength
    inc.b menu_step
    lda.b #$08
    sta.b menu_cursor
    sta.w second_hand_row
    sta.w target_first_row
    stz.w target_row
    lda.w effect_kind
    and.b #$08
    beq .L7
    jsr.w MenuStartAllHands
.L7:
    jsr.w MenuTechOpenTargets
    inc.b menu_tasks+17
    rts

; @routine C2:B48E MenuTechsChooseTarget
; WHAT IT DOES: Step 4: the player chooses whom the tech is for, and it is used.
; HOW: The figure in the first place takes the pose for using a tech, held at a picture that is his own, for
; ten frames; then the healing is shown, and the cost is taken from his magic points. Cancelling goes back to
; step 3.
; WAITS: ten frames and until the numbers have gone, if it is used.
; Entry: only the high byte of A counts, and it only goes on to other calls. Exit: nothing.
    %at($C2B48E, $C2B49B)
MenuTechsChooseTarget:
    jsr.w MenuReadButtons
    jsr.w MenuTechCheckTarget
    bit.w menu_buttons
    bmi .L2
    bvs .L1
    rts
.L1:
    jsr.w MenuCursorSound
    lda.w tech_first_cursor
    sta.b menu_cursor
    dec.b menu_step
    jsr.w MenuCharactersHide
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    lda.b #$02
    sta.w figure_tiles_limit
    inc.b menu_tasks+32
    lda.b #$40
    jsr.w MenuTasksStop
    rep #$30
    stz.w tech_info_line
    ldx.w #$5DE0
    ldy.w #$5DE2
    lda.w #$0015
    mvn $7E,$7E
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    ldx.w #ver($FC3E,$FD1D)
    jmp.w MenuQueueTransfer
.L2:
    lda.w target_can_use
    bne .L3
    jmp.w MenuSoundOne
.L3:
    lda.b #$90
    sta.w casting_figure_pose
    tdc
    lda.w casting_figure
    tax
    lda.l casting_pictures,x
    sta.w casting_figure_picture
    lda.b #$0A
    jsr.w MenuTaskPauseFrames
    jsr.w MenuHealAndShow
    stz.w casting_figure_pose
    lda.w tech_user_row
    sta.b member_row
    jsr.w MenuCopyChosenMember
    ldx.b member_record_place
    lda.w menu_work+7,x
    sec
    sbc.w tech_cost
    sta.w menu_work+7,x
    jmp.w MenuTechOpenTargets

; @routine C2:B520 MenuTechsMoveMember
; WHAT IT DOES: Moves the cursor along the characters and chooses single, dual or triple techs with left and
; right.
; HOW: The kind goes round. The characters scroll if there are more than fit. Then the list of the one under
; the cursor is made and drawn, with the kind's word marked.
; WAITS: while the characters scroll.
; Entry: nothing. Exit: nothing.
    %at($C2B520, $C2B52D)
MenuTechsMoveMember:
    php
    sep #$30
    ldx.w tech_kind
    lda.b pressed_directions
    and.b #$03
    beq .L4
    bit.b #$01
    beq .L1
    inx
    inx
.L1:
    dex
    cpx.b #$03
    bcc .L3
    bpl .L2
    ldx.b #$02
    bra .L3
.L2:
    ldx.b #$00
.L3:
    stx.w tech_kind
.L4:
    jsr.w MenuListEdge
    stz.w repeat_afresh
    bpl .L5
    jsr.w MenuTechScrollMembers
.L5:
    lda.b menu_cursor
    sec
    sbc.b #$0B
    sta.w tech_member_cursor
    jsr.w MenuTechListChoose
    jsr.w MenuTechMarkKind
    jsr.w MenuTechNameKind
    rep #$30
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    plp
    rts
