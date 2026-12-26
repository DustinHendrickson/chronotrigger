; The game's two sets of sound effects: which one the sound program has, and sending the other.

; @routine C7:08E3 SoundChangeEffects
; WHAT IT DOES: Command $70: loads the other set of effects, if it is not there already, while the music
; plays on.
; HOW: 0 asks for the first set, anything else for the second. The sound program is told to take data,
; then the set is sent and the transfer ended.
; WAITS: for the sound program all the way through, and at the end until it has taken up its work again.
; Entry: the request: the set in the second byte; the caller's Y, X and A. Exit: nothing.
    %at($C708E3, $C708E3)
SoundChangeEffects:
    sep #$20
    lda.b sound_value_1
    clc
    adc.b #$FF
    lda.b #$00
    rol a
    cmp.b sound_effect_set_loaded
    beq .L4
    sta.b sound_effect_set
    sta.b sound_effect_set_loaded
    lda.b #$FE
    sta.w APUIO0
.L1:
    cmp.w APUIO0
    bne .L1
    inc a
    and.b #$7F
    sta.b sound_step_count
    jsr.w SoundSendEffects
    lda.b #$E0
    ldx.w #$0400
    sta.w APUIO1
    sta.w APUIO0
.L2:
    cmp.w APUIO0
    beq .L3
    dex
    bne .L2
.L3:
    cmp.w APUIO0
    beq .L3
.L4:
    jmp.w SoundRequestDone

; @routine C7:0922 SoundSendEffects
; WHAT IT DOES: Sends the set of effects that is wanted.
; HOW: Goes to $2F00 of the sound processor's memory: for command $70 in the kind of block that lets the
; music play on, else, with a song, in the plain kind. A block that is not taken is ended and opened again.
; WAITS: for the sound program after every step.
; Entry: which set; the command; the count. Exit: the effects are no longer marked as overwritten.
    %at($C70922, $C70922)
SoundSendEffects:
    sep #$20
    lda.b #$2F
    sta.w APUIO3
    lda.b #$00
    sta.w APUIO2
    lda.b sound_command
    cmp.b #$70
    bne .L1
    lda.b #$05
    bra .L2
.L1:
    lda.b #$03
.L2:
    sta.w APUIO1
    sta.b sound_block_kind
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    lda.b sound_block_kind
    cmp.w APUIO1
    beq .L3
    jsr.w SoundEndBlock
    bra SoundSendEffects
.L3:
    lda.b sound_effect_set
    bne .L5
    lda.l sound_effects_one
    sta.b sound_length_scratch
    lda.l sound_effects_one+1
    sta.b sound_length_scratch+1
if !JP == 0
    lda.b #$0B
else
    lda.b #$79
endif
    sta.b sound_data_pointer
if !JP == 0
    lda.b #$43
else
    lda.b #$42
endif
    sta.b sound_data_pointer+1
    lda.b #$C7
    sta.b sound_data_bank
    ldx.b sound_length_scratch
    ldy.w #$0000
.L4:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bne .L4
    stz.b sound_effects_overwritten
    lda.b #$E0
    sta.b sound_step_count
    rts
.L5:
    lda.l sound_effects_two
    sta.b sound_length_scratch
    lda.l sound_effects_two+1
    sta.b sound_length_scratch+1
if !JP == 0
    lda.b #$0D
else
    lda.b #$7B
endif
    sta.b sound_data_pointer
if !JP == 0
    lda.b #$5B
else
    lda.b #$5A
endif
    sta.b sound_data_pointer+1
    lda.b #$C7
    sta.b sound_data_bank
    ldx.b sound_length_scratch
    ldy.w #$0000
.L6:
    lda.b [sound_data_pointer],y
    sta.w APUIO1
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO2
    iny
    lda.b [sound_data_pointer],y
    sta.w APUIO3
    iny
    lda.b sound_step_count
    jsr.w SoundStep
    sta.b sound_step_count
    dex
    dex
    dex
    bne .L6
    stz.b sound_effects_overwritten
    lda.b #$E0
    sta.b sound_step_count
    rts
