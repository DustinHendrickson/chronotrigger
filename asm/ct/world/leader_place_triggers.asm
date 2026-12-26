; What happens when the leader has stepped on a marked tile of the world map: the place's name
; comes up, a sound or a script of the world starts, or both.

; @routine C2:3349 WorldPlaceTriggersRun
; WHAT IT DOES: Acts on what was found under the leader: an exit into a place, an event, a third
; kind of mark, or several of them at once.
; HOW: Each of the three finds is a 16-bit entry number that is negative when there is none. The
; three signs make a number from 0 to 7, which is kept and picks the handler.
; WAITS: no.
; Entry: the finds in work RAM. Exit: nothing.
    %at($C23349, $C23349)
WorldPlaceTriggersRun:
    sep #$20
    stz.w world_place_name
    stz.b world_argument_1
    lda.w world_exit_found+1
    bmi .L1
    lda.b world_argument_1
    ora.b #$01
    sta.b world_argument_1
.L1:
    lda.w world_mark_found+1
    bmi .L2
    lda.b world_argument_1
    ora.b #$02
    sta.b world_argument_1
.L2:
    lda.w world_event_found+1
    bmi .L3
    lda.b world_argument_1
    ora.b #$04
    sta.b world_argument_1
.L3:
    lda.b world_argument_1
    sta.w world_found_signs
    tdc
    lda.b world_argument_1
    asl a
    tax
    jmp.w (WorldPlaceTrigger,x)

; @routine C2:338E WorldPlaceTriggerNone
; WHAT IT DOES: Nothing: there is no mark under the leader.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C2338E, $C2338E)
WorldPlaceTriggerNone:
    rts

; @routine C2:338F WorldPlaceTriggerExit
; WHAT IT DOES: The leader stands at an exit: the place's name is put up.
; HOW: The running object goes to its waiting state, and the exit's name number becomes the one to
; show.
; WAITS: no.
; Entry: the slot of the running object. Exit: nothing.
    %at($C2338F, $C2338F)
WorldPlaceTriggerExit:
    ldx.b world_current_object
    lda.b #$01
    sta.w world_object_state,x
    jsr.w WorldReadExitName
    rts

; @routine C2:339A WorldPlaceTriggerMark
; WHAT IT DOES: The leader stands on a mark of the third kind: its number is taken down and the
; world map's main loop leaves for the state that shuts the world down for good.
; HOW: The running object goes to its waiting state, the mark's number is read from its record, and
; the main loop's state is set.
; WAITS: no.
; Entry: the slot of the running object. Exit: nothing.
    %at($C2339A, $C2339A)
WorldPlaceTriggerMark:
    ldx.b world_current_object
    lda.b #$01
    sta.w world_object_state,x
    jsr.w WorldReadThirdRecord
    lda.b #$04
    sta.w world_main_state
    rts

; @routine C2:33AA WorldPlaceTriggerEvent
; WHAT IT DOES: The leader stands on an event: its script starts and leads the party from here.
; HOW: The event's script address is looked up and started as an object. The three orders the script
; can give the walkers are emptied, the event's mark is taken off so that it runs only once, and the
; party is switched to following orders.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: nothing.
    %at($C233AA, $C233AA)
WorldPlaceTriggerEvent:
    jsr.w WorldReadEventScript
    lda.b #$7F
    ldx.w world_event_script
    jsr.w WorldStartScript
    ldx.w #$0000
    stx.w world_walker_scripts
    stx.w world_walker_scripts+2
    stx.w world_walker_scripts+4
    ldx.w world_event_found
    lda.l world_events,x
    and.b #$7F
    sta.l world_events,x
    lda.b #$01
    sta.w world_guidance
    rts

; @routine C2:33D4 WorldPlaceTriggerExitAndEvent
; WHAT IT DOES: The leader stands on an exit that has an event too: the place's name comes up and
; the event's script starts.
; HOW: Like an event alone, with the name first; the flag that would give the party back to the
; player is cleared as well.
; WAITS: no.
; Entry: a: only its high byte means anything, 0. Exit: nothing.
    %at($C233D4, $C233D4)
WorldPlaceTriggerExitAndEvent:
    jsr.w WorldReadExitName
    jsr.w WorldReadEventScript
    lda.b #$7F
    ldx.w world_event_script
    jsr.w WorldStartScript
    ldx.w #$0000
    stx.w world_walker_scripts
    stx.w world_walker_scripts+2
    stx.w world_walker_scripts+4
    ldx.w world_event_found
    lda.l world_events,x
    and.b #$7F
    sta.l world_events,x
    lda.b #$01
    sta.w world_guidance
    stz.w world_event_over
    rts

; The jump table of WorldPlaceTriggersRun.
    %at($C2337E, $C2337E)
WorldPlaceTrigger:
    dw lo16(WorldPlaceTriggerNone)
    dw lo16(WorldPlaceTriggerExit)
    dw lo16(WorldPlaceTriggerMark)
    dw lo16(WorldPlaceTriggerExit)
    dw lo16(WorldPlaceTriggerEvent)
    dw lo16(WorldPlaceTriggerExitAndEvent)
    dw lo16(WorldPlaceTriggerEvent)
    dw lo16(WorldPlaceTriggerExitAndEvent)
