#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "Conversation.h"
#include "GameObject.h"
#include "GameObjectAI.h"
#include "ConversationAI.h"
#include "GameTime.h"
#include "Map.h"
#include "ObjectAccessor.h"
#include "ObjectMgr.h"
#include "Player.h"
#include "SceneMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "dalaran_convo.h"
#include "Custom/ConversationEmotes.h"
#include "TaskScheduler.h"
#include <cmath>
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

	// Orientation courante d'un PNJ, pour que son acteur commence la scene
	// tourne comme lui : degres x 100, + 1 (0 : rien envoye).
	void SendFacing(Player* viewer, uint32 worldState, Creature const* creature)
	{
		float const degrees = creature->GetOrientation() * 180.0f / float(M_PI);
		viewer->SendUpdateWorldState(worldState, uint32(degrees * 100.0f) + 1);
	}

	void CastBalcony(Creature* jaina, Player* viewer)
	{
		// FindNearestCreature ignore celui qui cherche : Jaina est ajoutee directement.
		std::vector<ObjectGuid>& cast = BalconyCast[viewer->GetGUID()];
		cast = { jaina->GetGUID() };
		SendFacing(viewer, WORLD_STATE_JAINA_FACING, jaina);
		if (Creature* anduin = jaina->FindNearestCreature(NPC_ANDUIN_WRYNN, BALCONY_SEARCH_RANGE))
		{
			cast.push_back(anduin->GetGUID());
			SendFacing(viewer, WORLD_STATE_ANDUIN_FACING, anduin);
		}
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
// Dalaran au joueur qui lui parle. Quand elle donne « La cloche Divine »
// (500005), Anduin et elle rappellent que le Kirin Tor l'a choisie pour
// succeder a Rhonin (conversation 60006, privee) : ils se font face, puis
// Jaina se tourne vers le joueur et le portail de Darnassus.
struct npc_jaina_proudmoore_convo : public ScriptedAI
{
	npc_jaina_proudmoore_convo(Creature* creature) : ScriptedAI(creature) { }

	void OnQuestAccept(Player* player, Quest const* quest) override
	{
		if (quest->GetQuestId() != QUEST_DIVINE_BELL)
			return;

		Creature* anduin = me->FindNearestCreature(NPC_ANDUIN_WRYNN, BALCONY_SEARCH_RANGE);
		if (!anduin)
			return;

		Conversation* conversation = Conversation::CreateConversation(CONVERSATION_KIRIN_TOR, me, *me, player->GetGUID(), nullptr, false);
		if (!conversation)
			return;

		conversation->AddActor(CONVERSATION_KIRIN_TOR, CONVERSATION_ACTOR_IDX_KIRIN_TOR_ANDUIN, anduin->GetGUID());
		conversation->AddActor(CONVERSATION_KIRIN_TOR, CONVERSATION_ACTOR_IDX_KIRIN_TOR_JAINA, me->GetGUID());
		if (!conversation->Start())
		{
			delete conversation;
			return;
		}

		PlayConversationEmotes(conversation);
		anduin->SetFacingToObject(me);
		me->SetFacingToObject(anduin);

		// Derniere replique (« Le portail pour Darnassus est ouvert ») : Jaina
		// se tourne vers le joueur ; a la fin, Anduin aussi.
		LocaleConstant const locale = conversation->GetPrivateObjectOwnerLocale();
		ObjectGuid const playerGuid = player->GetGUID();
		ObjectGuid const anduinGuid = anduin->GetGUID();
		if (Milliseconds const* lastLine = conversation->GetLineStartTime(locale, CONVERSATION_LINE_KIRIN_TOR_PORTAL))
			_scheduler.Schedule(*lastLine, [this, playerGuid](TaskContext /*task*/)
			{
				if (Player* listener = ObjectAccessor::GetPlayer(*me, playerGuid))
					me->SetFacingToObject(listener);
			});
		_scheduler.Schedule(conversation->GetLastLineEndTime(locale), [this, playerGuid, anduinGuid](TaskContext /*task*/)
		{
			Player* listener = ObjectAccessor::GetPlayer(*me, playerGuid);
			if (Creature* anduin = ObjectAccessor::GetCreature(*me, anduinGuid))
				if (listener)
					anduin->SetFacingToObject(listener);
		});
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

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

private:
	TaskScheduler _scheduler;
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

	// La scene vue jusqu'au bout valide la quete (credit sur Jaina). Annulee,
	// elle ne compte pas : le gossip de Jaina reste disponible.
	void OnSceneComplete(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
	{
		SetBalconyVisible(player, true);
		player->KilledMonsterCredit(NPC_JAINA_PROUDMOORE);
	}

	void OnSceneCancel(Player* player, uint32 /*sceneInstanceID*/, SceneTemplate const* /*sceneTemplate*/) override
	{
		SetBalconyVisible(player, true);
	}
};

/*****
* INTRODUCTION
*****/

// 60000 - Anduin et Jaina sur le balcon : « Mon pere ne demande pas au Kirin
// Tor... » / « Anduin, j'ai parfaitement compris ce qu'il demande... ». A la
// fin, Jaina se tourne vers le joueur et lui donne la quete.
class conversation_dalaran_introduction : public ConversationAI
{
	public:
	conversation_dalaran_introduction(Conversation* conversation) : ConversationAI(conversation) { }

	enum Introduction
	{
		// Lines
		CONVERSATION_LINE_INTRODUCTION_01       = 2,    // Mon pere ne demande pas au Kirin Tor...

		// Actors
		CONVERSATION_ACTOR_IDX_ANDUIN_WRYNN     = 0,
		CONVERSATION_ACTOR_IDX_JAINA_PROUDMOORE = 1,
	};

	void OnCreate(Unit* creator) override
	{
		Creature* anduin = creator->FindNearestCreatureWithOptions(50.0f, { .CreatureId = NPC_ANDUIN_WRYNN, .IgnorePhases = true });
		Creature* jaina = creator->FindNearestCreatureWithOptions(50.0f, { .CreatureId = NPC_JAINA_PROUDMOORE, .IgnorePhases = true });
		if (!anduin || !jaina)
			return;

		conversation->AddActor(CONVERSATION_INTRODUCTION, CONVERSATION_ACTOR_IDX_ANDUIN_WRYNN, anduin->GetGUID());
		conversation->AddActor(CONVERSATION_INTRODUCTION, CONVERSATION_ACTOR_IDX_JAINA_PROUDMOORE, jaina->GetGUID());
		conversation->Start();
	}

	void OnStart() override
	{
		LocaleConstant privateOwnerLocale = conversation->GetPrivateObjectOwnerLocale();

		// Anduin a fini sa phrase : ils se font face.
		conversation->m_Events.AddEvent([conversation = conversation]()
		{
			Creature* anduin = conversation->GetActorCreature(CONVERSATION_ACTOR_IDX_ANDUIN_WRYNN);
			Creature* jaina = conversation->GetActorCreature(CONVERSATION_ACTOR_IDX_JAINA_PROUDMOORE);
			if (!anduin || !jaina)
				return;

			anduin->SetFacingToObject(jaina);
			jaina->SetFacingToObject(anduin);

		}, conversation->GetLineEndTime(privateOwnerLocale, CONVERSATION_LINE_INTRODUCTION_01));

		// « Oh, regardez qui voila » : ils se tournent vers le joueur. La quete
		// n'est plus donnee ici : le joueur la prend lui-meme aupres de Jaina.
		conversation->m_Events.AddEvent([conversation = conversation]()
		{
			Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner());
			if (!player)
				return;

			Creature* jaina = conversation->GetActorCreature(CONVERSATION_ACTOR_IDX_JAINA_PROUDMOORE);
			if (Creature* anduin = conversation->GetActorCreature(CONVERSATION_ACTOR_IDX_ANDUIN_WRYNN))
				anduin->SetFacingToObject(player);
			if (jaina)
				jaina->SetFacingToObject(player);

		}, conversation->GetLastLineEndTime(privateOwnerLocale));
	}
};

// Balcon de la citadelle (areatrigger 500000) : un joueur qui n'a pas encore
// la quete entend Anduin et Jaina. Pas rejouee pendant
// INTRODUCTION_REPLAY_DELAY secondes, le temps que la conversation se joue.
struct areatrigger_dalaran_introduction : public AreaTriggerAI
{
	areatrigger_dalaran_introduction(AreaTrigger* at) : AreaTriggerAI(at) { }

	void OnUnitEnter(Unit* unit) override
	{
		Player* player = unit->ToPlayer();
		if (!player || player->GetQuestStatus(QUEST_DALARAN_FATE) != QUEST_STATUS_NONE)
			return;

		auto itr = _played.find(player->GetGUID());
		if (itr != _played.end() && GameTime::Now() < itr->second + Seconds(INTRODUCTION_REPLAY_DELAY))
			return;

		_played[player->GetGUID()] = GameTime::Now();
		Conversation::CreateConversation(CONVERSATION_INTRODUCTION, player, *player, player->GetGUID());
	}

	private:
	std::unordered_map<ObjectGuid, TimePoint> _played;
};

void AddSC_npcs_dalaran_convo()
{
	RegisterCreatureAI(npc_jaina_proudmoore_convo);
	new scene_dalaran_fate();

	RegisterConversationAI(conversation_dalaran_introduction);
	RegisterAreaTriggerAI(areatrigger_dalaran_introduction);
}
