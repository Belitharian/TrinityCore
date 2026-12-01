--! Dalaran 5.1: zto - Jaina and Anduin Convo - CAMERA MASTER
WaitForTrigger("smooth phase complete")
--scene:SetCamera(0, 0, nil, nil)
SetCameraFollowPath( genericFOV90, 2, 5518, 5519, 2 )--Camera 1
--Wait(2)
WaitForTrigger("Jaina - Walk outside")
SetCameraFollowPath( genericFOV90, 8, cameraLoc1, cameraLoc1Target, 8 )--Camera 1

WaitForTrigger("Camera - kalecgos Cam")
scene:SetFadeRegion(300, false)
SetCameraFollowPath( genericFOV90, 0, kalecgosCam, kalecgosCamTarget, 10 ) --Kael'thas Camera
scene:ApplyScreenEffect( 967 ) -- Memory Vision

WaitForTrigger("Camera - Kelthuzad Cam") 
SetCameraFollowPath( genericFOV90, 0, kelthuzadCam1, kelthuzadCamTarget1, 0 ) --Kael'thas Camera
WaitForTrigger("kelthuzad - cross")
SetCameraFollowPath( genericFOV90, 1, kelthuzadCam2, kelthuzadCamTarget2, 5 ) --Kael'thas Camera

WaitForTrigger("Camera - Kaelthas Cam")
SetCameraFollowPath( genericFOV90, 0, kaelthasCam, kaelthasCamTarget, 10 ) --Kael'thas Camera
--scene:ApplyScreenEffect( 967 ) -- Memory Vision

WaitForTrigger("Camera - Jaina Close Up 1")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
SetCameraFollowPath( genericFOV90, 0, anduinCloseUpCam, anduinCloseUpCamTarget, 10 ) --Kael'thas Camera

WaitForTrigger("Camera - Get Along")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
--scene:ApplyScreenEffect( 970 ) -- Time of Day override
SetCameraFollowPath( genericFOV90, 0, getAlongCam, getAlongCamTarget, 20 ) --Why can't we all get along


WaitForTrigger("Camera - Wide")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
SetCameraFollowPath( genericFOV90, 0, wideCam2, wideCam2Target, 6 ) --Kael'thas Camera
WaitForTrigger("Camera - Wide2")
SetCameraFollowPath( genericFOV90, 0, wideCam, wideCamTarget, 20 ) --Kael'thas Camera

WaitForTrigger("Camera - Anduin Close Up 1")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
--scene:ClearScreenEffect( 970 ) -- Time of Day override
SetCameraFollowPath( genericFOV90, 0, jainaCloseUpCam, jainaCloseUpCamTarget, 20 ) --Kael'thas Camera


WaitForTrigger("wrap up")
scene:SetFadeRegion(0, false)
scene:SetCamera(0, 5, nil, nil)