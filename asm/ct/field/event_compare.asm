; The comparisons that the script's conditional jumps use: eight ways for bytes and eight for words. The
; first value is a variable or a flag byte, the second what it is compared with; both are in scratch
; memory. An answer of true means that the comparison does NOT hold, and the script jumps.

; @routine C0:6487 EventCompareByteEqual
; WHAT IT DOES: Tells whether the two bytes are equal.
; HOW: Way 0: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C06487, $C06487)
EventCompareByteEqual:
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq EventCompareByteHolds
    sec
    rts

; @routine C0:648F EventCompareByteNotEqual
; WHAT IT DOES: Tells whether the two bytes differ.
; HOW: Way 1: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C0648F, $C0648F)
EventCompareByteNotEqual:
    lda.b field_scratch_word
    cmp.b field_scratch_count
    bne EventCompareByteHolds
    sec
    rts

; @routine C0:6497 EventCompareByteGreater
; WHAT IT DOES: Tells whether the first byte is greater than the second.
; HOW: Way 2: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C06497, $C06497)
EventCompareByteGreater:
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq .L1
    bcs EventCompareByteHolds
.L1:
    sec
    rts

; @routine C0:64A1 EventCompareByteLess
; WHAT IT DOES: Tells whether the first byte is less than the second.
; HOW: Way 3: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064A1, $C064A1)
EventCompareByteLess:
    lda.b field_scratch_word
    cmp.b field_scratch_count
    bcc EventCompareByteHolds
    sec
    rts

; @routine C0:64A9 EventCompareByteAtLeast
; WHAT IT DOES: Tells whether the first byte is as great as the second or greater.
; HOW: Way 4: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064A9, $C064A9)
EventCompareByteAtLeast:
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq EventCompareByteHolds
    bcs EventCompareByteHolds
    sec
    rts

; @routine C0:64B3 EventCompareByteHolds
; WHAT IT DOES: The answer that a comparison of bytes holds, so that the script goes on without a jump.
; HOW: Shared end of the eight comparisons.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C064B3, $C064B3)
EventCompareByteHolds:
    clc
    rts

; @routine C0:64B5 EventCompareByteAtMost
; WHAT IT DOES: Tells whether the first byte is as great as the second or less.
; HOW: Way 5: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064B5, $C064B5)
EventCompareByteAtMost:
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq EventCompareByteHolds
    bcc EventCompareByteHolds
    sec
    rts

; @routine C0:64BF EventCompareByteAnyBit
; WHAT IT DOES: Tells whether the two bytes have a bit in common.
; HOW: Way 6: the two are ANDed.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064BF, $C064BF)
EventCompareByteAnyBit:
    lda.b field_scratch_word
    and.b field_scratch_count
    bne EventCompareByteHolds
    sec
    rts

; @routine C0:64C7 EventCompareByteEitherBit
; WHAT IT DOES: Tells whether either byte has any bit set.
; HOW: Way 7: the two are ORed.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064C7, $C064C7)
EventCompareByteEitherBit:
    lda.b field_scratch_word
    ora.b field_scratch_count
    bne EventCompareByteHolds
    sec
    rts

; @routine C0:64CF EventCompareWordEqual
; WHAT IT DOES: Tells whether the two words are equal.
; HOW: Way 0: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064CF, $C064CF)
EventCompareWordEqual:
    rep #$20
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq EventCompareWordHolds
    sep #$20
    sec
    rts

; @routine C0:64DB EventCompareWordNotEqual
; WHAT IT DOES: Tells whether the two words differ.
; HOW: Way 1: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064DB, $C064DB)
EventCompareWordNotEqual:
    rep #$20
    lda.b field_scratch_word
    cmp.b field_scratch_count
    bne EventCompareWordHolds
    sep #$20
    sec
    rts

; @routine C0:64E7 EventCompareWordGreater
; WHAT IT DOES: Tells whether the first word is greater than the second.
; HOW: Way 2: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064E7, $C064E7)
EventCompareWordGreater:
    rep #$20
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq .L1
    bcs EventCompareWordHolds
.L1:
    sep #$20
    sec
    rts

; @routine C0:64F5 EventCompareWordLess
; WHAT IT DOES: Tells whether the first word is less than the second.
; HOW: Way 3: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C064F5, $C064F5)
EventCompareWordLess:
    rep #$20
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq .L1
    bcc EventCompareWordHolds
.L1:
    sep #$20
    sec
    rts

; @routine C0:6503 EventCompareWordAtLeast
; WHAT IT DOES: Tells whether the first word is as great as the second or greater.
; HOW: Way 4: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C06503, $C06503)
EventCompareWordAtLeast:
    rep #$20
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq EventCompareWordHolds
    bcs EventCompareWordHolds
    sep #$20
    sec
    rts

; @routine C0:6511 EventCompareWordAtMost
; WHAT IT DOES: Tells whether the first word is as great as the second or less.
; HOW: Way 5: one compare without signs.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C06511, $C06511)
EventCompareWordAtMost:
    rep #$20
    lda.b field_scratch_word
    cmp.b field_scratch_count
    beq EventCompareWordHolds
    bcc EventCompareWordHolds
    sep #$20
    sec
    rts

; @routine C0:651F EventCompareWordHolds
; WHAT IT DOES: The answer that a comparison of words holds, so that the script goes on without a jump.
; HOW: Shared end of the eight comparisons.
; WAITS: no.
; Entry: nothing. Exit: false.
    %at($C0651F, $C0651F)
EventCompareWordHolds:
    sep #$20
    clc
    rts

; @routine C0:6523 EventCompareWordAnyBit
; WHAT IT DOES: Tells whether the two words have a bit in common.
; HOW: Way 6: the two are ANDed.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C06523, $C06523)
EventCompareWordAnyBit:
    rep #$20
    lda.b field_scratch_word
    and.b field_scratch_count
    bne EventCompareWordHolds
    sep #$20
    sec
    rts

; @routine C0:652F EventCompareWordEitherBit
; WHAT IT DOES: Tells whether either word has any bit set.
; HOW: Way 7: the two are ORed.
; WAITS: no.
; Entry: the two values, in scratch memory. Exit: false if it holds, true if not.
    %at($C0652F, $C0652F)
EventCompareWordEitherBit:
    rep #$20
    lda.b field_scratch_word
    ora.b field_scratch_count
    bne EventCompareWordHolds
    sep #$20
    sec
    rts
