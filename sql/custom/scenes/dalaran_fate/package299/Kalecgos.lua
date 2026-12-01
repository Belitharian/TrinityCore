--! Dalaran 5.1: zto - Jaina and Anduin Convo - Kalecgos
WaitForTrigger("scene start")

WaitForTrigger("Jaina - stroll")
PlayLoopingSplitBodyAnim(kalec, Animations.EmoteTalk )
kalec:FollowPathAtSpeed(4835, 2, true) --Walking in the courtyard
kalec:WaitMovementComplete() 