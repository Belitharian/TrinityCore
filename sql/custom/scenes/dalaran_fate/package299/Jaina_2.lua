--! Dalaran 5.1: zto - Jaina and Anduin Convo - Jaina 2
WaitForTrigger("scene start")

WaitForTrigger("Jaina - stroll")
jaina2:FollowPathAtSpeed(4834, 2, true) --Walking in the courtyard
jaina2:WaitMovementComplete() 