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
