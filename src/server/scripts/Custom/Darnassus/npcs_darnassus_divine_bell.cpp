/*
 * La cloche Divine (quete 500005) - temple de la Lune, map 5004
 *
 * Monde ouvert (Teldrassil d'avant l'incendie) :
 *   - npc_tyrande_divine_bell        : recit du vol au gossip, avec Jaina
 *   - npc_darnassus_wounded_sentinel : temoignage de la sentinelle blessee
 *   - npc_jaina_divine_bell          : conclusion au rendu, avant la Purge
 *
 * Les dialogues sont des conversations (60003 a 60005) : les creature_text
 * de 500061 a 500063 ne servent plus que de reference.
 *
 * Les indices (1550037, 1550038) sont des goobers de quete : pas de script.
 * Les options de gossip ne s'affichent que pendant la quete (conditions 15).
 *
 * Commentaires en francais sans accents (encodage TC).
 */

#include "Conversation.h"
#include "Custom/ConversationEmotes.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "ScriptMgr.h"
#include "TaskScheduler.h"
#include <initializer_list>

namespace DivineBell
{
	constexpr uint32 QUEST_DIVINE_BELL  = 500005;

	constexpr uint32 NPC_TYRANDE        = 500061;
	constexpr uint32 NPC_JAINA          = 500062;
	constexpr uint32 NPC_SENTINEL       = 500063;

	// Conversations (2026_12_09_23_world_dialogue_conversations.sql) : voix
	// et sous-titres ne passent plus par le PNJ, un clic dessus ne les coupe pas.
	constexpr uint32 CONVERSATION_TYRANDE_STORY = 60003;   // Tyrande, Jaina (acteur 1)
	constexpr uint32 CONVERSATION_SENTINEL      = 60004;
	constexpr uint32 CONVERSATION_JAINA_REWARD  = 60005;   // Jaina, Tyrande (acteur 1)

	constexpr uint32 LINE_TYRANDE_SEARCH        = 54310;   // « Cherchez des indices... »
	constexpr uint32 LINE_SENTINEL_FLASH        = 54312;   // « Ils sont apparus dans un eclair... »

	constexpr float  SEARCH_RANGE       = 30.0f;

	// SetTarget tourne tout le personnage vers sa cible : avec CANNOT_TURN,
	// seuls la tete et le buste suivent, l'orientation du spawn reste.
    static void LookAtEachOther(Creature* first, Creature* second, bool look = true)
	{
		if (!first || !second)
			return;

		for (Creature* creature : { first, second })
		{
			if (look)
				creature->SetUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
			else
				creature->RemoveUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
		}

		first->SetTarget(look ? second->GetGUID() : ObjectGuid::Empty);
		second->SetTarget(look ? first->GetGUID() : ObjectGuid::Empty);
	}

    static bool IsOnQuest(Player const* player)
	{
		return player->GetQuestStatus(QUEST_DIVINE_BELL) == QUEST_STATUS_INCOMPLETE;
	}

	// Conversation privee du joueur : les PNJ sont places comme acteurs dans
	// l'ordre de la liste (index 0, 1...). nullptr si elle n'a pas pu demarrer.
    static Conversation* StartConversation(uint32 conversationId, Creature* creator, Player* player, std::initializer_list<Creature*> actors)
	{
		Conversation* conversation = Conversation::CreateConversation(conversationId, creator, *creator, player->GetGUID(), nullptr, false);
		if (!conversation)
			return nullptr;

		uint32 index = 0;
		for (Creature* actor : actors)
		{
			if (actor)
				conversation->AddActor(0, index, actor->GetGUID());
			++index;
		}

		if (!conversation->Start())
		{
			delete conversation;
			return nullptr;
		}

		PlayConversationEmotes(conversation);
		return conversation;
	}

	// Debut d'une replique dans la langue du joueur (0 si elle n'est pas jouee)
    static Milliseconds LineStart(Conversation const* conversation, uint32 lineId)
	{
		Milliseconds const* start = conversation->GetLineStartTime(conversation->GetPrivateObjectOwnerLocale(), lineId);
		return start ? *start : 0ms;
	}
}

using namespace DivineBell;

// =========================================================================
// npc_tyrande_divine_bell - Tyrande au temple de la Lune (500061)
// =========================================================================
// Son option de gossip raconte le vol (conversation 60003). Jaina (500062),
// a cote d'elle, place une replique. A la derniere replique, l'objectif
// « Ecouter Tyrande » est valide.
struct npc_tyrande_divine_bell : public ScriptedAI
{
	npc_tyrande_divine_bell(Creature* creature) : ScriptedAI(creature) { }

	bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
	{
		ClearGossipMenuFor(player);
		CloseGossipMenuFor(player);

		if (gossipListId != 0 || !IsOnQuest(player))
			return true;

		Creature* jaina = me->FindNearestCreature(NPC_JAINA, SEARCH_RANGE);
		Conversation* conversation = StartConversation(CONVERSATION_TYRANDE_STORY, me, player, { me, jaina });
		if (!conversation)
			return true;

		ObjectGuid const playerGuid = player->GetGUID();
		ObjectGuid const jainaGuid = jaina ? jaina->GetGUID() : ObjectGuid::Empty;
		LookAtEachOther(me, jaina);

		_scheduler.Schedule(LineStart(conversation, LINE_TYRANDE_SEARCH), [this, playerGuid](TaskContext /*context*/)
		{
			if (Player* listener = ObjectAccessor::GetPlayer(*me, playerGuid))
				if (IsOnQuest(listener))
					listener->KilledMonsterCredit(NPC_TYRANDE);
		});
		_scheduler.Schedule(conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()), [this, jainaGuid](TaskContext /*context*/)
		{
			LookAtEachOther(me, ObjectAccessor::GetCreature(*me, jainaGuid), false);
		});
		return true;
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

private:
	TaskScheduler _scheduler;
};

// =========================================================================
// npc_darnassus_wounded_sentinel - Sentinelle blessee (500063)
// =========================================================================
// A genoux pres de la fontaine (StandState 8 dans creature_template_addon),
// sans regeneration et a 35 % de vie (2026_12_09_24). Son temoignage
// (conversation 60004) valide l'objectif « Interroger la sentinelle blessee ».
struct npc_darnassus_wounded_sentinel : public ScriptedAI
{
	npc_darnassus_wounded_sentinel(Creature* creature) : ScriptedAI(creature) { }

	bool OnGossipSelect(Player* player, uint32 /*menuId*/, uint32 gossipListId) override
	{
		ClearGossipMenuFor(player);
		CloseGossipMenuFor(player);

		if (gossipListId != 0 || !IsOnQuest(player))
			return true;

		Conversation* conversation = StartConversation(CONVERSATION_SENTINEL, me, player, { me });
		if (!conversation)
			return true;

		ObjectGuid const playerGuid = player->GetGUID();
		_scheduler.Schedule(LineStart(conversation, LINE_SENTINEL_FLASH), [this, playerGuid](TaskContext /*context*/)
		{
			if (Player* listener = ObjectAccessor::GetPlayer(*me, playerGuid))
				if (IsOnQuest(listener))
					listener->KilledMonsterCredit(NPC_SENTINEL);
		});
		return true;
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

private:
	TaskScheduler _scheduler;
};

// =========================================================================
// npc_jaina_divine_bell - Jaina au temple de la Lune (500062)
// =========================================================================
// Rend la cloche Divine et propose la Purge (RewardNextQuest). Au rendu
// (conversation 60005), elle comprend que la cloche est passee par Dalaran,
// reconnait le blason des Saccage-Soleil ; Tyrande (acteur 1) lui rappelle
// qu'elle dirige le Kirin Tor et exige la cloche ; Jaina promet, puis montre
// le portail vers Dalaran (1550036, visible une fois 500005 rendue).
// Jaina et Tyrande se regardent pendant le dialogue.
struct npc_jaina_divine_bell : public ScriptedAI
{
	npc_jaina_divine_bell(Creature* creature) : ScriptedAI(creature) { }

	void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
	{
		if (quest->GetQuestId() != QUEST_DIVINE_BELL)
			return;

		Creature* tyrande = me->FindNearestCreature(NPC_TYRANDE, SEARCH_RANGE);
		Conversation* conversation = tyrande
			? StartConversation(CONVERSATION_JAINA_REWARD, me, player, { me, tyrande })
			: nullptr;
		if (!conversation)
			return;

		LookAtEachOther(me, tyrande);
		ObjectGuid const tyrandeGuid = tyrande->GetGUID();
		_scheduler.Schedule(conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale()), [this, tyrandeGuid](TaskContext /*task*/)
		{
			LookAtEachOther(me, ObjectAccessor::GetCreature(*me, tyrandeGuid), false);
		});
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

private:
	TaskScheduler _scheduler;
};

// =========================================================================
// quest_divine_bell - La cloche Divine (500005) et la Purge de Dalaran (500003)
// Les portails et les indices dependent de l'etat de ces quetes (conditions de
// visibilite par entry), qui n'est pas reevalue seul : a l'acceptation de
// 500005 le portail vers Darnassus apparait, a son rendu les indices
// disparaissent ; le portail vers la Purge n'apparait qu'une fois 500003
// acceptee.
class quest_divine_bell : public QuestScript
{
public:
	quest_divine_bell() : QuestScript("quest_divine_bell") { }

	void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus /*newStatus*/) override
	{
		player->UpdateObjectVisibility();
	}
};

// =========================================================================
// Registration
// =========================================================================
void AddSC_npcs_darnassus_divine_bell()
{
	RegisterCreatureAI(npc_tyrande_divine_bell);
	RegisterCreatureAI(npc_darnassus_wounded_sentinel);
	RegisterCreatureAI(npc_jaina_divine_bell);
	new quest_divine_bell();
}
