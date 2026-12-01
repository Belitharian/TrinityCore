--! Dalaran 5.1: zto - Jaina and Anduin Convo - Init
--Animation Inits--
rpEmotes = { 
	Animations.EmoteLaugh;
	Animations.EmoteTalk;
	Animations.EmoteTalkQuestion;
	Animations.EmoteUseStanding;
	}

--Creature Inits--
anduinCreatureID = 68106
jainaCreatureID = 68108
kaelthasCreatureID = 19622
kaelthasAssistantCreatureID = 68482 
kalecgosCreatureID = 35867
sunreaverCreatureID = 68052
silverCreatureID = 36774
kelthuzadCreatureID = 20350
undeadCreatureID = 3
fountainModelID = fid(243055)

genericFOV90 = 368
cameraLoc1 = 4796
cameraLoc1Target = 4800
jainaPath1 = 4797
anduinPath1 = 4799

kaelthasCam = 4827
kaelthasCamTarget = 4828

jainaCloseUpCam = 4830
jainaCloseUpCamTarget = 4831

anduinCloseUpCam = 4832
anduinCloseUpCamTarget = 4833

kalecgosCam = 4836
kalecgosCamTarget = 4837

kelthuzadCam1 = 4857
kelthuzadCam2 = 4856
kelthuzadWalkPath = 4855
kelthuzadCamTarget1 = 4858
kelthuzadCamTarget2 = 4859


wideCam = 4963 --4959 --4838 --4847
wideCamTarget = 4964 --4962
wideCam2 = 4960
wideCam2Target = 4961

getAlongCam = 4840
getAlongCamTarget = 4841

--Smoothphase Actors Init--
anduin = SmoothPhaseSpawnActor(anduinCreatureID, 5850.834961, 830.232666, 846.338562, 175, 1, true)
jaina = SmoothPhaseSpawnActor(jainaCreatureID, 5849.502441, 830.218750, 846.338440, 2, 1, true)
SendTrigger("smooth phase complete")

--Kael'thas Scene Init--
kaelthas = SpawnActor(kaelthasCreatureID, 5938.86, 506.132, 650.178, 125.088, .5, true)
kaelthasAssistant = SpawnActorsAtPoints(kaelthasAssistantCreatureID, 4826, true)

--Kalecgos Scene --
kalec = SpawnActor(kalecgosCreatureID, 5811.92, 643.95, 647.464, 49.5956, 1, true)
jaina2 = SpawnActor(jainaCreatureID, 5808.24, 647.083, 647.47, 49.5956, 1, true)
fountain = SpawnModelActorsAtPoints(fountainModelID, 4956, true)

--Sunreavers and Silver Covenant Scene Init--
sunreavers = SpawnActorsAtPoints(sunreaverCreatureID, 4842, true)
silvers = SpawnActorsAtPoints(silverCreatureID, 4843, true)

--Kael'thas Scene Init--
undead2 = SpawnActor(undeadCreatureID, 5734.03, 733.336, 656.819, 142.492, 1, true)
undead = SpawnActor(undeadCreatureID, 5750.07, 720.771, 656.937, 88.1881, 1, true)
kelthuzad = SpawnActor(kelthuzadCreatureID, 5752.05, 720.897, 656.937, 174.892, 1, true)

--Inits complete--
SendTrigger("scene start")

--Cue Action--
PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
jaina:BroadcastTextStereo(BroadcastType.Say, 69446) -- VO Line 1 (Hate Garrosh)
--jaina:WaitBroadcastSoundComplete()
Wait(3)
PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
Wait(3)
jaina:WaitBroadcastSoundComplete()
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
jaina:BroadcastTextStereo(BroadcastType.Say, 69447) -- VO Line 1 (Follow me)

SendTrigger("Jaina - Walk outside")
SendTrigger("Anduin - Walk outside")
Wait(3)
PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalkQuestion )
Wait(2)
--jaina:WaitBroadcastSoundComplete()
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
jaina:BroadcastTextStereo(BroadcastType.Say, 69448) -- VO Line 2 (Decimate Orgrimmar)
Wait(3)
PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalkQuestion )
Wait(3)
PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
Wait(3)
--jaina:WaitBroadcastSoundComplete()
Wait(.5)

PlayOneShotSplitBodyAnim( anduin, Animations.EmoteTalk )
anduin:SetFacing(175.289) 
anduin:BroadcastTextStereo(BroadcastType.Say, 69450) -- VO Line 3 (Jaina!)
Wait(1)

PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
jaina:BroadcastTextStereo(BroadcastType.Say, 69449) -- VO Line 4 (Kalecgos)
SendTrigger("Jaina - face Anduin")
SendTrigger("Jaina - stroll")
Wait(1)
SendTrigger("Camera - kalecgos Cam")
Wait(4) --Check these, only one may need to be active
Wait(2)
--jaina:WaitBroadcastSoundComplete()
Wait(.5)

PlayOneShotSplitBodyAnim( jaina, Animations.EmoteTalk )
