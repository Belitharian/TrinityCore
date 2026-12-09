-- Emerald : Le Destin de Dalaran, adaptation du package Blizzard 299
-- (Dalaran 5.1: zto - Jaina and Anduin Convo) a la map 5003 (Dalaran Legion).
--
-- Outils charges avant les scripts d origine. Ils remplacent les fonctions
-- de spawn du Cinematic Framework la ou les PNJ ont une apparence maison :
-- le client ne connait pas les PNJ du serveur (ACTORS, genere en tete par
-- build_dalaran_fate.py depuis creature_template_model).
-- Pas de local au niveau global : le script est decoupe en morceaux.

-- PNJ que le client connait deja (Creature.db2) : il garde alors son propre
-- modele et ignore creatureDisplayID. Leur acteur prend un ID qu il ne
-- connait pas ; l apparence et le nom restent ceux de l entry de la base.
--   Jaina 68108 -> 500029 (entry maison, meme apparence 6000008)
--   Anduin 68106 -> 500099 (libre dans le client et en base)
ACTOR_IDS = { [68108] = 500029, [68106] = 500099 }

-- Donnees de creation d un acteur : apparence, nom et echelle de la base.
-- scale : celle du script d origine si donnee, sinon celle de la base.
function CreateDataFor(entry, transform, scale)
	local info = ACTORS[entry] or {}
	local createData = ActorCreateData:New(ACTOR_IDS[entry] or entry, transform, scale or info.scale or 1)
	if info.display then
		createData.creatureDisplayID = info.display
	end
	if info.name then
		createData.name = info.name
	end
	createData.interactible = false
	return createData, info
end

function EquipFrom(actor, info)
	if info.equip then
		actor:EquipWeapon(WeaponSlot.MainHand, info.equip[1])
		actor:EquipWeapon(WeaponSlot.OffHand, info.equip[2])
		actor:EquipWeapon(WeaponSlot.Ranged, info.equip[3])
	end
end

-- SpawnActor avec l apparence de la base.
function SpawnAs(entry, x, y, z, facing, scale, snapToGround)
	local createData, info = CreateDataFor(entry, Transform:New(Vector:New(x, y, z), facing or 0), scale)
	createData.groundSnap = (snapToGround ~= false)
	local actor = scene:SpawnActor(createData)
	actor:SetInteractible(false)
	EquipFrom(actor, info)
	return actor
end

-- SmoothPhaseSpawnActor avec l apparence de la base : l acteur prend la
-- place du vrai PNJ du serveur (Jaina et Anduin sur le balcon).
function SmoothSpawnAs(entry, x, y, z, facing, scale, snapToGround)
	local createData, info = CreateDataFor(entry, Transform:New(Vector:New(x, y, z), facing or 0), scale)
	createData.groundSnap = (snapToGround ~= false)
	createData.smoothPhase = true
	WaitForSmoothPhase(createData)
	local actor = scene:SpawnActor(createData)
	actor:SetInteractible(false)
	EquipFrom(actor, info)
	return actor
end

-- SpawnActorsAtPoints avec l apparence de la base.
function SpawnAsAtPoints(entry, pointsPathID, snapToGround)
	local info = ACTORS[entry] or {}
	local createData = ActorCreateData:Default()
	createData.creatureID = ACTOR_IDS[entry] or entry
	if info.display then
		createData.creatureDisplayID = info.display
	end
	if info.name then
		createData.name = info.name
	end
	if info.scale then
		createData.scale = info.scale
	end
	createData.groundSnap = (snapToGround ~= false)
	createData.interactible = false
	local actors = scene:SpawnActorsAtPoints(createData, pointsPathID)
	for i = 1, #actors do
		EquipFrom(actors[i], info)
	end
	return actors
end

-- Repliques (comme Say dans framework.lua des scenes de Theramore) ----------
-- La voix part, et l acteur parle aussi longtemps qu elle dure : un geste
-- eventuel d abord, puis TalkSubdued tant qu il tient dans le reste de la
-- replique, la fin comblee par EmoteTalk ; une replique courte n a
-- qu EmoteTalk. Les animations passent par le haut du corps.
TALK_ANIM       = 1492  -- TalkSubdued
SHORT_TALK_ANIM = 60    -- EmoteTalk
SHORT_TALK      = 1.6   -- secondes : en dessous, TalkSubdued est trop longue
TALK_FIT        = 0.9   -- part de TalkSubdued qui doit tenir dans le reste
FILL_FIT        = 0.5   -- idem pour EmoteTalk, qui comble la fin
TALK_CYCLE      = 2     -- duree d une animation inconnue du client
LINE_PAUSE      = 0.5   -- respiration apres une replique
Speech = { done = true }

-- Duree d une animation pour cet acteur (secondes ou millisecondes selon le client).
function AnimLength(actor, anim)
	local length = actor:GetAnimDuration(anim, 0)
	if not length or length <= 0 then
		return TALK_CYCLE
	end
	if length > 30 then
		length = length / 1000
	end
	return length
end

