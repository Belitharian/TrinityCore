-- CAMERA MASTER : copie de « Dalaran 5.1: zto - Jaina and Anduin Convo -
-- CAMERA MASTER ». Changements :
--   - le plan d intro (chemins 5518 / 5519) passe par les variables de
--     l Init, decalees sur la map 5003 ;
--   - Kel Thuzad -> Kael thas : 250 m d un coup faisaient recharger le decor
--     (ecran de chargement). Fondu au noir sur la fin de la replique de Kel
--     Thuzad, la camera voyage dans le noir (transition de 1 s au lieu d une
--     coupe) sans attendre la replique de Kael thas, puis retour a l image.
FADE_EFFECT = 827       -- fondu au noir
FADE_TIME   = 1         -- duree du fondu
LOAD_HOLD   = 0.3       -- noir tenu apres le trajet, le temps que le decor charge
WaitForTrigger("smooth phase complete")
SetCameraFollowPath( genericFOV90, 2, introCam, introCamTarget, 2 )--Camera 1
WaitForTrigger("Jaina - Walk outside")
SetCameraFollowPath( genericFOV90, 8, cameraLoc1, cameraLoc1Target, 8 )--Camera 1

WaitForTrigger("Camera - kalecgos Cam")
scene:SetFadeRegion(300, false)
SetCameraFollowPath( genericFOV90, 0, kalecgosCam, kalecgosCamTarget, 10 )
scene:ApplyScreenEffect( 967 ) -- Memory Vision

WaitForTrigger("Camera - Kelthuzad Cam")
SetCameraFollowPath( genericFOV90, 0, kelthuzadCam1, kelthuzadCamTarget1, 0 )
WaitForTrigger("kelthuzad - cross")
SetCameraFollowPath( genericFOV90, 1, kelthuzadCam2, kelthuzadCamTarget2, 5 )

WaitForTrigger("Camera - Kaelthas Fade")
scene:ApplyScreenEffect(FADE_EFFECT)
Wait(FADE_TIME)         -- ecran noir
SetCameraFollowPath( genericFOV90, FADE_TIME, kaelthasCam, kaelthasCamTarget, 10 )
Wait(FADE_TIME + LOAD_HOLD)
scene:ClearScreenEffect(FADE_EFFECT)

WaitForTrigger("Camera - Jaina Close Up 1")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
SetCameraFollowPath( genericFOV90, 0, anduinCloseUpCam, anduinCloseUpCamTarget, 10 )

WaitForTrigger("Camera - Get Along")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
SetCameraFollowPath( genericFOV90, 0, getAlongCam, getAlongCamTarget, 20 ) --Why can't we all get along

WaitForTrigger("Camera - Wide")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
SetCameraFollowPath( genericFOV90, 0, wideCam2, wideCam2Target, 6 )
WaitForTrigger("Camera - Wide2")
SetCameraFollowPath( genericFOV90, 0, wideCam, wideCamTarget, 20 )

WaitForTrigger("Camera - Anduin Close Up 1")
scene:ClearScreenEffect( 967 ) -- Clear Memory Vision
SetCameraFollowPath( genericFOV90, 0, jainaCloseUpCam, jainaCloseUpCamTarget, 20 )

WaitForTrigger("wrap up")
scene:SetFadeRegion(0, false)
scene:SetCamera(0, 5, nil, nil)
