; The start of a text and its steps, for all text windows: the field's, the world's and the
; battle's. A text is begun with its number and a list; each step then draws some letters. The
; state of a text is a small block of work RAM.

; @routine C2:57DF TextStart
; WHAT IT DOES: Begins a text: finds it in its list and sets the state so that the next step draws the
; first letter.
; HOW: The list holds 16-bit addresses in its own bank. Letters start 8 pixels in, or at the very left
; where there is one line only or the margin is switched off. The numbers a text can show are
; taken from the start of the text's own block of work RAM on.
; WAITS: no.
; Entry: the text's number, its list and the way of drawing in the text's block. Exit: a: 0; x: 0; y: the
; low byte of twice the text's number.
    %at($C257DF, $C257E8)
TextStart:
    php
    rep #$20
    phd
    lda.w #$0200
    tcd
    lda.b text_number
    and.w #$00FF
    asl a
    tay
    lda.b [text_list_pointer],y
    sta.b text_pointer
    lda.w #$0000
    sep #$20
    lda.b text_list_bank
    sta.b text_pointer+2
    stz.b text_reads_from
    lda.b text_manner
    cmp.b #$02
    bne .L1
    lda.b #$00
    bra .L2
.L1:
    lda.b #$08
.L2:
    sta.b text_pixel_x
    lda.b text_manner
    bpl .L3
    stz.b text_pixel_x
.L3:
    lda.b #$04
    sta.b text_stop
    ldx.w #$0200
    stx.b text_inserts
    lda.b #$00
    sta.b text_inserts+2
    stz.b text_letters_in_line
    pld
    plp
    rtl

; @routine C2:5823 TextStep
; WHAT IT DOES: One step of a text: draws as many letters as it was asked for, or up to the next pause.
; HOW: What stopped the text last is dealt with first; it can be over. Then the reader goes on where it
; was: in the text itself, in a common word, in a number, or in a word put in.
; WAITS: no.
; Entry: the text's block, with the number of letters. Exit: a: only its high byte means anything, 0; the
; block says why the step ended.
    %at($C25823, $C2582C)
TextStep:
    php
    rep #$20
    phd
    lda.w #$0200
    tcd
    lda.w #$0000
    sep #$20
    jsr.w TextResume
    bcs .L1
    lda.b text_reads_from
    asl a
    tax
    jsr.w (TextReadFrom,x)
.L1:
    lda.b #$00
    xba
    pld
    plp
    rtl

; @routine C2:584A TextResume
; WHAT IT DOES: Deals with what stopped the text at the last step: a new line, a new page, a pause, the
; end.
; HOW: The reason, which is the code met in the text, picks the handler.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: carry set if the text is over.
    %at($C2584A, $C25853)
TextResume:
    lda.b text_stop
    asl a
    tax
    jmp.w (TextResumeAfter,x)

; @routine C2:5893 TextIsOver
; WHAT IT DOES: The text is over: nothing more is drawn.
; HOW: Returns with carry set.
; WAITS: no.
; Entry: nothing. Exit: carry set.
    %at($C25893, $C2589C)
TextIsOver:
    sec
    rts

; @routine C2:5895 TextGoesOn
; WHAT IT DOES: The text goes on where it stopped, on the same line.
; HOW: Nothing to set.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C25895, $C2589E)
TextGoesOn:
    bra TextLineReady

; @routine C2:5897 TextNewLine
; WHAT IT DOES: The text goes on at the start of a new line.
; HOW: The margin is that of the window.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C25897, $C258A0)
TextNewLine:
    lda.b #$08
    bra TextNewLineAt

if !JP
; @routine_jp C2:58A4 TextNewLineIndentedJapan
; WHAT IT DOES: The text goes on at the start of a new line that is set in.
; HOW: The margin is 32 pixels, wider than in the American version.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C258A4, $C258A4)
TextNewLineIndentedJapan:
    lda.b #$20
endif

if !JP == 0
; @routine C2:589B TextNewLineIndented
; WHAT IT DOES: The text goes on at the start of a new line that is set in.
; HOW: The margin is 20 pixels.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C2589B, $C2589B)
TextNewLineIndented:
    lda.b #$14
endif

; @routine C2:589D TextNewLineAt
; WHAT IT DOES: The text goes on at the start of a new line.
; HOW: Sets the margin and the count of letters. Where there is one line only, letters start 8 pixels
; further left.
; WAITS: no.
; Entry: a: the margin in pixels. Exit: carry clear.
    %at($C2589D, $C258A6)
TextNewLineAt:
    sta.b text_pixel_x
    stz.b text_letters_in_line
    lda.b text_manner
    and.b #$0F
    cmp.b #$02
    bne TextLineReady
    lda.b text_pixel_x
    sec
    sbc.b #$08
    sta.b text_pixel_x

; @routine C2:58B0 TextLineReady
; WHAT IT DOES: The next letter can be drawn.
; HOW: Returns with carry clear.
; WAITS: no.
; Entry: nothing. Exit: carry clear.
    %at($C258B0, $C258B9)
TextLineReady:
    clc
    rts

; The jump table of TextStep.
    %at($C25842, $C2584B)
TextReadFrom:
    dw lo16(TextReadNext)
    dw lo16(WorldTextWordLetter)
    dw lo16(WorldTextDigit)
    dw lo16(WorldTextHexDigit)

; The jump table of TextResume.
    %at($C25851, $C2585A)
TextResumeAfter:
if !JP
    dw lo16(TextIsOver)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndentedJapan)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndentedJapan)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndentedJapan)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndentedJapan)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
else
    dw lo16(TextIsOver)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndented)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndented)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndented)
    dw lo16(TextNewLine)
    dw lo16(TextNewLineIndented)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
    dw lo16(TextGoesOn)
endif
