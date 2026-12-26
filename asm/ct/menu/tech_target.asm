; Using a tech outside battle: choosing whom it is for, and the figures that show it.

; @routine C2:B823 MenuTechCheckTarget
; WHAT IT DOES: While the target of a tech is chosen: finds out whether the tech can be used on the member
; under the cursor.
; HOW: It has to do something for the target, and its user must have the magic points. $0DBC is 0 for no.
; WAITS: no.
; Entry: A's high byte is only handed on; the user's place at $0F4D, the cost at $0F4F. Exit: the user's
; magic points.
    %at($C2B823, $C2B830)
MenuTechCheckTarget:
    php
    sep #$20
    jsr.w MenuTargetMove
    lda.w tech_user_row
    sta.b member_row
    jsr.w MenuCopyChosenMember
    lda.w member_copy+7
    cmp.w tech_cost
    bcs .L1
    stz.w target_can_use
.L1:
    plp
    rts

; @routine C2:B83E MenuTargetMove
; WHAT IT DOES: Keeps the cursor on the party while a target is chosen, and checks the one it is on.
; HOW: Past the last member it goes to the first, or to the last when up was pressed. A tech or item for
; all has no choice.
; WAITS: no.
; Entry: A's high byte is only handed on; the first target's cursor place at $0DBB. Exit: only the high
; byte of A means anything: what the check left.
    %at($C2B83E, $C2B84B)
MenuTargetMove:
    php
    sep #$20
    lda.w effect_kind
    and.b #$08
    bne .L3
    lda.b menu_cursor
    sec
    sbc.w target_first_row
    cmp.b party_count
    bcc .L3
    lda.b pressed_directions
    bit.b #$08
    bne .L1
    lda.w target_first_row
    bra .L2
.L1:
    lda.b party_count
    dec a
    clc
    adc.w target_first_row
.L2:
    sta.b menu_cursor
.L3:
    jsr.w MenuTargetCheck
    lda.b #$02
    sta.w figure_tiles_limit
    plp
    rts

; @routine C2:B870 MenuTargetCheck
; WHAT IT DOES: Says whether a tech or item would do anything for the target, or for anyone if it is for
; all.
; HOW: Hit points or magic points below their highest count, as far as the tech or item heals them. For
; all: every member until one is found. The answer in $0DBC: bit 1 hit points, bit 0 magic points. A sound
; when the cursor has moved.
; WAITS: no.
; Entry: A's high byte is only handed on. Exit: only the high byte of A means anything: that of the hit
; points where they were looked at, else what loading the member left.
    %at($C2B870, $C2B87D)
MenuTargetCheck:
    stz.w target_can_use
    lda.b menu_cursor
    sec
    sbc.w target_first_row
    sta.b member_row
    cmp.w target_row
    sta.w target_row
    beq .L1
    lda.w effect_kind
    and.b #$08
    bne .L1
    jsr.w MenuCursorSound
.L1:
    lda.b #$01
    sta.b menu_work
    lda.w effect_kind
    bit.b #$08
    beq .L2
    lda.b party_count
    sta.b menu_work
    stz.b member_row
.L2:
    jsr.w MenuCopyChosenMember
    ldx.b member_record_place
    lda.w effect_kind
    bit.b #$80
    beq .L3
    rep #$20
    lda.w menu_work+3,x
    cmp.w record_most_hit_points,x
    sep #$20
    bcs .L3
    inc.w target_can_use
.L3:
    asl.w target_can_use
    lda.w effect_kind
    bit.b #$40
    beq .L4
    lda.w menu_work+7,x
    cmp.w menu_work+9,x
    bcs .L4
    inc.w target_can_use
.L4:
    lda.w target_can_use
    bne .L5
    inc.b member_row
    dec.b menu_work
    bne .L2
.L5:
    rts

; @routine C2:B9E1 MenuTechShowUser
; WHAT IT DOES: Shows the figure of the member whose techs are listed beside the list.
; HOW: The last of the figures' slots is set up from its start.
; WAITS: no.
; Entry: A's high byte is only handed on. Exit: nothing.
    %at($C2B9E1, $C2B9EE)
