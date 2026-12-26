; Moving about in the party's order: the exchange of two members, the cursor among the active and the
; reserve members, and the scrolling of the reserve members' list.

; @routine C2:C70C MenuOrderExchange
; WHAT IT DOES: Exchanges the member who was taken with the one under the cursor.
; HOW: The two change places in the party's list. In the map the two panels are swapped, unless the first
; one has been scrolled out of sight; then a place outside the screen stands for it.
; WAITS: no.
; Entry: the two members' places at $0F00 and $0F01, the cursor's at $7F, the first one's at $0D9C. Exit:
; nothing.
    %at($C2C70C, $C2C7DE)
MenuOrderExchange:
    php
    sep #$30
    ldx.w screen_work
    lda.w party_members,x
    sta.b menu_work
    ldy.w exchange_second_place
    lda.w party_members,y
    sta.w party_members,x
    lda.b menu_work
    sta.w party_members,y
    jsr.w MenuListMembers
    lda.w second_hand_row
    cmp.b #$03
    bcc .L1
    clc
    adc.w second_hand_list_scroll
    sec
    sbc.b order_list_scroll
    sta.w second_hand_row
    sec
    sbc.b #$03
    cmp.b #$04
    bcc .L1
    lda.b #$02
    sta.b window_command
    lda.b #$20
    sta.b window_command+1
    bra .L2
.L1:
    lda.w second_hand_row
    jsr.w MenuOrderPanelPlace
    lda.b menu_work
    sta.b window_command
    lda.b menu_work+1
    sta.b window_command+1
.L2:
    lda.b list_scroll_first
    jsr.w MenuOrderPanelPlace
    lda.b menu_work
    sta.w window_command+2
    lda.b menu_work+1
    sta.w window_command+3
    rep #$30
    lda.w #$2E00
    sta.b tile_map_place
    lda.w #$050A
    sta.b window_command+4
    jsr.w MenuCommandSwap
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    jsr.w MenuOrderList
    jsr.w MenuOrderPlaceFigures
    plp
    rts

; @routine C2:C784 MenuOrderPanelPlace
; WHAT IT DOES: Says where the panel of a place in the party is on the screen.
; HOW: The first three are the left column, the others the right one, six lines each. Without the reserve
; members the only column is further to the middle.
; WAITS: no.
; Entry: A is the place as the cursor counts it. Exit: the column at $00, the line at $01.
    %at($C2C784, $C2C856)
MenuOrderPanelPlace:
    ldx.b #$03
    cmp.b #$03
    bcc .L1
    sbc.b #$03
    ldx.b #$13
.L1:
    stx.b menu_work
    and.b #$07
    asl a
    pha
    asl a
    adc.b 1,s
    adc.b #$02
    sta.b menu_work+1
    lda.w active_members_only
    beq .L2
    lda.b #$09
    sta.b menu_work
.L2:
    pla
    rts

; @routine C2:C805 MenuOrderMove
; WHAT IT DOES: Puts the cursor on a member of the party after the pad was read, and shows the figures as
; they stand.
; HOW: With more than four reserve members the list can scroll at its edge. Places that are empty or whose
; member has to stay are passed over in the direction pressed. If nobody can be moved, the cursor stays at
; the first place.
; WAITS: for the frames of a scroll.
; Entry: the direction at $5A, the cursor at $54. Exit: the member's place at $0F0D, with the marks of a
; place; the cursor also at $7F.
    %at($C2C805, $C2C8D7)
MenuOrderMove:
    php
    sep #$30
    stz.w second_hand_shift
    lda.w setting_shown_or_movable_reserve
    cmp.b #$05
    bcc .L1
    lda.b pressed_directions
    bpl .L1
    jsr.w MenuOrderScroll
.L1:
    lda.w setting_shown_or_movable_active
    ora.w setting_shown_or_movable_reserve
    bne .L2
    stz.b menu_cursor
    lda.b #$40
    bra .L4
.L2:
    lda.b menu_cursor
    cmp.b #$03
    bcc .L3
    clc
    adc.b order_list_scroll
