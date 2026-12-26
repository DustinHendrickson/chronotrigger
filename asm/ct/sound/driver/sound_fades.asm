; sound_fades.asm: the volumes, and the tempo and pitch ratios the S-CPU sets,
; at once or as a fade.
;
; Each is a word in 1/256 with a step and a time. The two bytes of a command
; are the time and the target; time 0 sets the target at once. There are three
; volumes, one for each layer of voices: music, upper effects, lower effects.

org !AT_SetAllVolumes

; @routine SPC:0E11 SetAllVolumes
; WHAT IT DOES: Command $80: sets or fades the volume of the music and of both pairs of
; effect voices together.
; HOW: The three commands that follow, one after the other.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
SetAllVolumes:
    call SetMusicVolume
    call SetUpperVolume
    jmp SetLowerVolume

; @routine SPC:0E1A SetMusicVolume
; WHAT IT DOES: Command $81: sets or fades the volume of the music.
; HOW: Marks the voices and goes to SetLayerVolume. The mark leaves voice 7 out, an
; original slip: a volume set at once reaches that voice only with its next change.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
SetMusicVolume:
    or !zVolumeChanged,#$7F
    mov x,#$00
    jmp SetLayerVolume

; @routine SPC:0E22 SetUpperVolume
; WHAT IT DOES: Command $82: sets or fades the volume of the upper pair of effect
; voices, 6 and 7.
; HOW: Marks them and goes to SetLayerVolume.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
SetUpperVolume:
    or !zVolumeChanged,#$C0
    mov x,#$02
    jmp SetLayerVolume

; @routine SPC:0E2A SetLowerVolume
; WHAT IT DOES: Command $83: sets or fades the volume of the lower pair of effect
; voices, 4 and 5.
; HOW: Marks them and falls into SetLayerVolume.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the volume. Exit: nothing kept.
SetLowerVolume:
    or !zVolumeChanged,#$30
    mov x,#$04

; @routine SPC:0E2F SetLayerVolume
; WHAT IT DOES: Sets one of the three volumes, or starts its fade.
; HOW: With time 0, or when the volume is there already, at once; else FadeStep gives
; the step. StepSoundFades does the rest.
; WAITS: no.
; Entry: X 0 the music, 2 the upper effects, 4 the lower; zParam1 the time, zParam2 the
; volume. Exit: nothing kept.
SetLayerVolume:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.w !vLayerFadeTime+x,a
    bne .fade
    mov.w !vLayerVolume+x,a
    mov.w !vLayerVolumeStep+x,a
    mov.w !vLayerVolumeStep+1+x,a
    mov a,y
    mov.w !vLayerVolume+1+x,a
    ret
.fade:
    mov a,y
    setc
    sbc.w a,!vLayerVolume+1+x
    beq .set
    push x
    call FadeStep
    pop x
    mov.w !vLayerVolumeStep+x,a
    mov a,y
    mov.w !vLayerVolumeStep+1+x,a
    mov a,#$00
    mov.w !vLayerVolume+x,a
    ret

; @routine SPC:0E5F FadeStep
; WHAT IT DOES: Works out what a fade has to add each tick to cover its way in its time.
; Every fade of the driver uses it.
; HOW: The distance divided by zParam1, eight bits before and eight behind the point,
; negated for a way down.
; WAITS: no.
; Entry: A the distance as a subtraction leaves it, C set when the way is up; zParam1
; the time, not 0. Exit: YA the step, also in zMath.
FadeStep:
    push p
    bcs .up
    eor a,#$FF
    inc a
.up:
    mov.b x,!zParam1
    mov y,#$00
    div ya,x
    mov.b !zMath+1,a
    mov a,#$00
    div ya,x
    mov.b !zMath,a
    pop p
    bcs .done
    eor !zMath,#$FF
    eor !zMath+1,#$FF
    incw !zMath
.done:
    movw ya,!zMath
    ret

; @routine SPC:0E7F SetTempoAndPitchScale
; WHAT IT DOES: Command $85: speeds the music up or slows it down with its pitch, as a
; record player would.
; HOW: SetPitchScale, then falls into SetTempoScale.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
SetTempoAndPitchScale:
    call SetPitchScale

; @routine SPC:0E82 SetTempoScale
; WHAT IT DOES: Command $86: speeds the music up or slows it down, at once or bit by
; bit.
; HOW: As SetLayerVolume, but the way is measured with the top bit turned round, from
; $80 (half) through 0 (as written) to $7F (nearly double).
; WAITS: no.
; Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
SetTempoScale:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zTempoScaleFadeTime,a
    bne .fade
    mov.b !zTempoScale+1,y
    mov.b !zTempoScale,a
    mov.b !zTempoScaleStep+1,a
    mov.b !zTempoScaleStep,a
    ret
.fade:
    mov !zParam,!zTempoScale+1
    eor !zParam,#$80
    mov a,y
    eor a,#$80
    setc
    sbc.b a,!zParam
    beq .set
    call FadeStep
    movw !zTempoScaleStep,ya
    mov !zTempoScale,#$00
    ret

