; voices.asm: what a voice sounds like between its notes: volume, pan and
; pitch as fades, slides, vibrato, tremolo and pan loops move them.

org !AT_StepTrackFades

; @routine SPC:07AF StepTrackFades
; WHAT IT DOES: One tick of everything that moves in a track by itself: vibrato and
; tremolo delays, volume and pan fades, the pitch slide, the pan loop.
; HOW: The two delays count down with the direct page moved to page one. A fade adds its
; step while it has ticks left, and marks the voice only when the high byte changes. The
; slide adds 24 bits to the pitch and its fraction and clears its step when its time is
; up. The pan loop negates its step every time its timer runs out.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice. Exit: X kept.
StepTrackFades:
    setp
    mov.b a,!vVibratoDelayLeft-256+x
    beq .tremolo_delay
    dec.b !vVibratoDelayLeft-256+x
.tremolo_delay:
    mov.b a,!vTremoloDelayLeft-256+x
    beq .volume_fade
    dec.b !vTremoloDelayLeft-256+x
.volume_fade:
    clrp
    mov.w a,!vVolumeFadeTime+x
    beq .pan_fade
    dec a
    mov.w !vVolumeFadeTime+x,a
    mov.w a,!vVolume+x
    clrc
    adc.w a,!vVolumeStep+x
    mov.w !vVolume+x,a
    mov.w a,!vVolume+1+x
    adc.w a,!vVolumeStep+1+x
    cmp.w a,!vVolume+1+x
    mov.w !vVolume+1+x,a
    beq .pan_fade
    or !zVolumeChanged,!zVoiceBit
.pan_fade:
    mov.w a,!vPanFadeTime+x
    beq .slide
    dec a
    mov.w !vPanFadeTime+x,a
    mov.w a,!vPan+x
    clrc
    adc.w a,!vPanStep+x
    mov.w !vPan+x,a
    mov.w a,!vPan+1+x
    adc.w a,!vPanStep+1+x
    cmp.w a,!vPan+1+x
    mov.w !vPan+1+x,a
    beq .slide
    or !zVolumeChanged,!zVoiceBit
.slide:
    mov.w a,!vSlideStepLow+x
    mov.b !zTemp,a
    mov.w a,!vSlideStep+x
    mov.b !zTemp+1,a
    mov.w a,!vSlideStep+1+x
    mov.b !zTemp+2,a
    movw ya,!zTemp
    bne .sliding
    mov.b a,!zTemp+2
    beq .pan_loop
.sliding:
    mov.w a,!vSlideTime+x
    dec a
    bne .slide_goes_on
    mov.w !vSlideStep+x,a
    mov.w !vSlideStep+1+x,a
    mov.w !vSlideStepLow+x,a
.slide_goes_on:
    mov.w !vSlideTime+x,a
    clrc
    mov.w a,!vPitch+x
    mov y,a
    mov.w a,!vSlideFraction+x
    addw ya,!zTemp
    mov.w !vSlideFraction+x,a
    mov a,y
    mov.w !vPitch+x,a
    mov.b a,!zTemp+2
    adc.w a,!vPitch+1+x
    mov.w !vPitch+1+x,a
    or !zPitchChanged,!zVoiceBit
.pan_loop:
    mov.w a,!vPanLoopDepth+x
    beq .done
    mov.w a,!vPanLoopStep+x
    mov.b !zTemp,a
    mov.w a,!vPanLoopStep+1+x
    mov.b !zTemp+1,a
    mov.w a,!vPanLoopLevel+1+x
    mov y,a
    mov.b !zTemp+2,a
    mov.w a,!vPanLoopLevel+x
    addw ya,!zTemp
    mov.w !vPanLoopLevel+x,a
    mov a,y
    cmp.w a,!vPanLoopLevel+1+x
    mov.w !vPanLoopLevel+1+x,a
    beq .pan_loop_timer
    or !zVolumeChanged,!zVoiceBit
