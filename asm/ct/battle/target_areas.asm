; The areas on the ground that an action strikes: the figures handed to the display's search for each shape.

; @routine C1:C731 BattleAreaNothing
; WHAT IT DOES: Nothing. Nothing is known to reach it.
; HOW: Returns.
; WAITS: no.
; Entry: nothing. Exit: nothing.
    %at($C1C731, $C1C731)
BattleAreaNothing:
    rts

; @routine C1:C732 BattleSetAreaFigures
; WHAT IT DOES: Sets the five figures the display's search needs for an area.
; HOW: A table of seven routines, one for each way to set them.
; WAITS: no.
; Entry: x twice the way's number. Exit: the figures.
    %at($C1C732, $C1C732)
BattleSetAreaFigures:
    jsr.w (BattleAreaFigures,x)
    rts

; @routine C1:C736 BattleSearchByDistance
; WHAT IT DOES: Lets the display look for a fighter by distance, in place of an area.
; HOW: The display's service 5, with the shape's number as what to look for.
; WAITS: no.
; Entry: A's high byte goes on to the service. Exit: nothing.
    %at($C1C736, $C1C736)
BattleSearchByDistance:
    lda.b area_shape_or_attack
    sta.w distance_question
    lda.b #$05
    jsr.w BattleGfxServiceEntry
    rts

; @routine C1:C741 BattleSearchArea
; WHAT IT DOES: Lets the display list the fighters who stand in an area.
; HOW: The display's service 7, with the area's shape.
; WAITS: no.
; Entry: A's high byte goes on to the service. Exit: the carry as the service left it.
    %at($C1C741, $C1C741)
BattleSearchArea:
    lda.b area_shape_or_attack
    sta.w search_area_shape
    lda.b #$07
    jsr.w BattleGfxServiceEntry
    rts

; @routine C1:C74C BattleNoteAreaFighters
; WHAT IT DOES: Notes who acts, with whom, and at whom, for the areas to be set from.
; HOW: The three who take part are looked up only for a member's tech; the two partners go into the order for
; the display as well.
; WAITS: no.
; Entry: the actor, the action and the target; A's high byte goes on. Exit: the scratch places.
    %at($C1C74C, $C1C74C)
BattleNoteAreaFighters:
    lda.w turn_actor
    cmp.b #$03
    bcs .L3
    lda.w turn_action
    jsr.w BattleTechCharacters
    lda.w tech_characters
    tax
    lda.w member_place_of,x
    sta.b battle_work_first
    lda.w tech_characters+1
    cmp.b #$FF
    beq .L1
    tax
    lda.w member_place_of,x
.L1:
    sta.b battle_work_fighter
    sta.w action_partners
    lda.w tech_characters+2
    cmp.b #$FF
    beq .L2
    tax
    lda.w member_place_of,x
.L2:
    sta.b battle_work_record
    sta.w action_partners+1
.L3:
    lda.w chosen_target
    sta.b battle_work_item
    lda.w turn_actor
    sta.b battle_work_fourth
    rts

; @routine C1:C78D BattleAreaActorToTarget
; WHAT IT DOES: Area from the actor to the target, with the size and the extra mark.
; HOW: Side, first of those who take part, target, size, mark.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C78D, $C1C78D)
BattleAreaActorToTarget:
    lda.b battle_work_third
    sta.w search_area_figures
    lda.b battle_work_first
    sta.w search_area_figures+1
    lda.b battle_work_item
    sta.w search_area_figures+2
    lda.b battle_work_second
    sta.w search_area_figures+3
    lda.b battle_work_table
    sta.w search_area_figures+4
    rts

; @routine C1:C7A7 BattleAreaAroundTarget
; WHAT IT DOES: Area around the target.
; HOW: Side, target, 0, size, 0.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C7A7, $C1C7A7)
BattleAreaAroundTarget:
    lda.b battle_work_third
    sta.w search_area_figures
    lda.b battle_work_item
    sta.w search_area_figures+1
    stz.w search_area_figures+2
    lda.b battle_work_second
    sta.w search_area_figures+3
    stz.w search_area_figures+4
    rts

; @routine C1:C7BD BattleAreaBySizeOnly
; WHAT IT DOES: Area that belongs to no fighter.
; HOW: Side, size, and 0 three times.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C7BD, $C1C7BD)
BattleAreaBySizeOnly:
    lda.b battle_work_third
    sta.w search_area_figures
    lda.b battle_work_second
    sta.w search_area_figures+1
    stz.w search_area_figures+2
    stz.w search_area_figures+3
    stz.w search_area_figures+4
    rts

; @routine C1:C7D1 BattleAreaBetweenPartners
; WHAT IT DOES: Area spanned by the first who takes part, the target and the second who takes part.
; HOW: The three fighters and 0 twice; the side is not given.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C7D1, $C1C7D1)
BattleAreaBetweenPartners:
    lda.b battle_work_first
    sta.w search_area_figures
    lda.b battle_work_item
    sta.w search_area_figures+1
    lda.b battle_work_fighter
    sta.w search_area_figures+2
    stz.w search_area_figures+3
    stz.w search_area_figures+4
    rts

; @routine C1:C7E7 BattleAreaAroundPartner
; WHAT IT DOES: Area around the second who takes part.
; HOW: Side, that fighter, 0, size, 0.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C7E7, $C1C7E7)
BattleAreaAroundPartner:
    lda.b battle_work_third
    sta.w search_area_figures
    lda.b battle_work_fighter
    sta.w search_area_figures+1
    stz.w search_area_figures+2
    lda.b battle_work_second
    sta.w search_area_figures+3
    stz.w search_area_figures+4
    rts

; @routine C1:C7FD BattleAreaAroundActor
; WHAT IT DOES: Area around the one who acts.
; HOW: Side, the actor, 0, size, 0.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C7FD, $C1C7FD)
BattleAreaAroundActor:
    lda.b battle_work_third
    sta.w search_area_figures
    lda.b battle_work_fourth
    sta.w search_area_figures+1
    stz.w search_area_figures+2
    lda.b battle_work_second
    sta.w search_area_figures+3
    stz.w search_area_figures+4
    rts

; @routine C1:C813 BattleAreaActorNumberToTarget
; WHAT IT DOES: Area from the one who acts to the target, with the size and the extra mark.
; HOW: Side, the actor, target, size, mark.
; WAITS: no.
; Entry: the scratch places. Exit: the figures.
    %at($C1C813, $C1C813)
BattleAreaActorNumberToTarget:
    lda.b battle_work_third
    sta.w search_area_figures
    lda.b battle_work_fourth
    sta.w search_area_figures+1
    lda.b battle_work_item
    sta.w search_area_figures+2
    lda.b battle_work_second
    sta.w search_area_figures+3
    lda.b battle_work_table
    sta.w search_area_figures+4
    rts

; The jump table of BattleSetAreaFigures.
    %at($C1C95C, $C1C95C)
BattleAreaFigures:
    dw lo16(BattleAreaActorToTarget)
    dw lo16(BattleAreaAroundTarget)
    dw lo16(BattleAreaBySizeOnly)
    dw lo16(BattleAreaBetweenPartners)
    dw lo16(BattleAreaAroundPartner)
    dw lo16(BattleAreaAroundActor)
    dw lo16(BattleAreaActorNumberToTarget)
