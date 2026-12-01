--! Dalaran 5.1: zto - Jaina and Anduin Convo - Anduin
WaitForTrigger("scene start")


WaitForTrigger("Anduin - Walk outside")
anduin:FollowPathAtSpeed(anduinPath1, 2, true) --Cross to balcony
anduin:WaitMovementComplete() 

WaitForTrigger("Camera - kalecgos Cam")
RunToLocation(anduin, 10, 5850.834961, 830.232666, 846.338562, 175, true)