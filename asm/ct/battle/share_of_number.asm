; Quick shares of a number: a fifth, a tenth and so on, by shifts and differences, without a division.
; Each starts from a simple fraction and takes ever smaller parts of it away. The result is a little too
; large.

; @routine C1:C02A BattleFifthOf
; WHAT IT DOES: A fifth of a byte.
; HOW: 1/4 less 1/8, 1/16, 1/128 and 1/256 of it, with 8 bits of fraction, which are cut off at the end.
; WAITS: no.
; Entry: A the number. Exit: the share as a word in the result's place; y a byte left over from the sums.
    %at($C1C02A, $C1C02A)
BattleFifthOf:
    rep #$20
    xba
    lsr a
    lsr a
    tay
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    and.w #$FF00
    xba
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C063 BattleThreeTenthsOf
; WHAT IT DOES: Three tenths of a byte.
; HOW: 1/2 less 1/4, 1/8, 1/64 and 1/128 of it, with 8 bits of fraction, which are cut off at the end.
; WAITS: no.
; Entry: A the number. Exit: the share as a word in the result's place; y a byte left over from the sums.
    %at($C1C063, $C1C063)
BattleThreeTenthsOf:
    rep #$20
    xba
    lsr a
    tay
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    and.w #$FF00
    xba
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C09A BattleThreeFifthsOf
; WHAT IT DOES: Three fifths of a byte. Nothing is known to reach it.
; HOW: The number less 1/4, 1/8, 1/64, 1/128 and 1/1024 of it, with 8 bits of fraction, cut off at the end.
; WAITS: no.
; Entry: A the number. Exit: the share as a word in the result's place.
    %at($C1C09A, $C1C09A)
BattleThreeFifthsOf:
    rep #$20
    xba
    tay
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    and.w #$FF00
    xba
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C0DC BattleThreeFifthsOfWord
; WHAT IT DOES: Three fifths of a word. Nothing is known to reach it.
; HOW: The number less 1/4, 1/8, 1/64, 1/128 and 1/1024 of it.
; WAITS: no.
; Entry: A the number. Exit: the share in the result's place.
    %at($C1C0DC, $C1C0DC)
BattleThreeFifthsOfWord:
    rep #$20
    tay
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C119 BattleFourFifthsOf
; WHAT IT DOES: Four fifths of a byte. Nothing is known to reach it.
; HOW: The number less 1/8, 1/16, 1/128 and 1/256 of it, with 8 bits of fraction, cut off at the end.
; WAITS: no.
; Entry: A the number. Exit: the share as a word in the result's place.
    %at($C1C119, $C1C119)
BattleFourFifthsOf:
    rep #$20
    xba
    tay
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    and.w #$FF00
    xba
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C150 BattleFourFifthsOfWord
; WHAT IT DOES: Four fifths of a word. Nothing is known to reach it.
; HOW: The number less 1/8, 1/16, 1/128 and 1/256 of it.
; WAITS: no.
; Entry: A the number. Exit: the share in the result's place.
    %at($C1C150, $C1C150)
BattleFourFifthsOfWord:
    rep #$20
    tay
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C182 BattleTenthOf
; WHAT IT DOES: A tenth of a byte. Nothing is known to reach it.
; HOW: 1/8 less 1/8, 1/16 and 1/128 of it, with 8 bits of fraction, which are cut off at the end.
; WAITS: no.
; Entry: A the number. Exit: the share as a word in the result's place.
    %at($C1C182, $C1C182)
BattleTenthOf:
    rep #$20
    xba
    lsr a
    lsr a
    lsr a
    tay
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    and.w #$FF00
    xba
    sta.b battle_kept_number
    tdc
    sep #$20
    rts

; @routine C1:C1B2 BattleTenthOfWord
; WHAT IT DOES: A tenth of a word.
; HOW: 1/8 less 1/8, 1/16 and 1/128 of it.
; WAITS: no.
; Entry: A the number. Exit: the share in the result's place; y the share before the last part was taken
; away; carry set, as nothing is borrowed.
    %at($C1C1B2, $C1C1B2)
BattleTenthOfWord:
    rep #$20
    lsr a
    lsr a
    lsr a
    tay
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    tay
    lda.b battle_work_second
    lsr a
    lsr a
    lsr a
    sta.b battle_work_second
    tya
    sec
    sbc.b battle_work_second
    sta.b battle_kept_number
    tdc
    sep #$20
    rts
