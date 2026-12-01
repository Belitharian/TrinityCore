-- Init : copie de « Dalaran 5.1: zto - Jaina and Anduin Convo - Init ».
-- Changements Emerald :
--   - coordonnees XYZ(...) et chemins PATH(...) de la map d origine, decales
--     sur la map 5003 par build_dalaran_fate.py ;
--   - apparences de la base (SpawnAs...) : Jaina, Kael thas (500026),
--     Kel Thuzad (500031), assistants de Kael thas (nobles, 500028) ;
--     Kael thas garde l echelle de la base (0.5 dans l original) ;
--   - Aethas parmi les Saccage-Soleil ;
--   - plan large : chemins 4959 / 4962 (4963 incomplet dans le client) ;
--   - Jaina et Anduin aux positions exactes de leurs spawns, sans smooth
--     phase (elle imposait le modele du client) : le serveur masque les
--     vrais PNJ pendant la scene ;
--   - Kel Thuzad et Kael thas : lieux echanges, PNJ et plans aux points
--     releves en jeu (CUSTOMPATH) ; deux nobles a genoux au lieu des assistants ;
--   - souvenir de Kalecgos : nouveau plan (CUSTOMPATH), plus de fontaine ;
--   - Jaina et Anduin restent a leur place, se regardent de la tete et du
--     buste, et parlent en TalkSubdued seulement ; dans le souvenir, Jaina
--     reste a son point et Kalecgos fait lentement les cent pas en parlant.
--   - « ...Jaina ! » d Anduin dit apres « Chaque jour, je me demande... ».

--Animation Inits--
rpEmotes = {
	Animations.EmoteLaugh;
	Animations.EmoteTalk;
	Animations.EmoteTalkQuestion;
	Animations.EmoteUseStanding;
	}
TALK_SUBDUED = 1492     -- TalkSubdued : seule animation de parole
HEAD_OFFSET = Vector:New(0, 0, 0)

-- Souvenir de Kalecgos (coordonnees de la map 5003, relevees en jeu)
KALEC_POINT_1 = { -806.257202, 4472.540039, 735.012817, 95.17 }
KALEC_POINT_2 = { -806.910156, 4478.927734, 735.012817, 275.37 }
KALEC_WALK_SPEED = 1.2  -- Kalecgos fait les cent pas, lentement
JAINA_MEMORY_POINT = { -810.894592, 4475.614258, 735.012817, 353.15 }

-- Souvenir de Kel Thuzad (releve en jeu) : x, y, z, orientation en degres
KELTHUZAD_POINT = { -713.324829, 4334.388184, 737.773743, 113.23 }
GHOUL_POINT = { -710.643555, 4337.899414, 737.773987, 196.17 }
GHOUL_WALK_START = { -726.555237, 4353.863281, 737.691772, 309.19 }

-- Souvenir de Kael thas (releve en jeu)
KAELTHAS_POINT = { -902.635925, 4548.995605, 744.439880, 51.11 }
NOBLE_POINTS = {
	{ -905.328796, 4553.969238, 744.513428, 301.58 },
	{ -897.738342, 4547.196777, 744.513428, 91.25 },
}

--Creature Inits--
anduinCreatureID = 68106
jainaCreatureID = 68108
jainaMemoryCreatureID = 500029
kaelthasCreatureID = 500026
kaelthasAssistantCreatureID = 500028
kalecgosCreatureID = 35867
sunreaverCreatureID = 68052
aethasCreatureID = 68086
silverCreatureID = 36774
kelthuzadCreatureID = 500031
undeadCreatureID = 3

genericFOV90 = 368
cameraLoc1 = PATH(4796)
cameraLoc1Target = PATH(4800)

kaelthasCam = CUSTOMPATH(kael_cam)
kaelthasCamTarget = CUSTOMPATH(kael_target)

jainaCloseUpCam = PATH(4830)
jainaCloseUpCamTarget = PATH(4831)

anduinCloseUpCam = PATH(4832)
anduinCloseUpCamTarget = PATH(4833)

kalecgosCam = CUSTOMPATH(kalec_cam)
kalecgosCamTarget = CUSTOMPATH(kalec_target)

kelthuzadCam1 = CUSTOMPATH(kt_cam1)
kelthuzadCam2 = CUSTOMPATH(kt_cam2)
kelthuzadWalkPath = CUSTOMPATH(kt_ghoul)
kelthuzadCamTarget1 = CUSTOMPATH(kt_target1)
kelthuzadCamTarget2 = CUSTOMPATH(kt_target2)

wideCam = PATH(4959)
wideCamTarget = PATH(4962)
wideCam2 = PATH(4960)
wideCam2Target = PATH(4961)

getAlongCam = PATH(4840)
getAlongCamTarget = PATH(4841)

introCam = PATH(5518)
introCamTarget = PATH(5519)

--Balcony Actors Init-- (Emerald : aux positions des spawns, sans smooth phase)
anduin = SpawnAs(anduinCreatureID, SPAWN(50000211), nil, true)
jaina = SpawnAs(jainaCreatureID, SPAWN(50000212), nil, true)
scene:TriggerServerEvent("Ready")      -- Emerald : le serveur masque les vrais Jaina et Anduin
SendTrigger("smooth phase complete")

