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
--   - « ...Jaina ! » d Anduin dit apres « Chaque jour, je me demande... » ;
--   - fondu au noir a la fin de la replique de Kel Thuzad (02_Camera.lua).
KT_FADE_LEAD = 1        -- le noir commence 1 s avant la fin de la voix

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
cameraLoc1 = CUSTOMPATH(balcony_cam)          -- Emerald : arc par derriere Jaina
cameraLoc1Target = CUSTOMPATH(balcony_target)  -- Emerald : visee sur Jaina et Anduin

kaelthasCam = CUSTOMPATH(kael_cam)
kaelthasCamTarget = CUSTOMPATH(kael_target)

jainaCloseUpCam = PATH(4830)
jainaCloseUpCamTarget = PATH(4831)

anduinCloseUpCam = CUSTOMPATH(closeup_cam)    -- Emerald : plan a deux, Anduin visible
anduinCloseUpCamTarget = CUSTOMPATH(closeup_target)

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
-- Orientation courante des vrais PNJ (l introduction les a tournes), envoyee
-- par le serveur juste avant la scene ; a defaut, celle du spawn.
ANDUIN_SPAWN = { SPAWN(50000211) }
JAINA_SPAWN = { SPAWN(50000212) }
anduin = SpawnAs(anduinCreatureID, ANDUIN_SPAWN[1], ANDUIN_SPAWN[2], ANDUIN_SPAWN[3], CurrentFacing(WORLD_STATE_ANDUIN_FACING, ANDUIN_SPAWN[4]), nil, true)
jaina = SpawnAs(jainaCreatureID, JAINA_SPAWN[1], JAINA_SPAWN[2], JAINA_SPAWN[3], CurrentFacing(WORLD_STATE_JAINA_FACING, JAINA_SPAWN[4]), nil, true)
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

--Decor-- (Emerald : livre de Jaina et Kalecgos, chaudron et parchemin de Kel Thuzad)
SpawnProps()

--Sunreavers and Silver Covenant Scene Init--
-- Emerald : une foule melee aux points d origine (chemins 4842 et 4843),
-- chaque personne avec un modele tire au hasard dans son type.
CROWD_SUNREAVER  = { name = "Citoyen saccage-soleil",       models = MODELS(500019) }
CROWD_SILVER     = { name = "Agent du Concordat argenté",  models = MODELS(68692) }
CROWD_DALARAN    = { name = "Citoyen de Dalaran",           models = MODELS(500016) }
CROWD_STORMWIND  = { name = "Citoyen de Hurlevent",         models = MODELS(171420) }
CROWD_SILVERMOON = { name = "Citoyen de Lune-d'Argent",     models = MODELS(251726) }
sunreavers = SpawnCrowd(POINTS(4842), { CROWD_SUNREAVER, CROWD_SILVERMOON, CROWD_SUNREAVER, CROWD_DALARAN })
silvers = SpawnCrowd(POINTS(4843), { CROWD_SILVER, CROWD_STORMWIND, CROWD_SILVER, CROWD_DALARAN })
aethas = SpawnAs(aethasCreatureID, -746.372742, 4539.146973, 728.524414, 307.73, nil, true) -- Emerald : releve en jeu (map 5003)

--Kel'thuzad Scene Init--
undead2 = SpawnAs(undeadCreatureID, GHOUL_WALK_START[1], GHOUL_WALK_START[2], GHOUL_WALK_START[3], GHOUL_WALK_START[4], nil, true)
undead = SpawnAs(undeadCreatureID, GHOUL_POINT[1], GHOUL_POINT[2], GHOUL_POINT[3], GHOUL_POINT[4], nil, true)
kelthuzad = SpawnAs(kelthuzadCreatureID, KELTHUZAD_POINT[1], KELTHUZAD_POINT[2], KELTHUZAD_POINT[3], KELTHUZAD_POINT[4], nil, true)

--Inits complete--
SendTrigger("scene start")

--Cue Action--
-- Emerald : chaque replique passe par Speak (00_Emerald.lua), qui anime
-- l acteur sur toute la duree de sa voix. Jaina : copies maison des
-- (BroadcastText 850009-850021, voix MoP frFR, SoundKits 34311-34323) ;
-- Anduin : voix MoP frFR (SoundKits 34180 / 34181). Les signaux de camera gardent leur place
-- par rapport au debut de la replique, comme dans l original.

Speak(jaina, 850009, 4.394) -- VO Line 1 (Hate Garrosh)
WaitSpeech()

-- « Venez avec moi... » (69447) retiree : Jaina et Anduin ne marchent plus.
-- Ses signaux restent, ils lancent le second plan du balcon.
SendTrigger("Jaina - Walk outside")
SendTrigger("Anduin - Walk outside")
Wait(1)

Speak(jaina, 850011, 7.648) -- VO Line 2 (Decimate Orgrimmar)
WaitSpeech()

Speak(jaina, 850012, 6.026) -- VO Line 4 (Kalecgos)
SendTrigger("Jaina - face Anduin")
SendTrigger("Jaina - stroll")
Wait(1)
SendTrigger("Camera - kalecgos Cam")
WaitSpeech()

Speak(jaina, 850013, 5.877) -- VO Line 5 (kel'thuzad)
SendTrigger("Camera - Kelthuzad Cam")
Wait(1)
SendTrigger("kelthuzad - cross")
Wait(5.877 - 1 - KT_FADE_LEAD)
SendTrigger("Camera - Kaelthas Fade")
WaitSpeech()

Speak(jaina, 850014, 4.79) -- VO Line 5 (Kael'thas)
SendTrigger("Camera - Kaelthas Cam")
WaitSpeech()

SendTrigger("Camera - Jaina Close Up 1")
Speak(jaina, 850015, 3.107) -- VO Line 6 (Right thing to do)
WaitSpeech()

-- Emerald : la reaction d Anduin, deplacee ici
Speak(anduin, 69450, 0.698) -- VO Line 3 (Jaina!)
WaitSpeech()

Speak(jaina, 850016, 4.793) -- VO Line 7
WaitSpeech()

SendTrigger("Camera - Get Along")
Speak(jaina, 850017, 4.446) -- VO Line 8 (Sunreavers)
WaitSpeech()

SendTrigger("Camera - Wide")
Speak(jaina, 850018, 4.136) -- VO Line 9 (hope for the world)
WaitSpeech()

SendTrigger("Camera - Wide2")
Speak(jaina, 850019, 2.717) -- VO Line 10 (beacon of light)
WaitSpeech()

Speak(jaina, 850020, 4.447) -- VO Line 11 (More hope for the world)
WaitSpeech()
Wait(1)

SendTrigger("Camera - Anduin Close Up 1")
Speak(anduin, 69462, 2.357) -- VO Line 14
WaitSpeech()

Speak(jaina, 850021, 0.995, ANIM(EMOTE_ONESHOT_BOW)) -- VO Line 15 (Merci, Anduin) : Jaina s incline
WaitSpeech()
SendTrigger("wrap up")
Wait(5)
scene:TriggerServerEvent("Done")       -- Emerald : le serveur remet les vrais Jaina et Anduin
scene:EndScene()