; @routine SPC:0EAA SetPitchScale
; WHAT IT DOES: Command $87: raises or lowers the pitch of all the music, at once or bit
; by bit.
; HOW: As SetTempoScale; every pitch is worked out again.
; WAITS: no.
; Entry: zParam1 the time, zParam2 the ratio. Exit: nothing kept.
SetPitchScale:
    mov.b y,!zParam2
    mov.b a,!zParam1
.set:
    mov.b !zPitchScaleFadeTime,a
    bne .fade
    mov.b !zPitchScale+1,y
    mov.b !zPitchScale,a
    mov.b !zPitchScaleStep+1,a
    mov.b !zPitchScaleStep,a
    bra .done
.fade:
    mov !zParam,!zPitchScale+1
    eor !zParam,#$80
    mov a,y
    eor a,#$80
    setc
    sbc.b a,!zParam
    beq .set
    call FadeStep
    movw !zPitchScaleStep,ya
    mov !zPitchScale,#$00
.done:
    mov !zPitchChanged,#$FF
    ret

; @routine SPC:0ED6 SetEffectPitch
; WHAT IT DOES: Command $89: raises the pitch of the effect on the upper pair of voices,
; for a sound that follows something in the game.
; HOW: A ratio that WriteVoicePitch uses, 0 for as written, $80 for double. The voices
; are marked when it is another one than before.
; WAITS: no.
; Entry: zParam1 the ratio. Exit: nothing kept.
SetEffectPitch:
    mov.b a,!zParam1
    cmp.b a,!zEffectPitchScale
    mov.b !zEffectPitchScale,a
    beq .done
    mov a,#$C0
    and.b a,!zEffectVoices
    tset !zPitchChanged,a
.done:
    ret

org !AT_StepSoundFades

; @routine SPC:1492 StepSoundFades
; WHAT IT DOES: One step of every fade the S-CPU has started.
; HOW: Each with time left adds its step, and marks its voices when the high byte
; changes. A layer whose fade has ended at 0 is stopped: the music by StopMusic, but so
; that a song kept aside stays kept, the effects by StopUpperEffects and
; StopLowerEffects. The tempo ratio needs no mark.
; WAITS: no.
; Entry: nothing. Exit: nothing kept.
StepSoundFades:
    mov.w a,!vLayerFadeTime
    beq .upper_effects
    dec a
    mov.w !vLayerFadeTime,a
    mov x,a
    mov.w a,!vLayerVolume
    clrc
    adc.w a,!vLayerVolumeStep
    mov.w !vLayerVolume,a
    mov.w a,!vLayerVolume+1
    adc.w a,!vLayerVolumeStep+1
    cmp.w a,!vLayerVolume+1
    mov.w !vLayerVolume+1,a
    beq .music_silent
    or !zVolumeChanged,!zMusicVoices
    ; the music has faded to silence: it stops
.music_silent:
    mov y,a
    bne .upper_effects
    mov a,x
    bne .upper_effects
    movw ya,!zSavedSong
    push a
    push y
    call StopMusic
    pop y
    pop a
    movw !zSavedSong,ya
.upper_effects:
    mov.w a,!vLayerFadeTime+2
    beq .lower_effects
    dec a
    mov.w !vLayerFadeTime+2,a
    mov x,a
    mov.w a,!vLayerVolume+2
    clrc
    adc.w a,!vLayerVolumeStep+2
    mov.w !vLayerVolume+2,a
    mov.w a,!vLayerVolume+3
    adc.w a,!vLayerVolumeStep+3
    cmp.w a,!vLayerVolume+3
    mov.w !vLayerVolume+3,a
    beq .upper_silent
    or !zVolumeChanged,#$C0
.upper_silent:
    mov y,a
    bne .lower_effects
    mov a,x
    bne .lower_effects
    call StopUpperEffects
.lower_effects:
    mov.w a,!vLayerFadeTime+4
    beq .tempo_scale
    dec a
    mov.w !vLayerFadeTime+4,a
    mov x,a
    mov.w a,!vLayerVolume+4
    clrc
    adc.w a,!vLayerVolumeStep+4
    mov.w !vLayerVolume+4,a
    mov.w a,!vLayerVolume+5
    adc.w a,!vLayerVolumeStep+5
    cmp.w a,!vLayerVolume+5
    mov.w !vLayerVolume+5,a
    beq .lower_silent
    or !zVolumeChanged,#$30
.lower_silent:
    mov y,a
    bne .tempo_scale
    mov a,x
    bne .tempo_scale
    call StopLowerEffects
.tempo_scale:
    mov.b a,!zTempoScaleFadeTime
    beq .pitch_scale
    dec.b !zTempoScaleFadeTime
    movw ya,!zTempoScaleStep
    addw ya,!zTempoScale
    movw !zTempoScale,ya
.pitch_scale:
    mov.b a,!zPitchScaleFadeTime
    beq .done
    dec.b !zPitchScaleFadeTime
    movw ya,!zPitchScaleStep
    addw ya,!zPitchScale
    cmp.b y,!zPitchScale+1
    movw !zPitchScale,ya
    beq .done
    or !zPitchChanged,!zMusicVoices
.done:
    ret