.L3:
    tax
    lda.w order_screen_places,x
    bit.b #$C0
    beq .L4
    jsr.w MenuOrderSkip
    bra .L1
.L4:
    sta.w gauge_chosen_or_order_place
    jsr.w MenuOrderShowFigures
    lda.b #$04
    trb.w line_table_marks
    stz.b cursor_mirrored
    lda.b menu_cursor
    sta.b list_scroll_first
    cmp.b #$03
    bcc .L5
    inc.b cursor_mirrored
.L5:
    plp
    ldx.w #ver($FC37,$FD16)
    jmp.w MenuQueueTransfer

; @routine C2:C85B MenuOrderScroll
; WHAT IT DOES: Scrolls the list of reserve members by one when the cursor leaves it at the top or the
; bottom.
; HOW: Sets which way the list and the figures move; the routine below does it. At the list's ends only the
; cursor stays.
; WAITS: for the frames of the scroll.
; Entry: the direction at $5A, the first row shown at $80. Exit: the same place, and the cursor at $54.
    %at($C2C85B, $C2C92D)
MenuOrderScroll:
    lda.b pressed_directions
    and.b #$08
    beq .L2
    lda.b #$03
    sta.b menu_cursor
    lda.b order_list_scroll
    beq .L1
    dec.b order_list_scroll
    lda.b #$D0
    sta.w second_hand_shift
    php
    rep #$30
    lda.w #$2613
    sta.b glide_second_shift
    lda.w #$FFF8
    sta.w slide_step
    lda.w #$000E
    sta.b menu_work_22
    jsr.w MenuOrderScrollFrames
    plp
.L1:
    rts
.L2:
    lda.w setting_shown_or_movable_reserve
    sec
    sbc.b #$03
    sta.b menu_work
    lda.b #$06
    sta.b menu_cursor
    lda.b order_list_scroll
    inc a
    cmp.b menu_work
    bcs .L1
    sta.b order_list_scroll
    lda.b #$30
    sta.w second_hand_shift
    php
    rep #$30
    lda.w #$2013
    sta.b glide_second_shift
    lda.w #$0008
    sta.w slide_step
    lda.w #$0010
    sta.b menu_work_22
    jsr.w MenuOrderScrollFrames
    plp
    rts

; @routine C2:C8BA MenuOrderScrollFrames
; WHAT IT DOES: Moves the list of reserve members by one panel, a line of letters each frame.
; HOW: The panel that comes in is drawn first, below or above the others, and the whole column copied
; aside. Each frame a window of it one line further is copied back, and the figures and the bar follow.
; WAITS: five frames.
; Entry: only the high byte of A means anything and is handed on; the step at $0D22, the window's place in
; the copy at $24, the place of the new panel at $22. Exit: nothing.
    %at($C2C8BA, $C2C98C)
MenuOrderScrollFrames:
    php
    sep #$30
    lda.b menu_cursor
    sec
    sbc.b #$03
    clc
    adc.b order_list_scroll
    sta.b menu_work
    adc.b party_count
    sta.b member_row
    jsr.w MenuCopyChosenMember
    jsr.w MenuOrderDrawPanel
    lda.b #$04
    tsb.w line_table_marks
    rep #$30
    lda.w #$2E00
    sta.b tile_map_place
    lda.w #$0213
    sta.b window_command
    lda.b glide_second_shift
    sta.b window_command+2
    lda.w #$180A
    sta.b window_command+4
    jsr.w MenuCommandCopy
    stz.w slide_distance
    lda.w #$0006
    sta.w slide_frames
.L1:
    inc.b glide_second_shift+1
    lda.w slide_step
    bpl .L2
    dec.b glide_second_shift+1
    dec.b glide_second_shift+1
.L2:
    lda.w second_hand_shift
    sec
    sbc.w slide_step
    sta.w second_hand_shift
    bcs .L3
    dec.w scroll_bar_position
    dec.w scroll_bar_position