.pan_loop_timer:
    mov.w a,!vPanLoopTimer+x
    dec a
    bne .keep_timer
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
    mov.b a,!zTemp
    mov.w !vPanLoopStep+x,a
    mov.b a,!zTemp+1
    mov.w !vPanLoopStep+1+x,a
    mov.w a,!vPanLoopRate+x
.keep_timer:
    mov.w !vPanLoopTimer+x,a
.done:
    ret

org !AT_UpdateVoice

; @routine SPC:0903 UpdateVoice
; WHAT IT DOES: One timer tick of a sounding voice: moves its vibrato and tremolo, and
; writes its volume and pitch to the DSP if they changed.
; HOW: Both run once their delay is over; an effect's vibrato has no delay. The
; vibrato's level climbs by its step; when its high byte changes, the note's
; vVibratoRange times the level, taken as a signed fraction, is the new vVibratoPitch.
; When the timer of either runs out, TurnLfo gives the next step and the growth left
; goes back into its nibble of vLfoGrowth. The tremolo's level is used as it is by
; WriteVoice, into which this falls.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice, zLayerVolume the S-CPU's volume for it. Exit:
; X kept.
UpdateVoice:
    mov.w a,!vVibratoDepth+x
    beq .no_vibrato
    mov.b !zParam,a
    cmp x,#$10
    bcs .vibrato
    mov.w a,!vVibratoDelayLeft+x
    beq .vibrato
.no_vibrato:
    jmp .tremolo
    ; the vibrato's level climbs
.vibrato:
    mov.w a,!vVibratoStepNow+1+x
    mov y,a
    mov.w a,!vVibratoStepNow+x
    movw !zMath,ya
    mov.w a,!vVibratoLevel+1+x
    mov y,a
    mov.w a,!vVibratoLevel+x
    addw ya,!zMath
    movw !zMath2,ya
    mov.w !vVibratoLevel+x,a
    mov a,y
    cmp.w a,!vVibratoLevel+1+x
    beq .vibrato_timer
    mov.w !vVibratoLevel+1+x,a
    asl.b !zMath2
    rol.b !zMath2+1
    mov.w a,!vVibratoRange+1+x
    mov y,a
    mov.w a,!vVibratoRange+x
    movw !zTemp,ya
    mov.b a,!zMath2+1
    mul ya
    movw !zTemp+2,ya
    mov.b y,!zTemp
    mov.b a,!zMath2+1
    mul ya
    mov a,y
    mov y,#$00
    addw ya,!zTemp+2
    bbc !zMath2+1.7,.store_vibrato
    subw ya,!zTemp
.store_vibrato:
    mov.w !vVibratoPitch+x,a
    mov a,y
    mov.w !vVibratoPitch+1+x,a
    or !zPitchChanged,!zVoiceBit
.vibrato_timer:
    mov.w a,!vVibratoTimer+x
    dec a
    bne .keep_vibrato_timer
    mov.w a,!vVibratoStep+1+x
    mov y,a
    mov.w a,!vVibratoStep+x
    movw !zTemp,ya
    mov.b a,!zMath+1
    mov.b !zMath2,a
    mov.w a,!vLfoGrowth+x
    mov.b !zTemp+3,a
    and !zTemp+3,#$70
    and a,#$07
    call TurnLfo
    mov.w !vVibratoStepNow+x,a
    mov a,y
    mov.w !vVibratoStepNow+1+x,a
    mov.b a,!zTemp+2
    or.b a,!zTemp+3
    mov.w !vLfoGrowth+x,a
    mov.w a,!vVibratoRate+x
.keep_vibrato_timer:
    mov.w !vVibratoTimer+x,a
