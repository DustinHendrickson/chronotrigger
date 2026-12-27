# The field, lot B: the objects

`object_rows`, `sprite_list`, `object_move`, `object_ahead`, `object_heading`, `object_poses_run`, `object_shown`, `object_poses`, `party_follow`, `party_pictures`,
`event_object_animation`, `event_party_formation`, `event_player_control`. `object_sprite_place` has no file: what is left of it is a few lines of sprite_list.c.

## No native form

- `C0:B262` SpriteFirstFourHide: the list has no sprites that belong to nobody
- `C0:A942` ObjectPaletteLetGo: nothing calls it
- `C0:AF30` ObjectStepAlongOneAxis: nothing calls it

## Merged

- `C0:B309` SpriteListAddObject, `C0:B701` ObjectSpritesUpdate, `C0:B788` ObjectMoveSprites4, `C0:B8CA` ObjectShowPose4, `C0:BA65` ObjectMoveSprites8, `C0:BCDC` ObjectShowPose8,
  `C0:BFF2` ObjectMoveSprites12, `C0:C2BF` ObjectShowPose12, `C0:C73A` ObjectMoveSprites24, `C0:C6E7` ObjectPlaceFourAcross: in add_object (sprite_list.c). A sprite's place is the object's
  and its distance from it, so none has to be hidden at an edge
- `C0:AAFD` ObjectMoveMember, `C0:AAC7` ObjectMoveInArc: in ObjectMove
- `C0:5BFA` ObjectAheadUp, `C0:5C20` ObjectAheadDown, `C0:5C47` ObjectAheadLeft, `C0:5C6D` ObjectAheadRight, `C0:5C43` ObjectNotAhead: in is_ahead (object_ahead.c)
- `C0:AE97` ObjectStepSecondTry: in ObjectStepOnGround
- `C0:A88D` ObjectShownCheck, `C0:B127` ObjectTakeInAtStart: both are shown_check (object_shown.c), with the margin above the view as the difference; `C0:A947` ObjectFixedShownCheck: is bare_check there
- `C0:CBDC` ObjectPoseMake4, `C0:CEF5` ObjectPoseMake8, `C0:D28A` ObjectPoseMake8First, `C0:D30D` ObjectPoseMake8Second, `C0:D4F7` ObjectPoseMake12, `C0:E12A` ObjectPoseMake24: in ObjectPoseMake,
  for every size at once
- `C0:CDC8` ObjectPoseRestore4, `C0:D124` ObjectPoseRestore8, `C0:DD28` ObjectPoseRestore12: in make (object_poses.c)
- `C0:9E84` PartyLeaderPicture, `C0:9F6F` PartyFollowerWaitPicture: are leader_picture and wait_picture (party_follow.c); `C0:9ED1` PartySecondPicture, `C0:9F20` PartyThirdPicture: in walk_recorded there
- `C0:A26B` PartySecondStep, `C0:A2CE` PartyThirdStep: are PartyFollowerStep
- `C0:9FF2` PartyMoveNone, `C0:A1D2` PartyPictureChoosing, `C0:A1E9` PartyPictureStand: are picture_stand (party_pictures.c); `C0:A171` PartyPictureWalk, `C0:A18C` PartyPictureRun: are picture_walk and picture_run
- `C0:A079` to `C0:A15C`, the sixteen of PartyWalkLeft to PartyRunUpRight: in PartyMoveBySpeeds
- `C0:2E74` EventSetAnimationMode, `C0:2E6D` EventSetLoopedAnimation: are animate (event_object_animation.c)
- `C0:3154` EventTouchObject, `C0:31B1` EventPushObject: are touch and push (event_player_control.c); `C0:5B8D` ObjectIsOneTouched: in EventControl

## Rules worth knowing

- A row of the drawing order is four lines of the screen (`screen_y >> 2`).
- When a place begins, whoever is on the screen gets their place, their row, their colours and their whole pose before its first picture is shown (ObjectsShowAtStart). The margin above the
  view does not count there for `on_screen`, as in the original; the picture itself goes by `in_picture`.
- Somebody who is only `in_picture` has the colours of their figure and no palette number. An animation that a script waits for does not get done until they are `on_screen`.
- The priorities of the upper and the lower part count in the frame they are set in, not from the next pose on.
- ObjectPosesRun makes the sprites anew when a script has given an object another figure.
