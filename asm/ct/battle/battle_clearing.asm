; Emptying the battle's memory: all of it at the start, and single lists again and again.

; @routine FD:A982 BattleClearMemory
; WHAT IT DOES: Empties the memory the battle's rules work in, before anything else.
; HOW: From the list of targets to the last of the battle's bytes.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDA982, $FDA982)
BattleClearMemory:
    tdc
    ldx.w #$AD89
.L1:
    sta.w battle_work_first,x
    inx
    cpx.w #$B3F5
    bcc .L1
    rtl

; @routine FD:ACEE BattleClearShownResults
; WHAT IT DOES: Empties the list of numbers shown over the fighters.
; HOW: Four pages of 44 bytes, and the page in hand is the first again.
; WAITS: no.
; Entry: nothing. Exit: A only its high byte.
    %at($FDACEE, $FDACEE)
BattleClearShownResults:
    tdc
    tax
    sta.w shown_page
.L1:
    sta.w shown_points,x
    inx
    cpx.w #$00B0
    bcc .L1
    rtl

; @routine FD:ACFD BattleClearResults
; WHAT IT DOES: Empties the battle's own list of losses and gains.
; HOW: Three parts of 44 bytes.
; WAITS: no.
; Entry: nothing. Exit: A only its high byte; the carry set.
    %at($FDACFD, $FDACFD)
BattleClearResults:
    tdc
    tax
.L1:
    sta.w fighter_point_changes,x
    inx
    cpx.w #$0084
    bcc .L1
    rtl

; @routine FD:AD09 BattleClearCommandLists
; WHAT IT DOES: Marks every place in the lists of the party's techniques as empty.
; HOW: 420 bytes of 255.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDAD09, $FDAD09)
BattleClearCommandLists:
    tdc
    tax
    lda.b #$FF
.L1:
    sta.w technique_menu_records,x
    inx
    cpx.w #$01A4
    bcc .L1
    rtl

; @routine FD:B732 BattleClearCounters
; WHAT IT DOES: Sets the marks, spoils and lists of a battle to their first values.
; HOW: Most to 0, lists of fighters to 255. Two lists for the enemies are filled twice; the second time
; counts.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($FDB732, $FDB732)
BattleClearCounters:
    tdc
    tax
    stx.b attack_number_1
    stx.b attack_number_2
    stx.b attack_number_3
    stx.b added_effect_value_1
    stx.b added_effect_value_2
    stx.b added_effect_kept
    stx.w timers_held
    sta.w attack_marks
    sta.w script_spare_mark
    sta.w chosen_count
    sta.w answers_due
    sta.w party_may_answer
    stx.w spoils_experience
    stx.w spoils_money
    stx.w spoils_technique_points
    sta.w spoils_technique_points+2
    sta.w spoils_to_tell
    stx.w member_level_news
    stx.w member_level_news+2
    stx.w member_tech_news+1
.L1:
    sta.w attack_note,x
    inx
    cpx.w #$0030
    bcc .L1
    tax
.L2:
    sta.w spoils_items,x
    inx
    cpx.w #$0006
    bcc .L2
    tax
    lda.b #$FF
.L3:
    stz.w script_part_numbers,x
    sta.w enemy_script_parts_begun,x
    inx
    cpx.w #$0008
    bcc .L3
    tdc
    tax
    lda.b #$FF
.L4:
    sta.w chosen_targets,x
    sta.w script_target_remembered,x
    inx
    cpx.w #$000B
    bcc .L4
    tdc
    sta.w any_enemy_falls
    tax
.L5:
    sta.w enemy_script_ready,x
    sta.w enemy_falls,x
    sta.w enemy_gone_marks,x
    sta.w script_counters,x
    sta.w enemy_spare_marks,x
    inx
    cpx.w #$0008
    bcc .L5
    stz.w points_kind
    tdc
    tax
    lda.b #$FF
.L6:
    sta.w member_techniques_new,x
    inx
    cpx.w #$0018
    bcc .L6
    stz.w pair_techniques_place
    stz.w triple_technique_new
    lda.b #$03
    sta.w next_menu_member
    tdc
    tax
    lda.b #$FF
.L7:
    sta.w script_part_numbers,x
    sta.w enemy_script_parts_begun,x
    inx
    cpx.w #$0008
    bcc .L7
    sta.w member_menu_entries+5
    sta.w member_menu_entries+12
    sta.w member_menu_entries+19
    rtl
