#include "Map.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "dalaran_convo.h"
#include <string_view>
#include <unordered_map>
#include <vector>

namespace
{
	// Comme les scenes de dialogue de Theramore : la scene fait jouer Jaina et
	// Anduin par ses propres acteurs, places sur leurs spawns. Au signal
	// "Ready" (acteurs apparus), les vrais PNJ du balcon sont masques ; a
	// "Done", a la fin ou a l annulation de la scene, ils reviennent.
	// Leurs GUID sont gardes au gossip, par joueur qui regarde la scene.
	constexpr std::string_view CUE_READY = "Ready";
	constexpr std::string_view CUE_DONE  = "Done";

	std::unordered_map<ObjectGuid, std::vector<ObjectGuid>> BalconyCast;

	void CastBalcony(Creature* jaina, Player* viewer)
	{
		// FindNearestCreature ignore celui qui cherche : Jaina est ajoutee directement.
		std::vector<ObjectGuid>& cast = BalconyCast[viewer->GetGUID()];
		cast = { jaina->GetGUID() };
		if (Creature* anduin = jaina->FindNearestCreature(NPC_ANDUIN_WRYNN, BALCONY_SEARCH_RANGE))
			cast.push_back(anduin->GetGUID());
	}

	void SetBalconyVisible(Player* viewer, bool visible)
	{
		auto itr = BalconyCast.find(viewer->GetGUID());
		if (itr == BalconyCast.end())
			return;

		for (ObjectGuid const& guid : itr->second)
			if (Creature* creature = viewer->GetMap()->GetCreature(guid))
				creature->SetVisible(visible);

		if (visible)
			BalconyCast.erase(itr);
	}
}

// Jaina (68108), sur le balcon : son gossip lance la scene du Destin de
// Dalaran au joueur qui lui parle.
struct npc_jaina_proudmoore_convo : public ScriptedAI
{
	npc_jaina_proudmoore_convo(Creature* creature) : ScriptedAI(creature) { }

	bool OnGossipHello(Player* player) override
	{
		player->PrepareGossipMenu(me, GOSSIP_MENU_JAINA, true);
		player->SendPreparedGossip(me);
		return true;
	}

	bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
	{
		ClearGossipMenuFor(player);
		CloseGossipMenuFor(player);

		if (gossipListId != 0)
			return true;

		CastBalcony(me, player);
		player->GetSceneMgr().PlayScene(SCENE_DALARAN_FATE);
		return true;
	}
};

// 500200 - Le Destin de Dalaran : signaux "Ready" et "Done" de la scene
// (01_Init.lua), comme scene_bft_dialogue.
class scene_dalaran_fate : public SceneScript
{
	public:
		scene_dalaran_fate() : SceneScript("scene_dalaran_fate") { }

	void OnSceneTriggerEvent(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/, std::string const& triggerName) override
	{
		if (triggerName == CUE_READY)
			SetBalconyVisible(player, false);
		else if (triggerName == CUE_DONE)
			SetBalconyVisible(player, true);
	}

	void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
	{
		SetBalconyVisible(player, true);
	}

	void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
	{
		SetBalconyVisible(player, true);
	}
};

void AddSC_npcs_dalaran_convo()
{
	RegisterCreatureAI(npc_jaina_proudmoore_convo);
	new scene_dalaran_fate();
}