--Kael'thas Scene Init--
kaelthas = SpawnAs(kaelthasCreatureID, KAELTHAS_POINT[1], KAELTHAS_POINT[2], KAELTHAS_POINT[3], KAELTHAS_POINT[4], nil, true)
kaelthasAssistant = {}
for i, point in ipairs(NOBLE_POINTS) do
	kaelthasAssistant[i] = SpawnAs(kaelthasAssistantCreatureID, point[1], point[2], point[3], point[4], nil, true)
end

--Kalecgos Scene --
kalec = SpawnAs(kalecgosCreatureID, KALEC_POINT_1[1], KALEC_POINT_1[2], KALEC_POINT_1[3], KALEC_POINT_1[4], nil, true)
jaina2 = SpawnAs(jainaMemoryCreatureID, JAINA_MEMORY_POINT[1], JAINA_MEMORY_POINT[2], JAINA_MEMORY_POINT[3], JAINA_MEMORY_POINT[4], nil, true)

--Sunreavers and Silver Covenant Scene Init--
sunreavers = SpawnAsAtPoints(sunreaverCreatureID, PATH(4842), true)
silvers = SpawnAsAtPoints(silverCreatureID, PATH(4843), true)
aethas = SpawnAs(aethasCreatureID, -746.372742, 4539.146973, 728.524414, 307.73, nil, true) -- Emerald : releve en jeu (map 5003)

--Kel'thuzad Scene Init--
undead2 = SpawnAs(undeadCreatureID, GHOUL_WALK_START[1], GHOUL_WALK_START[2], GHOUL_WALK_START[3], GHOUL_WALK_START[4], nil, true)
undead = SpawnAs(undeadCreatureID, GHOUL_POINT[1], GHOUL_POINT[2], GHOUL_POINT[3], GHOUL_POINT[4], nil, true)
kelthuzad = SpawnAs(kelthuzadCreatureID, KELTHUZAD_POINT[1], KELTHUZAD_POINT[2], KELTHUZAD_POINT[3], KELTHUZAD_POINT[4], nil, true)

--Inits complete--
SendTrigger("scene start")

--Cue Action--
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69446) -- VO Line 1 (Hate Garrosh)
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
jaina:WaitBroadcastSoundComplete()
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69447) -- VO Line 1 (Follow me)

SendTrigger("Jaina - Walk outside")
SendTrigger("Anduin - Walk outside")
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(2)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69448) -- VO Line 2 (Decimate Orgrimmar)
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69449) -- VO Line 4 (Kalecgos)
SendTrigger("Jaina - face Anduin")
SendTrigger("Jaina - stroll")
Wait(1)
SendTrigger("Camera - kalecgos Cam")
Wait(4)
Wait(2)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 70258) -- VO Line 5 (kel'thuzad)
SendTrigger("Camera - Kelthuzad Cam")
Wait(1)
SendTrigger("kelthuzad - cross")
Wait(7)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69452) -- VO Line 5 (Kael'thas)
SendTrigger("Camera - Kaelthas Cam")
Wait(7)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
SendTrigger("Camera - Jaina Close Up 1")
jaina:BroadcastTextStereo(BroadcastType.Say, 69454) -- VO Line 6 (Right thing to do)
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
Wait(.5)

-- Emerald : la reaction d Anduin, deplacee ici
PlayOneShotSplitBodyAnim( anduin, TALK_SUBDUED )
anduin:BroadcastTextStereo(BroadcastType.Say, 69450) -- VO Line 3 (Jaina!)
Wait(1)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69453) -- VO Line 7 (Follow me)
Wait(2)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(2)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
SendTrigger("Camera - Get Along")
jaina:BroadcastTextStereo(BroadcastType.Say, 69455) -- VO Line 8 (Sunreavers)
Wait(7)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
SendTrigger("Camera - Wide")
jaina:BroadcastTextStereo(BroadcastType.Say, 69456) -- VO Line 9 (hope for the world)
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
SendTrigger("Camera - Wide2")
jaina:BroadcastTextStereo(BroadcastType.Say, 69457) -- VO Line 10 (beacon of light)
Wait(6)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69458) -- VO Line 11 (More hope for the world)
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(3)
PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
Wait(2)
Wait(.5)
Wait(1)

PlayOneShotSplitBodyAnim( anduin, TALK_SUBDUED )
SendTrigger("Camera - Anduin Close Up 1")
anduin:BroadcastTextStereo(BroadcastType.Say, 69462) -- VO Line 14 (Follow me)
Wait(4)
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, TALK_SUBDUED )
jaina:BroadcastTextStereo(BroadcastType.Say, 69461) -- VO Line 15 (Follow me)
Wait(3)
SendTrigger("wrap up")
Wait(5)
scene:TriggerServerEvent("Done")       -- Emerald : le serveur remet les vrais Jaina et Anduin
scene:EndScene()
