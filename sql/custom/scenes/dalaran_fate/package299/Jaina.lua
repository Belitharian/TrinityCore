--! Dalaran 5.1: zto - Jaina and Anduin Convo - Jaina
WaitForTrigger("scene start")

WaitForTrigger("Jaina - Walk outside")
jaina:FollowPathAtSpeed(jainaPath1, 2, true) --Cross to balcony
jaina:WaitMovementComplete()

WaitForTrigger("Jaina - face Anduin")
jaina:SetFacing(2.14) 

WaitForTrigger("Camera - kalecgos Cam")
RunToLocation(jaina, 10, 5849.502441, 830.218750, 846.338440, 2, true)