; track_levels.asm: the sequence commands for a track's volume and pan.

org !AT_SetExpression

; @routine SPC:1757 SetExpression
; WHAT IT DOES: Sequence command $FD: sets a music track's second volume, for swells
; inside the volume it has.
; HOW: Doubled into vExpression, which every volume of the track is scaled by; starting
; a song makes it full. Effects have none: WriteVoice does not look at theirs.
; WAITS: no.
; Entry: X the track, A the volume, 0 to $7F. Exit: X kept.
SetExpression:
    asl a
    mov.w !vExpression+x,a
    or !zVolumeChanged,!zVoiceBit
    ret

; @routine SPC:175F SetTrackVolume
; WHAT IT DOES: Sequence command $C4: sets a track's volume.
; HOW: Seven bits; a fade under way ends and the voice is marked.
; WAITS: no.
; Entry: X the track, A the volume. Exit: X kept.
SetTrackVolume:
    and a,#$7F
    mov.w !vVolume+1+x,a
    mov a,#$00
    mov.w !vVolume+x,a
    or !zVolumeChanged,!zVoiceBit
.no_fade:
    mov.w !vVolumeFadeTime+x,a
    ret

; @routine SPC:1770 FadeTrackVolume
; WHAT IT DOES: Sequence command $C5: fades a track's volume to a new one.
; HOW: The step comes from FadeStep. 0 ticks sets the volume; a fade to where it is
; already is dropped.
; WAITS: no.
; Entry: X the track, also in zTrack; A the ticks. Exit: X kept.
FadeTrackVolume:
    mov.w !vVolumeFadeTime+x,a
    mov.b !zParam1,a
    call ReadTrackByte
    and a,#$7F
    mov.b y,!zParam1
    beq SetTrackVolume
    setc
    sbc.w a,!vVolume+1+x
    beq SetTrackVolume_no_fade
    call FadeStep
    mov.b x,!zTrack
    mov.w !vVolumeStep+x,a
    mov a,y
    mov.w !vVolumeStep+1+x,a
    ret

org !AT_SetTrackPan

; @routine SPC:17BA SetTrackPan
; WHAT IT DOES: Sequence command $C6: sets where a track stands between left and right.
; HOW: The byte doubled, so $40 is the middle; a fade under way ends and the voice is
; marked. An effect keeps the pan it was started with.
; WAITS: no.
; Entry: X the track, A the pan, 0 left to $7F right. Exit: X kept.
SetTrackPan:
    cmp x,#$10
    bcs .done
    asl a
    mov.w !vPan+1+x,a
    mov a,#$00
    mov.w !vPan+x,a
    or !zVolumeChanged,!zVoiceBit
.no_fade:
    mov.w !vPanFadeTime+x,a
.done:
    ret

; @routine SPC:17CE FadeTrackPan
; WHAT IT DOES: Sequence command $C7: moves a track to another place between left and
; right.
; HOW: As FadeTrackVolume. An effect's track reads its two bytes and stays where it is.
; WAITS: no.
; Entry: X the track, also in zTrack; A the ticks. Exit: X kept.
FadeTrackPan:
    mov.w !vPanFadeTime+x,a
    mov.b !zParam1,a
    call ReadTrackByte
    cmp x,#$10
    bcs .done
    mov.b y,!zParam1
    beq SetTrackPan
    asl a
    setc
    sbc.w a,!vPan+1+x
    beq SetTrackPan_no_fade
    call FadeStep
    mov.b x,!zTrack
    mov.w !vPanStep+x,a
    mov a,y
    mov.w !vPanStep+1+x,a
.done:
    ret