-- Replique : duration = duree du son (secondes), gesture = animation jouee
-- en entier avant de parler (ou nil). Rend la main tout de suite ; WaitSpeech
-- attend la fin de la voix.
function Speak(actor, text, duration, gesture)
	local speech = { done = false }
	local line = { speaking = true }
	Speech = speech
	actor.talk = (actor.talk or 0) + 1
	local token = actor.talk
	actor:BroadcastTextStereo(BroadcastType.Say, text)
	scene:AddCoroutine(function()
		local elapsed = 0
		if gesture then
			actor:PlayOneShotFullBodyAnim(gesture)
			elapsed = AnimLength(actor, gesture)
			Wait(elapsed)
		end
		local talk = duration < SHORT_TALK and SHORT_TALK_ANIM or TALK_ANIM
		local first = true
		while line.speaking and actor.talk == token do
			local remaining = duration - elapsed
			local current = nil
			if remaining >= AnimLength(actor, talk) * TALK_FIT then
				current = talk
			elseif talk ~= SHORT_TALK_ANIM and remaining >= AnimLength(actor, SHORT_TALK_ANIM) * FILL_FIT then
				current = SHORT_TALK_ANIM
			elseif first and not gesture then
				current = SHORT_TALK_ANIM
			end
			if not current then
				break
			end
			local length = AnimLength(actor, current)
			actor:PlayOneShotSplitBodyAnim(current)
			Wait(length)
			elapsed = elapsed + length
			first = false
		end
	end)
	scene:AddCoroutine(function()
		Wait(duration)
		actor:WaitBroadcastSoundComplete()
		line.speaking = false
		Wait(LINE_PAUSE)
		speech.done = true
	end)
end

-- Attend la fin de la replique en cours (voix et respiration).
function WaitSpeech()
	local speech = Speech
	scene:WaitCondition(function() return speech.done end)
end

-- Regard tete et buste seulement --------------------------------------------
-- SetHeadFacingToTarget fait tourner tout le corps quand la cible est trop
-- loin sur le cote. LookWithin vise la cible, mais pas au-dela de maxAngle
-- degres de l orientation de l acteur : il regarde un point invisible pose a
-- cette limite, et le corps ne bouge pas.
HEAD_DUMMY_MODEL = fid(124640)

function LookWithin(actor, target, maxAngle)
	local from = actor:GetPosition()
	local at = target:GetPosition()
	local facing = actor:GetTransform().yaw
	local wanted = math.deg(math.atan2(at.y - from.y, at.x - from.x))
	local delta = (wanted - facing + 540) % 360 - 180
	if delta > maxAngle then
		delta = maxAngle
	elseif delta < -maxAngle then
		delta = -maxAngle
	end
	local angle = math.rad(facing + delta)
	local distance = math.sqrt((at.x - from.x) ^ 2 + (at.y - from.y) ^ 2)
	local point = SpawnModelActor(HEAD_DUMMY_MODEL, from.x + math.cos(angle) * distance,
		from.y + math.sin(angle) * distance, at.z, 0, 1, false)
	actor:SetHeadFacingToTarget(point, Vector:New(0, 0, 0))
	return point
end

-- Decor -----------------------------------------------------------------------
-- GameObjects de la map (PROPS, genere) : modeles poses par la scene.
function SpawnProps()
	for i, prop in ipairs(PROPS) do
		local transform = Transform:New(Vector:New(prop[2], prop[3], prop[4]), prop[5])
		local createData = ActorCreateData:NewModel("Prop" .. i, prop[1], transform, prop[6])
		createData.groundSnap = false
		createData.interactible = false
		scene:SpawnActor(createData)
	end
end

-- Orientation courante des vrais PNJ du balcon --------------------------------
-- Le serveur l envoie dans un world state juste avant la scene (gossip de
-- Jaina, npcs_dalaran_convo.cpp) : degres x 100, + 1 pour que 0 veuille dire
-- « rien recu ». Sans valeur, l acteur prend l orientation de son spawn.
WORLD_STATE_JAINA_FACING  = 900002
WORLD_STATE_ANDUIN_FACING = 900003

function CurrentFacing(worldState, default)
	local value = scene:GetWorldState(worldState) or 0
	if value > 0 then
		return (value - 1) / 100
	end
	return default
end

-- Foule ------------------------------------------------------------------------
-- Un acteur par point, avec un modele tire au hasard parmi ceux de son type.
-- Les entries de ces modeles sont connues du client, qui imposerait les
-- siennes : la foule prend un ID qu il ne connait pas (CROWD_ACTOR_ID, libre
-- dans le client et en base), avec le modele et le nom donnes ici.
CROWD_ACTOR_ID = 500098

-- points : { { x, y, z, orientation en degres }, ... } ; types : liste de
-- { name, models }, repartis dans l ordre sur les points.
function SpawnCrowd(points, types)
	local actors = {}
	for i, point in ipairs(points) do
		local kind = types[(i - 1) % #types + 1]
		local transform = Transform:New(Vector:New(point[1], point[2], point[3]), point[4])
		local createData = ActorCreateData:New(CROWD_ACTOR_ID, transform, 1)
		createData.creatureDisplayID = kind.models[math.random(#kind.models)]
		createData.name = kind.name
		createData.groundSnap = true
		createData.interactible = false
		local actor = scene:SpawnActor(createData)
		actor:SetInteractible(false)
		actors[i] = actor
	end
	return actors
end