MenuTechShowUser:
    php
    sep #$20
    lda.b #$02
    sta.w figure_tiles_limit
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    sta.b member_row
    jsr.w MenuCopyChosenMember
    stz.w casting_figure_pose
    stz.w casting_figure_kind
    stz.w casting_figure_hidden
    ldx.w #ver($1C38,$2438)
    stx.w casting_figure_place
    jsr.w MenuTechLoadUserFigure
    plp
    rts

; @routine C2:BA09 MenuTechLoadUserFigure
; WHAT IT DOES: Gives the last figure slot the character who is looked at.
; HOW: The colours are those of the character's own slot. The figure's data are only loaded when the
; character changes.
; WAITS: no.
; Entry: the member's record in the work copy. Exit: nothing.
    %at($C2BA09, $C2BA16)
MenuTechLoadUserFigure:
    phd
    php
    sep #$20
    lda.w member_copy
    jsr.w MenuFigureSlot
    ldy.w figure_slot_offset
    lda.w figure_colours,y
    sta.w casting_figure_colours
    pea.w $19C0
    pld
    lda.w member_copy
    cmp.b casting_figure-192
    beq .L1
    sta.b casting_figure-192
    jsr.w MenuFigureLoad
.L1:
    plp
    pld
    rts

; @routine C2:BE79 MenuTechOpenTargets
; WHAT IT DOES: Shows the party to choose from when a tech is used in the menu, and again after it was
; used.
; HOW: The user's panel with the points that are left, the edge of the window at the bottom, then the
; members and their figures.
; WAITS: one frame.
; Entry: nothing. Exit: nothing.
    %at($C2BE79, $C2BF6B)
MenuTechOpenTargets:
    php
    rep #$30
    lda.w tech_member_cursor
    clc
    adc.w tech_member_scroll
    and.w #$00FF
    sta.b member_row
    jsr.w MenuCopyChosenMember
    jsr.w MenuTechCost
    stz.b text_tile
    lda.w #ver($2ECA,$2ECC)
    sta.b tile_map_place
    jsr.w MenuTechDrawMember
    jsr.w MenuTaskPause
    lda.w #$20C7
    sta.w tech_info_line
    ldx.w #$5DE0
    ldy.w #$5DE2
    lda.w #$0015
    mvn $7E,$7E
    sep #$20
    lda.b #$03
    sta.w figure_tiles_limit
    jsr.w MenuTechDrawTargets
    stz.w target_can_use
    ldx.w #ver($BECE,$FCAD)
    jsr.w MenuQueueTransfer
    ldx.w #ver($BED5,$FD1D)
    jsr.w MenuQueueTransfer
if !JP == 0
    ldx.w #$FC3E
    jsr.w MenuQueueTransfer
endif
    plp
    rts

; @routine C2:BEDC MenuTechDrawTargets
; WHAT IT DOES: Draws the active members a tech can be used on, with their vitals and figures.
; HOW: Each one gets a panel four lines below the last and a figure at a place from a table; one who has
; few hit points is shown on the knees. The limit is looked up by the place in the party here and by the
; character elsewhere, so it can be that of another member.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2BEDC, $C2BFBA)
MenuTechDrawTargets:
    php
    rep #$30
    lda.w #$3662
    sta.b tile_map_place
    stz.b member_row
.L1:
    rep #$30
    jsr.w MenuCopyChosenMember
    ora.b menu_zero
    bne .L3
    jsr.w MenuNameAndColour
    ldx.w #ver($C056,$BE7A)
    jsr.w MenuCommandsRun
    lda.w member_copy
    jsr.w MenuFigureSlot
    lda.b member_row
    asl a
    tax
    lda.l tech_target_places,x
    sta.w figure_place,y
    lda.b tile_map_place
    clc
    adc.w #$0100
    sta.b tile_map_place
    lda.w low_hit_points,x
    cmp.w member_copy+3
    sep #$20
    lda.b #$00
    sta.w figure_hidden,y
    bcc .L2
    lda.b #$12
.L2:
    sta.w figure_pose,y
    inc.b member_row
    lda.b member_row
    cmp.b party_count
    bne .L1
.L3:
    plp
    rts