.L3:
    inc.w scroll_bar_position
    jsr.w MenuOrderScrollFigures
    lda.w #$2E00
    sta.b tile_map_place
    lda.b glide_second_shift
    sta.b window_command
    lda.w #$0213
    sta.b window_command+2
    jsr.w MenuCommandCopy
    ldx.w #ver($FBE3,$FCC2)
    jsr.w MenuQueueTransfer
    dec.w slide_frames
    beq .L4
    jsr.w MenuTaskPause
    bra .L1
.L4:
    stz.w second_hand_shift
    stz.w slide_step
    jsr.w MenuOrderPlaceFigures
    jsr.w MenuCursorSound
    plp
    rts

; @routine C2:C949 MenuOrderScrollFigures
; WHAT IT DOES: Moves the figures of the reserve members by the step of a scroll.
; HOW: Each one's height goes down by the step, and its colours are set back to the plain ones.
; WAITS: no.
; Entry: the step at $0D22, the number of reserve members at $0F0C. Exit: nothing.
    %at($C2C949, $C2CA1B)
MenuOrderScrollFigures:
    phx
    php
    sep #$30
    ldx.w setting_shown_or_movable_reserve
.L1:
    lda.w order_screen_places+2,x
    tay
    lda.w party_members,y
    rep #$10
    jsr.w MenuFigureSlot
    lda.w figure_place,y
    sec
    sbc.w slide_step
    sta.w figure_place,y
    lda.b #$00
    sta.w figure_pose,y
    sep #$10
    dex
    bne .L1
    plp
    plx
    rts

; @routine C2:C973 MenuOrderShowFigures
; WHAT IT DOES: Shows with the figures who is under the cursor and who was taken.
; HOW: All nine places plain first, then the one under the cursor, then the one taken, if there is one.
; WAITS: no.
; Entry: the member's place at $0F0D, the one taken at $0F00 ($FF for none). Exit: nothing.
    %at($C2C973, $C2CA45)
MenuOrderShowFigures:
    sep #$30
    lda.b #$08
    sta.b menu_work
    ldy.b #$00
.L1:
    ldx.b menu_work
    jsr.w MenuOrderShowFigure
    dec.b menu_work
    bpl .L1
    ldy.b #$01
    ldx.w gauge_chosen_or_order_place
    jsr.w MenuOrderShowFigure
    lda.w screen_work
    bpl .L2
    rts
.L2:
    ldy.b #$0B
    ldx.w screen_work

; @routine C2:C997 MenuOrderShowFigure
; WHAT IT DOES: Sets how the figure of one place in the party is shown.
; HOW: The character's number gives the figure's slot; an empty place has none.
; WAITS: no.
; Entry: X is the place, Y the way to show it. Exit: nothing.
    %at($C2C997, $C2CA69)
MenuOrderShowFigure:
    php
    lda.w party_members,x
    bmi .L1
    rep #$30
    and.w #$00FF
    xba
    lsr a
    lsr a
    tax
    sep #$20
    tya
    sta.w figure_pose,x
.L1:
    plp
    rts

; @routine C2:C9AE MenuOrderSkip
; WHAT IT DOES: Moves the cursor on from a place it cannot stay at.
; HOW: After left or right with nobody to be moved in the column it came to, it goes back to the column it
; came from. Otherwise it goes to the next place up or down, by the table the cursor itself moves with.
; WAITS: no.
; Entry: the direction at $5A, the cursor at $54. Exit: the cursor at $54.
    %at($C2C9AE, $C2CA80)
MenuOrderSkip:
    lda.b pressed_directions
    and.b #$03
    beq .L3
    lda.b menu_cursor
    cmp.b #$03
    bcs .L1
    ldx.w setting_shown_or_movable_active
    bne .L3
    adc.b #$03
    bra .L2
.L1:
    ldx.w setting_shown_or_movable_reserve
    bne .L3
    sbc.b #$03
.L2:
    sta.b menu_cursor
    rts
.L3:
    lda.b menu_cursor
    jsr.w MenuCursorEntry
    lda.b pressed_directions
    bit.b #$08
    bne .L4
    lda.w cursor_place_down,x
    bra .L5
.L4:
    lda.w cursor_place_up,x
.L5:
    and.b #$0F
    sta.b menu_cursor
    rts