.tremolo:
    mov.w a,!vTremoloDepth+x
    beq WriteVoice
    mov.b !zParam,a
    mov.w a,!vTremoloDelayLeft+x
    bne WriteVoice
    mov.w a,!vTremoloStepNow+1+x
    mov y,a
    mov.w a,!vTremoloStepNow+x
    movw !zMath,ya
    mov.b !zMath2,y
    mov.w a,!vTremoloLevel+1+x
    mov y,a
    mov.w a,!vTremoloLevel+x
    addw ya,!zMath
    mov.w !vTremoloLevel+x,a
    mov a,y
    cmp.w a,!vTremoloLevel+1+x
    beq .tremolo_timer
    mov.w !vTremoloLevel+1+x,a
    or !zVolumeChanged,!zVoiceBit
.tremolo_timer:
    mov.w a,!vTremoloTimer+x
    dec a
    bne .keep_tremolo_timer
    mov.w a,!vTremoloStep+1+x
    mov y,a
    mov.w a,!vTremoloStep+x
    movw !zTemp,ya
    mov.w a,!vLfoGrowth+x
    mov.b !zTemp+3,a
    and !zTemp+3,#$07
    xcn a
    and a,#$07
    call TurnLfo
    mov.w !vTremoloStepNow+x,a
    mov a,y
    mov.w !vTremoloStepNow+1+x,a
    mov.b a,!zTemp+2
    xcn a
    or.b a,!zTemp+3
    mov.w !vLfoGrowth+x,a
    mov.w a,!vTremoloRate+x
.keep_tremolo_timer:
    mov.w !vTremoloTimer+x,a

; @routine SPC:09F6 WriteVoice
; WHAT IT DOES: Writes a voice's volume and pitch to the DSP if they changed.
; HOW: Nothing is done when no voice at all has changed. The pan is the track's, moved
; by the pan loop; mono stands in the middle. The volume is the track's; a positive
; tremolo level adds its part, a negative one leaves its part; the S-CPU's volume for
; the layer scales it, and a music voice by its expression and the song's volume too, or
; makes it 0 when it is muted. The left gets the pan's complement as a fraction of that,
; the right the pan; zVoiceLevels keeps both. The loop runs until bit 1 of the register
; number comes on, which makes it the pitch's. Falls into WriteVoicePitch. The voice's
; marks are left for MainLoop to clear.
; WAITS: no.
; Entry: X the track, zVoiceBit its voice, zLayerVolume the S-CPU's volume for it. Exit:
; X kept.
WriteVoice:
    movw ya,!zVolumeChanged
    bne .changed
    ret
.changed:
    mov a,x
    and a,#$0F
    mov.b !zTemp,a
    xcn a
    lsr a
    mov.b !zTemp+1,a
    mov.b a,!zVoiceBit
    and.b a,!zVolumeChanged
    beq .pitch
    mov !zTemp+2,#$80
    bbs !zSoundFlags.0,.volume
    mov.w a,!vPan+1+x
    mov y,a
    mov.w a,!vPanLoopLevel+1+x
    call AddPan
    eor a,#$FF
    mov.b !zTemp+2,a
    ; a tremolo adds its part or leaves its part
.volume:
    mov.w a,!vVolume+1+x
    mov y,a
    mov.b !zTemp+3,a
    mov.w a,!vTremoloLevel+1+x
    beq .layer_volume
    asl a
    mul ya
    bcs .layer_volume
    mov a,y
    adc.b a,!zTemp+3
    bpl .with_tremolo
    bcc .with_tremolo
    mov a,#$7F
.with_tremolo:
    mov y,a
.layer_volume:
    mov.b a,!zLayerVolume
    mul ya
    cmp x,#$10
    bcs .both_sides
    mov.b a,!zVoiceBit
    and.b a,!zMutedVoices
    beq .music_voice
    mov y,#$00
    bra .both_sides
.music_voice:
    mov.w a,!vExpression+x
    mul ya
    mov.b a,!zSongVolume
    mul ya
.both_sides:
    mov.b !zTemp+3,y
    mov.b a,!zTemp+2
