; pitch.asm: from a semitone number to the pitch a voice's DSP registers get.

org !AT_WorkOutPitch

; @routine SPC:06BD WorkOutPitch
; WHAT IT DOES: Works out the DSP pitch of a note for the track's instrument.
; HOW: The note over 12 is octave and semitone. The semitone's frequency is multiplied
; by the instrument's 16-bit fraction, its high byte moved by the track's detune. A
; fraction below one half stands for one and that much: the frequency itself is added.
; The result is doubled or halved until it is in the note's octave, octave 4 being the
; table's. The test for a negative octave never holds: 255 over 12 is 21.
; WAITS: no.
; Entry: A the note, X the track, also in zTrack. Exit: zMath the pitch, X kept.
WorkOutPitch:
    mov x,#$0C
    mov y,#$00
    div ya,x
    mov.b x,!zTrack
    mov.b !zTemp2,a
    mov a,y
    asl a
    mov y,a
    mov.w a,NoteFrequencies+y
    mov.b !zMath2,a
    mov.w a,NoteFrequencies+1+y
    mov.b !zMath2+1,a
    mov y,a
    mov.w a,!vTuning+x
    clrc
    adc.w a,!vDetune+x
    mov.b !zTemp,a
    mul ya
    movw !zMath,ya
    mov.b y,!zMath2
    mov.b a,!zTemp
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zMath
    movw !zMath,ya
    mov.w a,!vTuning+1+x
    beq .no_fine
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zMath
    bra .below_one
.no_fine:
    mov.b a,!zMath
.below_one:
    bbs !zTemp.7,.to_octave
    addw ya,!zMath2
    ; the table is octave 4
.to_octave:
    movw !zMath,ya
    mov a,#$04
    mov.b y,!zTemp2
    bmi .halve
    beq .halve
    cmp.b a,!zTemp2
    bcs .at_most_4
.double:
    asl.b !zMath
    rol.b !zMath+1
    inc a
    cbne !zTemp2,.double
    ret
.halve:
    lsr.b !zMath+1
    ror.b !zMath
    dec a
.at_most_4:
    cbne !zTemp2,.halve
    ret

org !AT_WriteVoicePitch

; @routine SPC:0A78 WriteVoicePitch
; WHAT IT DOES: Writes a voice's pitch to the DSP: the note's, with its vibrato and the
; S-CPU's pitch ratio, one for the music and one for the upper pair of effect voices.
; HOW: The music's ratio below $80 adds twice its part of the pitch, $80 and up takes
; the pitch down to that part. The effects' ratio only adds: $80 doubles the pitch. 0
; leaves either alone; the lower pair of effect voices has none.
; WAITS: no.
; Entry: X the track; zTemp + 1 the voice's DSP_PITCH register. Exit: X kept.
WriteVoicePitch:
    mov.w a,!vPitch+x
    clrc
    adc.w a,!vVibratoPitch+x
    mov.b !zTemp+2,a
    mov.w a,!vPitch+1+x
    adc.w a,!vVibratoPitch+1+x
    mov.b !zTemp+3,a
    cmp x,#$10
    bcc .music
    cmp x,#$1C
    bcs .upper_effect
.as_it_is:
    movw ya,!zTemp+2
    bra .write
.upper_effect:
    mov.b y,!zEffectPitchScale
    beq .as_it_is
    mul ya
    movw !zTemp+4,ya
    mov.b y,!zEffectPitchScale
    mov.b a,!zTemp+2
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+4
    asl a
    mov.b !zTemp+6,a
    mov a,y
    rol a
    mov y,a
    mov.b a,!zTemp+6
    addw ya,!zTemp+2
    bra .write
.music:
    mov.b y,!zPitchScale+1
    mul ya
    movw !zTemp+4,ya
    mov.b y,!zPitchScale+1
    mov.b a,!zTemp+2
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+4
    bbs !zPitchScale+1.7,.write
    asl a
    mov.b !zTemp+6,a
    mov a,y
    rol a
    mov y,a
    mov.b a,!zTemp+6
    addw ya,!zTemp+2
.write:
    mov.b !zTemp,x
    mov.b x,!zTemp+1
    mov.b !DSP_ADDRESS,x
    mov.b !DSP_DATA,a
    inc x
    mov.b !DSP_ADDRESS,x
    mov.b !DSP_DATA,y
    mov.b x,!zTemp
.done:
    ret