.next_side:
    mul ya
    mov a,y
    mov.b y,!zTemp
    mov.w !zVoiceLevels+y,a
    mov.b y,!zTemp+1
    mov.b !DSP_ADDRESS,y
    mov.b !DSP_DATA,a
    not1 !zTemp.0
    inc.b !zTemp+1
    bbs !zTemp+1.1,.pitch
    mov.b a,!zTemp+2
    eor a,#$FF
    mov.b y,!zTemp+3
    bra .next_side
.pitch:
    mov.b a,!zVoiceBit
    and.b a,!zPitchChanged
    beq WriteVoicePitch_done
    set1 !zTemp+1.1

org !AT_TurnLfo

; @routine SPC:0ADE TurnLfo
; WHAT IT DOES: Turns a vibrato or tremolo round at the end of a swing: gives the step
; for the next one, and lets a delayed one grow to its full depth.
; HOW: The step is negated. The depth's top bits give the shape: below $80 it swings up
; from the note and back, $80 to $BF down and back, $C0 up to both sides. While growth
; is left it counts down, and a quarter of the full step is added: for the first two
; shapes on the turns that leave the note, so the fourth swing has full depth; for the
; last on every turn, up to twice the step, which takes the swing from one side to the
; other. A swing to both sides without a delay has no growth, so it only goes up and
; back like the first shape, an original bug.
; WAITS: no.
; Entry: A growth left, 0 to 7; zMath the step now, zMath2 bit 7 its direction, zTemp
; the full step, zParam the depth and shape. Exit: YA the new step, zTemp + 2 the growth
; left; X kept.
TurnLfo:
    mov !zTemp+2,#$00
    cmp !zParam,#$C0
    bcs .both_sides
    cmp !zParam,#$80
    bcs .down_first
    eor !zMath,#$FF
    eor !zMath+1,#$FF
    incw !zMath
    mov y,a
    beq .as_it_is
    dec a
    mov.b !zTemp+2,a
    bbs !zMath+1.7,.as_it_is
    lsr.b !zTemp+1
    ror.b !zTemp
    lsr.b !zTemp+1
    ror.b !zTemp
    movw ya,!zTemp
    addw ya,!zMath
    ret
.down_first:
    eor !zMath,#$FF
    eor !zMath+1,#$FF
    incw !zMath
    mov y,a
    beq .as_it_is
    dec a
    mov.b !zTemp+2,a
    bbc !zMath+1.7,.as_it_is
    lsr.b !zTemp+1
    ror.b !zTemp
    lsr.b !zTemp+1
    ror.b !zTemp
    eor !zTemp,#$FF
    eor !zTemp+1,#$FF
    incw !zTemp
    movw ya,!zTemp
    addw ya,!zMath
    ret
.both_sides:
    mov y,a
    beq .turn_both
    dec a
    mov.b !zTemp+2,a
    bbc !zMath+1.7,.grow_both
    eor !zMath,#$FF
    eor !zMath+1,#$FF
    incw !zMath
.grow_both:
    lsr.b !zTemp+1
    ror.b !zTemp
    lsr.b !zTemp+1
    ror.b !zTemp
    movw ya,!zTemp
    addw ya,!zMath
    movw !zMath,ya
    bbs !zMath2.7,.as_it_is
.turn_both:
    eor !zMath,#$FF
    eor !zMath+1,#$FF
    incw !zMath
.as_it_is:
    movw ya,!zMath
    ret

org !AT_AddPan

; @routine SPC:12DE AddPan
; WHAT IT DOES: Moves a pan by a signed offset and holds it between 0 and $FF.
; HOW: A carry means past the right end when the offset is positive; none means past the
; left end when it is negative.
; WAITS: no.
; Entry: A the offset, Y the pan. Exit: A the sum; X kept.
AddPan:
    mov.b !zMath,y
    clrc
    mov y,a
    bmi .negative
    adc.b a,!zMath
    bcc .done
    mov a,#$FF
    ret
.negative:
    adc.b a,!zMath
    bcs .done
    mov a,#$00
.done:
    ret
