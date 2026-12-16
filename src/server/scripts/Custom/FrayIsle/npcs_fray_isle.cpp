#include "CombatManager.h"
#include "Custom/ConversationEmotes.h"
#include "Conversation.h"
#include "ConversationAI.h"
#include "CustomAI.h"
#include "GameObject.h"
#include "Map.h"
#include "MiscPackets.h"
#include "MotionMaster.h"
#include "MoveSpline.h"
#include "MoveSplineInit.h"
#include "ObjectAccessor.h"
#include "Player.h"
#include "QuestDef.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "ScriptedGossip.h"
#include "Spell.h"
#include "SpellInfo.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "ThreatManager.h"
#include "Log.h"
#include "WaypointManager.h"
#include "Weather.h"
#include "fray_isle.h"
#include <algorithm>
#include <cmath>
#include <functional>

using namespace FrayIsle;

namespace
{
	bool IsOnQuest(Player const* player)
	{
		return player->GetQuestStatus(QUEST_TIDE_OF_VENGEANCE) == QUEST_STATUS_INCOMPLETE;
	}
}

// =========================================================================
// npc_fray_isle_heckler - Pirate qui interpelle Jaina au depart (500076)
// =========================================================================
// Hostile mais passif. Le Pyroblast de Jaina ne le tue pas : il s'effondre
// (mort simulee) et brule, puis reapparait pour le joueur suivant.
struct npc_fray_isle_heckler : public ScriptedAI
{
	npc_fray_isle_heckler(Creature* creature) : ScriptedAI(creature) { }

	// Hostile (faction 14, en base) pour que le Pyroblast de Jaina le vise,
	// mais passif : il n'attaque ni Jaina ni les joueurs.
	void Reset() override
	{
		me->SetReactState(REACT_PASSIVE);
		me->SetEmoteState(EMOTE_STATE_WADRUNKSTAND);    // il tient a peine debout
		_burned = false;
	}

	// Il ne meurt pas : le Pyroblast le laisse a 1 point de vie, il s'effondre
	// (animation de mort, mort simulee) et son corps brule.
	void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
	{
		if (damage >= me->GetHealth())
			damage = me->GetHealth() - 1;
	}

	void SpellHit(WorldObject* /*caster*/, SpellInfo const* spellInfo) override
	{
		if (spellInfo->Id == SPELL_FIRE_BLAST)
			BurnDown();
	}

	// Le Trait de feu n'a pas de projectile : le serveur le fait toucher a
	// l'instant du lancer. Il prend feu tout de suite, mais ne s'effondre
	// qu'apres l'impact vu par le client.
	static constexpr Milliseconds BURN_FALL_DELAY = 700ms;

	void BurnDown()
	{
		if (_burned || !me->IsAlive())
			return;

		_burned = true;
		me->CombatStop(true);
		me->SetEmoteState(EMOTE_ONESHOT_NONE);
		me->CastSpell(me, SPELL_BURNING, true);
		_scheduler.Schedule(BURN_FALL_DELAY, [this](TaskContext /*task*/)
		{
			me->CastSpell(me, SPELL_FEIGN_DEATH, true);
            me->SetImmuneToAll(true);
		});
	}

	// La mort simulee (421412) et le feu durent indefiniment : Jaina le
	// releve a chaque nouvelle intro, sinon il n'est plus une cible valide
	// (SPELL_FAILED_BAD_TARGETS) pour le joueur suivant.
	void StandUp()
	{
		_scheduler.CancelAll();
		me->RemoveAurasDueToSpell(SPELL_FEIGN_DEATH);
		me->RemoveAurasDueToSpell(SPELL_BURNING);
		me->SetStandState(UNIT_STAND_STATE_STAND);
		me->SetEmoteState(EMOTE_STATE_WADRUNKSTAND);
		me->SetFullHealth();
		_burned = false;
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

private:
	bool _burned = false;
	TaskScheduler _scheduler;
};

// =========================================================================
// npc_jaina_fray_isle - Jaina sur l'ile de Fray (500064)
// =========================================================================
// Escortee (CustomAI, mage a distance). Elle attend sur la plage sud ; un
// joueur avec la quete choisit « Je viens avec vous » dans son menu : elle
// accepte qu'il la suive, abat le pirate qui l'interpelle (500076), puis suit
// le chemin 5000640 (waypoint_path) a travers le camp des pirates de
// Mers-du-Sud. Le chemin reprend seul apres chaque combat (il reste sous la
// poursuite dans le MotionMaster) ; elle disparait si le joueur s'eloigne
// (elle reapparait au depart, temps de respawn du spawn).
//
// Au bout du chemin, la vague : conversation 60007 pour chaque joueur proche
// qui a la quete (Jaina, Thrall, Kalecgos) ; la scene elle-meme est jouee par
// conversation_fray_isle_tidal_wave, plus bas. Jaina canalise l'Iris, la vague
// (gameobject 1550022) se dresse au large ; Thrall arrive en marchant sur
// l'eau et la retient, Kalecgos apparait. Jaina cede, pleure a genoux, puis
// se teleporte : credit 500064, et les Thrall et Kalecgos de l'evenement
// laissent la place aux permanents (visibles quete terminee).
//
// Mage feu : Boule de feu, Trait de feu, Explosion pyrotechnique, Choc de
// flammes sur les groupes, et de temps en temps un Eclair de givre. Elle ne
// peut pas mourir.
struct npc_jaina_fray_isle : public CustomAI
{
	npc_jaina_fray_isle(Creature* creature) : CustomAI(creature, AI_Type::Distance)
	{
		// Elle suit son chemin entre les combats : pas d'errance en combat
		SetCanRandomMovement(false);
        me->SetImmuneToAll(true);
    }

	static constexpr uint32 GOSSIP_MENU_ESCORT  = 65015;
	static constexpr float  CAST_RANGE          = 20.0f;
	static constexpr float  FLAMESTRIKE_RANGE   = 8.0f;     // autour de sa cible
	static constexpr uint32 CONE_OF_COLD_COUNT  = 2;
	static constexpr uint32 MOVE_TO_HECKLER     = 1;
	static constexpr Milliseconds FIGHT_RECOVERY_TIME = 3s;    // Thrall projete -> reprise de la dispute

	// Poursuite : CustomAI la garde a cette distance de sa cible et la
	// rapproche si elle est trop loin
	float GetDistance() override { return CAST_RANGE; }

	// Intouchable (joueurs et PNJ) hors du trajet dans le camp : du Trait de
	// feu sur le pirate jusqu'a l'arrivee a la vague seulement.
	void Reset() override
	{
		CustomAI::Reset();
	}

	// CustomAI fait disparaitre ses invocations a chaque Reset : Thrall,
	// Kalecgos sont geres ici, pas par lui.
	void JustSummoned(Creature* /*summon*/) override { }

	bool OnGossipSelect(Player* player, uint32 menuId, uint32 /*gossipListId*/) override
	{
		if (menuId != GOSSIP_MENU_ESCORT)
			return false;

		CloseGossipMenuFor(player);
		if (!_introStarted && IsOnQuest(player) && !me->IsEngaged())
			StartIntro(player);
		return true;
	}

	void JustEngagedWith(Unit* who) override
	{
		DoCast(who, SPELL_FIREBALL);

		// scheduler de CustomAI : vide a chaque Reset, en pause pendant un sort
		scheduler
			.Schedule(4s, [this](TaskContext fireball)
			{
				DoCastVictim(SPELL_FIREBALL);
				fireball.Repeat(2500ms);
			})
			.Schedule(6s, [this](TaskContext fireBlast)
			{
				DoCastVictim(SPELL_FIRE_BLAST, true);
				fireBlast.Repeat(8s, 10s);
			})
			.Schedule(5s, [this](TaskContext cone_of_cold)
			{
				if (Unit* victim = me->GetVictim(); victim && CountEnemiesAround(victim) >= CONE_OF_COLD_COUNT)
				{
					DoCast(victim, SPELL_CONE_OF_COLD);
                    cone_of_cold.Repeat(10s, 14s);
				}
				else
                    cone_of_cold.Repeat(2s);
			})
			.Schedule(10s, [this](TaskContext frostbolt)
			{
				DoCastVictim(SPELL_FROSTBOLT);
				frostbolt.Repeat(15s, 20s);
			});
	}

	void KilledUnit(Unit* /*victim*/) override
	{
        if (roll_chance(15))
            TalkInCombat(SAY_JAINA_KILL, 45s);
	}

	void WaypointReached(uint32 waypointId, uint32 pathId) override
	{
		if (pathId != PATH_ESCORT || _waveStarted)
			return;

		WaypointPath const* path = sWaypointMgr->GetPath(PATH_ESCORT);
		if (!path || path->Nodes.empty() || waypointId != path->Nodes.back().Id)
			return;

		_waveStarted = true;
		StartWave();
	}

	// Arrivee pres du pirate de l'intro, s'il etait trop loin pour le sort
	void MovementInform(uint32 type, uint32 id) override
	{
		CustomAI::MovementInform(type, id);
		// POINT : elle a couru ; EFFECT : deja assez pres, elle s'est tournee
		if ((type == POINT_MOTION_TYPE || type == EFFECT_MOTION_TYPE) && id == MOVE_TO_HECKLER)
			BlastHeckler();
	}

	void UpdateAI(uint32 diff) override
	{
		_events.Update(diff);
		UpdateLeash(diff);

		CustomAI::UpdateAI(diff);
	}

private:
	// Trait de feu sur le pirate de l'intro, lance normalement (geste de
	// lancer visible). En cas d'echec, la raison va dans le journal du serveur.
	void BlastHeckler()
	{
        me->SetImmuneToAll(false);
        Creature* pirate = ObjectAccessor::GetCreature(*me, _heckler);
		if (!pirate || !pirate->IsAlive())
			return;

		me->SetFacingToObject(pirate);
		me->CastSpell(pirate, SPELL_FIRE_BLAST, false);
	}

	// Fin de l'escorte si le joueur meurt ou se deconnecte : elle
	// reapparait a son point de depart. S'il s'eloigne, elle continue.
	void UpdateLeash(uint32 diff)
	{
		if (_escortPlayer.IsEmpty() || _waveStarted)
			return;

		if (_leashTimer > diff)
		{
			_leashTimer -= diff;
			return;
		}
		_leashTimer = 1000;

		Player* player = ObjectAccessor::GetPlayer(*me, _escortPlayer);
		if (!player || !player->IsAlive())
		{
			_escortPlayer.Clear();
			me->DespawnOrUnsummon(0s, Seconds(JAINA_RESPAWN_SECONDS));
		}
	}

	void StartIntro(Player* player)
	{
		_introStarted = true;
		me->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);
		me->SetFacingToObject(player);
		Talk(SAY_JAINA_START, player);

		ObjectGuid const playerGuid = player->GetGUID();
		Creature* heckler = me->FindNearestCreature(NPC_HECKLER, 30.0f);
		ObjectGuid const hecklerGuid = heckler ? heckler->GetGUID() : ObjectGuid::Empty;
		_heckler = hecklerGuid;
		if (heckler)
			if (npc_fray_isle_heckler* ai = CAST_AI(npc_fray_isle_heckler, heckler->AI()))
				ai->StandUp();

		// Le pirate l'interpelle ; elle l'abat d'une explosion pyrotechnique,
		// puis l'escorte commence.
		_events
			.Schedule(5s, [this, hecklerGuid](TaskContext /*task*/)
			{
				if (Creature* pirate = ObjectAccessor::GetCreature(*me, hecklerGuid))
				{
					pirate->SetFacingToObject(me);
					pirate->AI()->Talk(SAY_HECKLER, me);
				}
			})
			.Schedule(10s, [this, hecklerGuid](TaskContext /*task*/) // replique du pirate : 4,1 s
			{
				if (Creature* pirate = ObjectAccessor::GetCreature(*me, hecklerGuid))
				{
					Talk(SAY_JAINA_HECKLER, pirate);
					// Trop loin : elle s'approche, le sort part a l'arrivee
					if (!me->IsWithinDistInMap(pirate, CAST_RANGE) || !me->IsWithinLOSInMap(pirate))
						me->GetMotionMaster()->MoveCloserAndStop(MOVE_TO_HECKLER, pirate, CAST_RANGE - 5.0f, MovementWalkRunSpeedSelectionMode::ForceRun);
					else
						BlastHeckler();
				}
			})
			.Schedule(14s, [this, playerGuid](TaskContext /*task*/)
			{
				// Le joueur s'est deconnecte pendant l'intro : on attend le suivant
				Player* escorter = ObjectAccessor::GetPlayer(*me, playerGuid);
				if (!escorter)
				{
					_introStarted = false;
					me->ReplaceAllNpcFlags(UNIT_NPC_FLAG_GOSSIP);
					return;
				}
				_escortPlayer = playerGuid;
				me->GetMotionMaster()->MovePath(PATH_ESCORT, false, {}, {}, MovementWalkRunSpeedSelectionMode::ForceRun);
			});
	}

	// ---------------------------------------------------------------------
	// La vague (conversation 60007)
	// ---------------------------------------------------------------------
	void StartWave()
	{
		me->SetFacingTo(JainaWavePoint.GetOrientation());
		me->SetHomePosition(me->GetPosition());

		Creature* thrall = me->SummonCreature(NPC_THRALL_EVENT, ThrallSpawnPoint, TEMPSUMMON_MANUAL_DESPAWN);
		Creature* kalec = me->SummonCreature(NPC_KALECGOS, KalecgosWavePoint, TEMPSUMMON_MANUAL_DESPAWN);
		if (!thrall || !kalec)
		{
			me->DespawnOrUnsummon(0s, Seconds(JAINA_RESPAWN_SECONDS));
			return;
		}
		_thrall = thrall->GetGUID();
		_kalec = kalec->GetGUID();

		// Ils n'apparaissent qu'a leur entree ; Thrall marche sur l'eau
		thrall->SetVisible(false);
		thrall->SetWaterWalking(true);
		kalec->SetVisible(false);
		kalec->ReplaceAllNpcFlags(UNIT_NPC_FLAG_NONE);  // il ne rend la quete qu'apres la vague

		if (!StartWaveConversation(CONVERSATION_TIDAL_WAVE))
			EndWave();
	}

	// Une conversation par joueur (sous-titres dans sa langue) ; la premiere
	// joue la scene (conversation_fray_isle_tidal_wave). Pour la partie 2,
	// elle recoit la vague, le livre et l'Iris de la partie 1.
	bool StartWaveConversation(uint32 conversationId)
	{
		Creature* thrall = ObjectAccessor::GetCreature(*me, _thrall);
		Creature* kalec = ObjectAccessor::GetCreature(*me, _kalec);
		if (!thrall || !kalec)
			return false;

		Conversation* timing = nullptr;
		Map::PlayerList const& players = me->GetMap()->GetPlayers();
		for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
		{
			Player* player = itr->GetSource();
			if (!player || !IsOnQuest(player) || !me->IsWithinDistInMap(player, WAVE_RANGE))
				continue;

			Conversation* conversation = Conversation::CreateConversation(conversationId, me, *me, player->GetGUID(), nullptr, false);
			if (!conversation)
				continue;

			conversation->AddActor(0, 0, me->GetGUID());
			conversation->AddActor(0, 1, thrall->GetGUID());
			conversation->AddActor(0, 2, kalec->GetGUID());
			if (!conversation->Start())
			{
				delete conversation;
				continue;
			}

			if (std::find(_witnesses.begin(), _witnesses.end(), player->GetGUID()) == _witnesses.end())
				_witnesses.push_back(player->GetGUID());
			if (!timing)
			{
				timing = conversation;
				conversation->AI()->SetGUID(_sceneWave, GUID_WAVE);
				conversation->AI()->SetGUID(_sceneBook, GUID_BOOK);
				conversation->AI()->SetGUID(_sceneIris, GUID_IRIS);
				conversation->AI()->DoAction(ACTION_WAVE_LEAD);
				PlayConversationEmotes(conversation);
			}
		}

		return timing != nullptr;
	}

	// Vague, livre et Iris, gardes entre les deux parties de la conversation
	void SetGUID(ObjectGuid const& guid, int32 id) override
	{
		switch (id)
		{
			case GUID_WAVE: _sceneWave = guid; break;
			case GUID_BOOK: _sceneBook = guid; break;
			case GUID_IRIS: _sceneIris = guid; break;
			default: break;
		}
	}

	// ---------------------------------------------------------------------
	// Combat contre Thrall, entre les deux parties (roman, ch. 25) : elle
	// lache l'Iris (qui garde la vague dressee) et l'attaque ; a 20 % de vie,
	// au premier sort qui le touche, il est projete en arriere. Elle reprend
	// alors l'Iris et la dispute continue (partie 2).
	// ---------------------------------------------------------------------
	void StartFight()
	{
		Creature* thrall = ObjectAccessor::GetCreature(*me, _thrall);
		if (!thrall)
		{
			ResumeWave();
			return;
		}

		_fighting = true;
		me->InterruptNonMeleeSpells(true);
		me->RemoveAurasDueToSpell(SPELL_IRIS_CHANNEL);
		me->SetEmoteState(EMOTE_ONESHOT_NONE);
		me->SetImmuneToAll(false);
		thrall->AI()->DoAction(ACTION_THRALL_FIGHT);
		AttackStart(thrall);
		if (me->GetVictim() != thrall)
			TC_LOG_ERROR("scripts", "npc_jaina_fray_isle: impossible d'attaquer Thrall {} (faction {}, immunite PNJ {})",
				thrall->GetGUID().ToString(), thrall->GetFaction(), thrall->IsImmuneToNPC());
	}

	// Thrall projete : elle revient a l'Iris et reprend la canalisation
	void EndFight()
	{
		if (!_fighting)
			return;

		_fighting = false;
		scheduler.CancelAll();
		me->GetMotionMaster()->MovePoint(0, JainaWavePoint, true, JainaWavePoint.GetOrientation(), {}, MovementWalkRunSpeedSelectionMode::ForceWalk);

		_events.Schedule(FIGHT_RECOVERY_TIME, [this](TaskContext /*task*/)
		{
			ResumeWave();
		});
	}

	void ResumeWave()
	{
		me->SetFacingTo(JainaWavePoint.GetOrientation());
		me->CastSpell(me, SPELL_IRIS_CHANNEL, true);
		me->SetEmoteState(EMOTE_STATE_SPELL_CHANNEL_DIRECTED_NOSOUND);
		if (!StartWaveConversation(CONVERSATION_TIDAL_WAVE_2))
			DoAction(ACTION_WAVE_SCENE_OVER);
	}

	// Thrall ne doit pas la tuer pendant le combat
	void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
	{
		if (damage >= me->GetHealth())
			damage = me->GetHealth() - 1;
	}

	// Fin de la scene (conversation meneuse retiree) : elle se releve et
	// s'en va seule, puis credit.
	void DoAction(int32 action) override
	{
		if (action == ACTION_WAVE_FIGHT)
		{
			StartFight();
			return;
		}
		if (action == ACTION_THRALL_THROWN)
		{
			EndFight();
			return;
		}
		if (action != ACTION_WAVE_SCENE_OVER || _waveEnding)
			return;

		// Thrall est parti : credit, et la Jaina et le Kalecgos de
		// l'evenement laissent la place aux permanents (outro au rendu)
		_waveEnding = true;
		EndWave();
	}

	// Credit aux temoins ; Kalecgos et Jaina restent pour le rendu de la
	// quete et l'outro (npc_kalecgos_fray_isle), puis Jaina reapparait au
	// depart de l'escorte.
	void EndWave()
	{
		for (ObjectGuid const& guid : _witnesses)
			if (Player* player = ObjectAccessor::GetPlayer(*me, guid))
			{
				if (IsOnQuest(player))
					player->KilledMonsterCredit(NPC_JAINA_PROUDMOORE);
			}

		// Filet : le ciel d'orage reste sur la zone (jusqu'au redemarrage) si
		// la conversation n'a pas pu le retirer
		me->GetMap()->SetZoneOverrideLight(me->GetZoneId(), LIGHT_MAP_DEFAULT, 0, 5s);

		// Thrall est encore en route sur son loup : il disparait en arrivant
		// (MovementInform), au plus tard dans 30 s
		if (Creature* thrall = ObjectAccessor::GetCreature(*me, _thrall))
			thrall->DespawnOrUnsummon(THRALL_LEAVE_MAX_TIME);

		Creature* kalec = ObjectAccessor::GetCreature(*me, _kalec);
		if (!kalec)
		{
			me->DespawnOrUnsummon(0s, Seconds(JAINA_RESPAWN_SECONDS));
			return;
		}

		kalec->ReplaceAllNpcFlags(UNIT_NPC_FLAG_QUESTGIVER);
		kalec->DespawnOrUnsummon(AFTERMATH_DURATION);
		me->DespawnOrUnsummon(AFTERMATH_DURATION, Seconds(JAINA_RESPAWN_SECONDS));
	}

	uint32 CountEnemiesAround(Unit* center) const
	{
		uint32 count = 0;
		for (auto const& [guid, ref] : me->GetCombatManager().GetPvECombatRefs())
			if (Unit* enemy = ref->GetOther(me); enemy && enemy->IsWithinDist(center, FLAMESTRIKE_RANGE))
				++count;
		return count;
	}

	TaskScheduler _events;      // intro, vague, repliques (hors combat)
	GuidVector _witnesses;      // joueurs qui suivent la vague
	ObjectGuid _thrall;
	ObjectGuid _kalec;
	ObjectGuid _heckler;
	ObjectGuid _escortPlayer;   // joueur escorte, pendant le trajet
	uint32 _leashTimer = 0;
	bool _introStarted = false;
	bool _waveStarted = false;
	bool _waveEnding = false;
	bool _fighting = false;
	ObjectGuid _sceneWave;
	ObjectGuid _sceneBook;
	ObjectGuid _sceneIris;
};


// =========================================================================
// npc_fray_isle_pirate - Pirates de Mers-du-Sud (500068-500075)
// =========================================================================
// Remplace leur SmartAI. Ils voient Jaina arriver et lui tombent dessus (le
// rayon d'aggro normal, calcule sur l'ecart de niveau, est minuscule face a
// elle), et appellent les pirates voisins. Ceux qui ont un fusil (arme a
// distance equipee) restent a portee de tir ; fusil en main et posture « pret »
// de fusilier : creature_template_combat_stance (aura 227773) ; ils fuient chercher de l'aide
// sous 15 % de vie, comme dans leur SmartAI d'origine.
struct npc_fray_isle_pirate : public ScriptedAI
{
	npc_fray_isle_pirate(Creature* creature) : ScriptedAI(creature),
		_gunner(creature->GetVirtualItemId(2) != 0) { }

	static constexpr float JAINA_AGGRO_RANGE    = 25.0f;
	static constexpr float GUN_RANGE            = 20.0f;
	static constexpr float CALL_FOR_HELP_RANGE  = 12.0f;
	static constexpr float POISON_RANGE         = 5.0f;
	static constexpr float FLEE_HEALTH_PCT      = 15.0f;

	void Reset() override
	{
		_scheduler.CancelAll();
		_fled = false;
	}

	// Jaina n'est une cible qu'une fois l'escorte lancee : a son point de
	// depart, un fusilier est a 20 m d'elle.
	// Elle n'est attaquable (plus immunisee aux PNJ) que pendant le trajet
	static bool IsEscorting(Unit* jaina)
	{
		return !jaina->IsImmuneToNPC();
	}

	void MoveInLineOfSight(Unit* who) override
	{
		if (!me->IsEngaged() && who->GetEntry() == NPC_JAINA_PROUDMOORE && who->IsAlive()
			&& me->IsWithinDistInMap(who, JAINA_AGGRO_RANGE) && IsEscorting(who) && me->IsValidAttackTarget(who))
		{
			AttackStart(who);
			return;
		}

		ScriptedAI::MoveInLineOfSight(who);
	}

	void AttackStart(Unit* who) override
	{
		if (!_gunner)
		{
			ScriptedAI::AttackStart(who);
			return;
		}

		// Fusilier : il tire de loin et ne frappe que si on le colle. Sans
		// attaque de melee, le client garde sa posture de tir (aura 227773 :
		// Stand -> ReadyRifle) ; en melee il prendrait la posture Ready1H.
		if (who && me->Attack(who, me->IsWithinMeleeRange(who)))
			me->GetMotionMaster()->MoveChase(who, ChaseRange(GUN_RANGE));
	}

	void JustEngagedWith(Unit* /*who*/) override
	{
		me->SetStandState(UNIT_STAND_STATE_STAND);
		me->CallForHelp(CALL_FOR_HELP_RANGE);

		// Fusil en main et posture : creature_template_combat_stance (aura 227773)
		if (_gunner)
		{
			_scheduler.Schedule(0s, [this](TaskContext shoot)
			{
				DoCastVictim(SPELL_PIRATE_SHOOT);
				shoot.Repeat(2300ms, 3900ms);
			});
		}

		switch (me->GetEntry())
		{
			case NPC_SOUTHSEA_CUTTHROAT:
				_scheduler
					.Schedule(1s, [this](TaskContext poison)
					{
						if (Unit* victim = me->GetVictim(); victim && me->IsWithinDistInMap(victim, POISON_RANGE))
						{
							DoCast(victim, SPELL_PIRATE_POISON);
							poison.Repeat(25s, 28s);
						}
						else
							poison.Repeat(1s);
					})
					.Schedule(2s, 4500ms, [this](TaskContext slice)
					{
						DoCastVictim(SPELL_SWASHBUCKLING_SLICE);
						slice.Repeat(14s, 16s);
					});
				break;
			case NPC_GLOMP:
				_scheduler.Schedule(4s, 4500ms, [this](TaskContext knockdown)
				{
					DoCastVictim(SPELL_KNOCKDOWN);
					knockdown.Repeat(15s, 21s);
				});
				break;
			default:
				break;
		}
	}

	void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* /*spellInfo*/) override
	{
		if (_gunner && !_fled && me->HealthBelowPctDamaged(FLEE_HEALTH_PCT, damage))
		{
			_fled = true;
			me->DoFleeToGetAssistance();
		}
	}

	void UpdateAI(uint32 diff) override
	{
		if (!UpdateVictim())
		{
			// MoveInLineOfSight n'est pas fiable entre deux PNJ (notifications de
			// deplacement espacees, ligne de vue de la map 5004) : on cherche
			// Jaina nous-memes, une fois par seconde
			if (_searchTimer <= diff)
			{
				_searchTimer = 1000;
				if (Creature* jaina = me->FindNearestCreature(NPC_JAINA_PROUDMOORE, JAINA_AGGRO_RANGE))
					if (IsEscorting(jaina) && me->IsValidAttackTarget(jaina))
						AttackStart(jaina);
			}
			else
				_searchTimer -= diff;
			return;
		}

		// Fusilier : melee seulement au contact (voir AttackStart)
		if (_gunner)
			if (Unit* victim = me->GetVictim())
				if (me->IsWithinMeleeRange(victim) != me->HasUnitState(UNIT_STATE_MELEE_ATTACKING))
					me->Attack(victim, me->IsWithinMeleeRange(victim));

		if (me->HasUnitState(UNIT_STATE_CASTING))
			return;

		_scheduler.Update(diff);
	}

private:
	TaskScheduler _scheduler;
	bool const _gunner;
	bool _fled = false;
	uint32 _searchTimer = 0;
};

// =========================================================================
// quest_tide_of_vengeance - La maree de la vengeance (500006)
// =========================================================================
// Portails (aux portes de Theramore, sur l'ile), Jaina, Kalecgos et Thrall
// dependent de l'etat de la quete (conditions de visibilite), qui n'est pas
// reevalue seul.
class quest_tide_of_vengeance : public QuestScript
{
public:
	quest_tide_of_vengeance() : QuestScript("quest_tide_of_vengeance") { }

	void OnQuestStatusChange(Player* player, Quest const* /*quest*/, QuestStatus /*oldStatus*/, QuestStatus /*newStatus*/) override
	{
		player->UpdateObjectVisibility();
	}
};
// =========================================================================
// npc_thrall_fray_isle_wave - Thrall de la vague (500067)
// =========================================================================
// Invoque par Jaina, il suit la scene de la vague. Entre les deux parties de
// la conversation, il se bat contre elle (ACTION_THRALL_FIGHT) : combat
// court (chaque sort de Jaina lui retire au moins 18 % de vie). A 20 %, le
// premier sort qui le touche le projette en arriere (animation CustomSpell03,
// recul rapide), comme dans le roman ; il previent Jaina
// (ACTION_THRALL_THROWN) et revient tenir la vague. Il ne meurt pas, et les
// joueurs ne peuvent pas l'attaquer.
struct npc_thrall_fray_isle_wave : public ScriptedAI
{
	npc_thrall_fray_isle_wave(Creature* creature) : ScriptedAI(creature) { }

	// Arrive au bout de son depart sur le loup (adieux) : il disparait
	void MovementInform(uint32 type, uint32 id) override
	{
		if (type == POINT_MOTION_TYPE && id == MOVE_THRALL_LEAVE)
			me->DespawnOrUnsummon();
	}

	static constexpr float  CAST_RANGE          = 20.0f;
	static constexpr uint32 MIN_DAMAGE_PCT      = 18;       // combat court
	static constexpr uint32 THROW_HEALTH_PCT    = 20;
	static constexpr float  THROW_DISTANCE      = 14.0f;
	static constexpr float  THROW_SPEED         = 24.0f;
	static constexpr Milliseconds FIGHT_MAX_TIME = 30s;     // filet : projete de toute facon
	static constexpr Milliseconds THROW_RECOVERY_TIME = 2s; // recul, puis Jaina reprend la scene
	static constexpr uint32 MOVE_THROWN         = 10;

	// La scene le deplace : pas de retour au point d'apparition
	void EnterEvadeMode(EvadeReason /*why*/) override { }

	void DoAction(int32 action) override
	{
		if (action == ACTION_THRALL_FIGHT)
			StartFight();
	}

	void StartFight()
	{
		Unit* jaina = me->ToTempSummon() ? me->ToTempSummon()->GetSummonerUnit() : nullptr;
		if (!jaina)
			return;

		_jaina = jaina->GetGUID();
		_faction = me->GetFaction();
		_fighting = true;
		_thrown = false;
		me->SetFullHealth();
		me->SetFaction(FACTION_THRALL_FIGHT);
		me->SetImmuneToNPC(false);  // toujours immunise aux joueurs
		AttackStart(jaina);

		_scheduler
			.Schedule(2s, [this](TaskContext bolt)
			{
				DoCastVictim(SPELL_THRALL_LIGHTNING_BOLT);
				bolt.Repeat(3s);
			})
			.Schedule(5s, [this](TaskContext shock)
			{
				DoCastVictim(SPELL_THRALL_FROST_SHOCK);
				shock.Repeat(9s, 12s);
			})
			.Schedule(7s, [this](TaskContext lava)
			{
				DoCastVictim(SPELL_THRALL_LAVA_BURST);
				lava.Repeat(10s, 13s);
			})
			.Schedule(FIGHT_MAX_TIME, [this](TaskContext /*task*/)
			{
				Throw();
			});
	}

	// Chaman a distance, comme Jaina
	void AttackStart(Unit* who) override
	{
		if (who && me->Attack(who, false))
			me->GetMotionMaster()->MoveChase(who, ChaseRange(CAST_RANGE));
	}

	void DamageTaken(Unit* /*attacker*/, uint32& damage, DamageEffectType /*damageType*/, SpellInfo const* spellInfo) override
	{
		if (!_fighting || _thrown)
		{
			damage = 0;
			return;
		}

		damage = std::max(damage, uint32(me->CountPctFromMaxHealth(MIN_DAMAGE_PCT)));

		// Jamais sous 20 % : a ce seuil, un sort le projette
		uint64 const floor = me->CountPctFromMaxHealth(THROW_HEALTH_PCT);
		if (me->GetHealth() <= floor + damage)
		{
			damage = me->GetHealth() > floor ? uint32(me->GetHealth() - floor) : 0;
			if (spellInfo)
				Throw();
		}
	}

	// Projete en arriere, loin de Jaina : animation CustomSpell03 et recul
	// rapide (il marche sur l'eau, il peut finir au large)
	void Throw()
	{
		if (_thrown)
			return;

		_thrown = true;
		_fighting = false;
		_scheduler.CancelAll();
		me->InterruptNonMeleeSpells(true);
		me->CombatStop(true);
		me->SetFaction(_faction);
		me->SetImmuneToNPC(true);

		Unit* jaina = ObjectAccessor::GetUnit(*me, _jaina);
		float const angle = jaina ? jaina->GetAbsoluteAngle(me) : me->GetOrientation() + float(M_PI);
		float const x = me->GetPositionX() + THROW_DISTANCE * std::cos(angle);
		float const y = me->GetPositionY() + THROW_DISTANCE * std::sin(angle);
		float const z = me->GetMap()->GetWaterOrGroundLevel(me->GetPhaseShift(), x, y, MAX_HEIGHT);

		// Jaina cesse de tirer tout de suite : un sort de plus le remettrait
		// en combat et sa poursuite remplacerait le recul
		me->AttackStop();
		me->GetThreatManager().ClearAllThreat();
		if (jaina)
		{
			jaina->AttackStop();
			jaina->InterruptNonMeleeSpells(false);
		}

		// Hors de DamageTaken (le sort qui le touche n'a pas fini son effet) :
		// recul a la mise a jour suivante
		Position const dest(x, y, z);
		_scheduler.Schedule(0s, [this, dest](TaskContext /*task*/)
		{
			Unit* jaina = ObjectAccessor::GetUnit(*me, _jaina);
			// Un sort est encore en cours a ce moment (constate en jeu) : on
			// l'interrompt ici aussi, et on le nomme dans le journal
			uint32 const genericSpell = me->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? me->GetCurrentSpell(CURRENT_GENERIC_SPELL)->GetSpellInfo()->Id : 0;
			uint32 const channeledSpell = me->GetCurrentSpell(CURRENT_CHANNELED_SPELL) ? me->GetCurrentSpell(CURRENT_CHANNELED_SPELL)->GetSpellInfo()->Id : 0;
			if (genericSpell || channeledSpell)
				TC_LOG_ERROR("scripts", "npc_thrall_fray_isle_wave: sort en cours au recul (sort {}, canalise {}), interrompu",
					genericSpell, channeledSpell);
			me->InterruptNonMeleeSpells(true);
			me->RemoveAurasWithMechanic((UI64LIT(1) << MECHANIC_ROOT) | (UI64LIT(1) << MECHANIC_SNARE) | (UI64LIT(1) << MECHANIC_STUN));
			// Spline lance directement : MoveBackward refuse de partir tant qu'un
			// sort empeche de bouger, et un sort restait en cours malgre
			// l'interruption (constate en jeu)
			if (me->IsMovementPreventedByCasting())
			{
				Spell const* blocking = me->GetCurrentSpell(CURRENT_GENERIC_SPELL) ? me->GetCurrentSpell(CURRENT_GENERIC_SPELL) : me->GetCurrentSpell(CURRENT_CHANNELED_SPELL);
				TC_LOG_ERROR("scripts", "npc_thrall_fray_isle_wave: sort {} toujours en cours au recul (etat {}), recul force",
					blocking ? blocking->GetSpellInfo()->Id : 0, blocking ? uint32(blocking->getState()) : 0);
			}
			me->GetMotionMaster()->Clear();
			// Face a Jaina pendant tout le recul
			float const facing = jaina ? me->GetAbsoluteAngle(jaina) : me->GetOrientation();
			me->GetMotionMaster()->LaunchMoveSpline([dest, facing](Movement::MoveSplineInit& init)
			{
				init.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), false);
				init.SetBackward();
				init.SetWalk(false);
				init.SetVelocity(THROW_SPEED);
				init.SetFacing(facing);
			}, MOVE_THROWN, MOTION_PRIORITY_HIGHEST, POINT_MOTION_TYPE);
			if (me->movespline->Finalized())
				TC_LOG_ERROR("scripts", "npc_thrall_fray_isle_wave: recul refuse (distance {:.1f})", me->GetExactDist2d(dest));

			// Animation de projection pendant le recul (envoyee avant le
			// mouvement, le client ne la jouait qu'a l'arrivee), puis il reste
			// a genoux la ou il est tombe
			me->HandleEmoteCommand(EMOTE_ONESHOT_CUSTOM_SPELL_03);
			Milliseconds const fall(me->movespline->Finalized() ? 0 : me->movespline->Duration());
			_scheduler.Schedule(fall, [this](TaskContext /*task*/)
			{
				me->SetEmoteState(EMOTE_STATE_KNEEL);
			});
		});

		// Il previent Jaina (delai fixe : la scene repart meme si le recul a
		// ete interrompu). Il reste a genoux : il ne retourne vers la vague
		// qu'au debut de la partie 2 (conversation_fray_isle_tidal_wave).
		_scheduler.Schedule(THROW_RECOVERY_TIME, [this](TaskContext /*task*/)
		{
			if (Creature* jaina = ObjectAccessor::GetCreature(*me, _jaina))
				jaina->AI()->DoAction(ACTION_THRALL_THROWN);
		});
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);

		if (_fighting)
			UpdateVictim();
	}

private:
	TaskScheduler _scheduler;
	ObjectGuid _jaina;
	uint32 _faction = 0;
	bool _fighting = false;
	bool _thrown = false;
};

// =========================================================================
// npc_kalecgos_fray_isle - Kalecgos (500065), invoque par Jaina pour la
// vague, puis rend la quete
// =========================================================================
// Au rendu de la quete 500006, outro du roman (fin du ch. 25) dans la
// Quelques pas en arriere en marchant, en gardant l'orientation `facing`
// (spline directe : MoveBackward refuse tant qu'un sort est en cours).
// Renvoie la duree du trajet.
static Milliseconds StepBack(Creature* who, Position const& dest, float facing, uint32 pointId)
{
	who->GetMotionMaster()->Clear();
	who->GetMotionMaster()->LaunchMoveSpline([dest, facing](Movement::MoveSplineInit& init)
	{
		init.MoveTo(dest.GetPositionX(), dest.GetPositionY(), dest.GetPositionZ(), false);
		init.SetBackward();
		init.SetWalk(true);
		init.SetFacing(facing);
	}, pointId, MOTION_PRIORITY_NORMAL, POINT_MOTION_TYPE);
	return who->movespline->Finalized() ? 0ms : Milliseconds(who->movespline->Duration());
}

// conversation 60009 avec Jaina (500064) : « Et vous, Kalecgos ? ». Puis il
// lance sa transformation (il devient invisible), le dragon vehicule
// (500079) apparait a sa place, Jaina monte sur son dos et ils s'envolent
// vers Orgrimmar. Jaina reapparait ensuite au depart de l'escorte.
struct npc_kalecgos_fray_isle : public ScriptedAI
{
	npc_kalecgos_fray_isle(Creature* creature) : ScriptedAI(creature) { }

	static constexpr float  JAINA_RANGE         = 40.0f;
	static constexpr Milliseconds TRANSFORM_DELAY = 500ms;  // apres le recul de Jaina
	static constexpr uint32 MOVE_JAINA_STEP_BACK  = 20;
	static constexpr Milliseconds BOARD_DELAY     = 1500ms; // le dragon apparait, puis Jaina monte
	static constexpr Milliseconds TAKEOFF_DELAY   = 3500ms;
	static constexpr Milliseconds FLIGHT_DELAY    = 8000ms; // decollage : ~32 m a 8 m/s
	static constexpr Milliseconds GONE_DELAY      = 16500ms;
	static constexpr float  TAKEOFF_SPEED       = 8.0f;
	static constexpr float  FLIGHT_SPEED        = 24.0f;

	void Reset() override
	{
		_scheduler.CancelAll();
		_outro = false;
	}

	void OnQuestReward(Player* player, Quest const* quest, LootItemType /*type*/, uint32 /*opt*/) override
	{
		if (quest->GetQuestId() != QUEST_TIDE_OF_VENGEANCE || _outro)
			return;

		Creature* jaina = me->FindNearestCreature(NPC_JAINA_PROUDMOORE, JAINA_RANGE);
		if (!jaina)
			return;

		Conversation* conversation = Conversation::CreateConversation(CONVERSATION_OUTRO, me, *me, player->GetGUID(), nullptr, false);
		if (!conversation)
			return;

		conversation->AddActor(0, 0, jaina->GetGUID());
		conversation->AddActor(0, 1, me->GetGUID());
		if (!conversation->Start())
		{
			delete conversation;
			return;
		}
		PlayConversationEmotes(conversation);

		_outro = true;
		_jaina = jaina->GetGUID();
		// Ils se tournent l'un vers l'autre
		jaina->SetFacingToObject(me);
		me->SetFacingToObject(jaina);

		Milliseconds const end = conversation->GetLastLineEndTime(conversation->GetPrivateObjectOwnerLocale());
		_scheduler.Schedule(end, [this](TaskContext /*task*/)
		{
			// Jaina recule pour laisser la place au dragon, puis Kalecgos se
			// transforme
			Milliseconds back = 0ms;
			if (Creature* jaina = ObjectAccessor::GetCreature(*me, _jaina))
				back = StepBack(jaina, JainaOutroPoint, jaina->GetAbsoluteAngle(me), MOVE_JAINA_STEP_BACK);
			ScheduleDeparture(back);
		});
	}

	// Transformation, monte de Jaina et envol, `start` apres la fin du dialogue
	void ScheduleDeparture(Milliseconds start)
	{
		_scheduler
			.Schedule(start + TRANSFORM_DELAY, [this](TaskContext /*task*/)
			{
				// Il devient invisible (transformation) ; le dragon prend sa place
				me->CastSpell(me, SPELL_KALECGOS_TRANSFORM, true);
				if (Creature* dragon = me->SummonCreature(NPC_KALECGOS_DRAGON, me->GetPosition(), TEMPSUMMON_MANUAL_DESPAWN))
				{
					_dragon = dragon->GetGUID();
					dragon->SetImmuneToAll(true);
				}
			})
			.Schedule(start + TRANSFORM_DELAY + BOARD_DELAY, [this](TaskContext /*task*/)
			{
				if (Creature* jaina = ObjectAccessor::GetCreature(*me, _jaina))
					if (Creature* dragon = ObjectAccessor::GetCreature(*me, _dragon))
						jaina->EnterVehicle(dragon, 0);
			})
			.Schedule(start + TRANSFORM_DELAY + TAKEOFF_DELAY, [this](TaskContext /*task*/)
			{
				// Decollage avec la transition d'animation sol -> vol
				if (Creature* dragon = ObjectAccessor::GetCreature(*me, _dragon))
					dragon->GetMotionMaster()->MoveTakeoff(0, KalecgosTakeoffPoint, {}, TAKEOFF_SPEED);
			})
			.Schedule(start + TRANSFORM_DELAY + FLIGHT_DELAY, [this](TaskContext /*task*/)
			{
				// En vol : plus de gravite, il file vers Orgrimmar
				if (Creature* dragon = ObjectAccessor::GetCreature(*me, _dragon))
				{
					dragon->SetCanFly(true);
					dragon->SetDisableGravity(true);
					dragon->GetMotionMaster()->MovePoint(0, KalecgosFlightPoint, false, {}, FLIGHT_SPEED);
				}
			})
			.Schedule(start + TRANSFORM_DELAY + GONE_DELAY, [this](TaskContext /*task*/)
			{
				// Hors de vue : fin (ils ont ete invoques par la Jaina de l'evenement)
				if (Creature* jaina = ObjectAccessor::GetCreature(*me, _jaina))
				{
					jaina->ExitVehicle();
					jaina->DespawnOrUnsummon(0s, Seconds(JAINA_RESPAWN_SECONDS)); // retour au depart de l'escorte
				}
				if (Creature* dragon = ObjectAccessor::GetCreature(*me, _dragon))
					dragon->DespawnOrUnsummon();
				me->DespawnOrUnsummon();
			});
	}

	void UpdateAI(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

private:
	TaskScheduler _scheduler;
	ObjectGuid _jaina;
	ObjectGuid _dragon;
	bool _outro = false;
};

// =========================================================================
// conversation_fray_isle_tidal_wave - La vague (conversation 60007)
// =========================================================================
// Deux parties, comme dans le roman (ch. 25) : la dispute (60007), puis,
// apres le combat entre Jaina et Thrall, la suite jusqu'a ce qu'elle cede
// (60008). Jaina cree une conversation par temoin (sous-titres dans sa
// langue) ; la premiere, designee par Jaina (ACTION_WAVE_LEAD), joue la scene
// sur le minutage de ses lignes.
//   Partie 1 : musique d'orage (800195), ciel d'orage, vague qui grandit,
//     livre et Iris autour de Jaina, arrivee de Thrall. A la fin, elle passe
//     la vague, le livre et l'Iris a Jaina et lance le combat
//     (ACTION_WAVE_FIGHT).
//   Partie 2 : Jaina les lui repasse ; gestes de Thrall et Kalecgos, la vague
//     retombe. A la fin, tout disparait et Jaina s'en va
//     (ACTION_WAVE_SCENE_OVER).
// Quand elle se termine, elle rend la main a Jaina (ACTION_WAVE_SCENE_OVER),
// qui s'en va et donne le credit.
class conversation_fray_isle_tidal_wave : public ConversationAI
{
public:
	conversation_fray_isle_tidal_wave(Conversation* conversation) : ConversationAI(conversation) { }

	void DoAction(int32 action) override
	{
		if (action == ACTION_WAVE_LEAD)
			_lead = true;
	}

	void SetGUID(ObjectGuid const& guid, int32 id) override
	{
		switch (id)
		{
			case GUID_WAVE: _wave = guid; break;
			case GUID_BOOK: _book = guid; break;
			case GUID_IRIS: _iris = guid; break;
			default: break;
		}
	}

	void OnStart() override
	{
		if (!IsFirstPart())
			return;

		// Force orage et pluie
        if (Player* player = ObjectAccessor::GetPlayer(*conversation, conversation->GetPrivateObjectOwner()))
            player->SendDirectMessage(WorldPackets::Misc::Weather(WeatherState(WEATHER_TYPE_THUNDERS), 1.0f).Write());
	}

	void OnUpdate(uint32 diff) override
	{
		// Le meneur est designe juste apres Start() : la scene part a la
		// premiere mise a jour
		if (_lead && !_sceneStarted)
		{
			_sceneStarted = true;
			StartScene();
		}

		_scene.Update(diff);
		UpdateWaveScale(diff);
	}

	void OnRemove() override
	{
		if (!_sceneStarted)
			return;

		_scene.CancelAll();

		// Fin de la partie 1 : la vague reste dressee (le ciel d'orage aussi),
		// Jaina garde le livre et l'Iris et se bat contre Thrall
		if (IsFirstPart())
		{
			if (Creature* jaina = Jaina())
			{
				jaina->AI()->SetGUID(_wave, GUID_WAVE);
				jaina->AI()->SetGUID(_book, GUID_BOOK);
				jaina->AI()->SetGUID(_iris, GUID_IRIS);
				jaina->AI()->DoAction(ACTION_WAVE_FIGHT);
			}
			return;
		}

		StopStorm();
		for (ObjectGuid const& guid : { _wave, _book, _iris })
			if (GameObject* go = ObjectAccessor::GetGameObject(*conversation, guid))
				go->DespawnOrUnsummon();

		// Fin du dialogue : ils peuvent de nouveau se tourner
		for (Creature* actor : { Jaina(), Kalecgos() })
			if (actor)
			{
				actor->RemoveUnitFlag2(UNIT_FLAG2_CANNOT_TURN);
				actor->SetTarget(ObjectGuid::Empty);
			}

		if (Creature* jaina = Jaina())
			jaina->AI()->DoAction(ACTION_WAVE_SCENE_OVER);
	}

private:
	Creature* Jaina() const { return conversation->GetActorCreature(0); }
	Creature* Thrall() const { return conversation->GetActorCreature(1); }
	Creature* Kalecgos() const { return conversation->GetActorCreature(2); }
	bool IsFirstPart() const { return conversation->GetEntry() == CONVERSATION_TIDAL_WAVE; }

	// Geste cale sur le debut d'une ligne (decale de `offset`, pas avant 0) ;
	// ignore si la ligne n'est pas dans cette partie
	void AtLine(int32 lineId, Milliseconds offset, std::function<void()> action)
	{
		Milliseconds const* start = conversation->GetLineStartTime(conversation->GetPrivateObjectOwnerLocale(), lineId);
		if (!start)
			return;

		Milliseconds const when = *start + offset;
		_scene.Schedule(when > 0ms ? when : 0ms, [action = std::move(action)](TaskContext /*task*/) { action(); });
	}

	void StartScene()
	{
		if (IsFirstPart())
			StartFirstPart();
		else
			StartSecondPart();
	}

	void StartFirstPart()
	{
		// Jaina canalise l'Iris, bras tendus vers la mer : la vague se dresse.
		// Le livre d'Antonidas flotte a sa gauche, l'Iris reduite devant elle.
		if (Creature* jaina = Jaina())
		{
			jaina->CastSpell(jaina, SPELL_IRIS_CHANNEL, true);
			jaina->SetEmoteState(EMOTE_STATE_SPELL_CHANNEL_DIRECTED_NOSOUND);
			_book = SummonAround(jaina, GO_BOOK_OF_ANTONIDAS, BOOK_ANGLE, BOOK_DISTANCE, BOOK_HEIGHT, BOOK_FACING);
			_iris = SummonAround(jaina, GO_FOCUSING_IRIS, IRIS_ANGLE, IRIS_DISTANCE, IRIS_HEIGHT);
		}
		if (GameObject* wave = conversation->SummonGameObject(GO_TIDAL_WAVE, WavePoint, QuaternionData::fromEulerAnglesZYX(WavePoint.GetOrientation(), 0.0f, 0.0f), 10min, GO_SUMMON_TIMED_DESPAWN))
		{
			wave->SetVisibilityDistanceOverride(VisibilityDistanceType::Infinite);
			wave->SetObjectScale(WAVE_MIN_SCALE);
			_wave = wave->GetGUID();
			ScaleWave(WAVE_MIN_SCALE, WAVE_MAX_SCALE, WAVE_GROW_TIME);
		}
		StartStorm();

		// Thrall se montre au loin, sur l'eau...
		AtLine(LINE_JAINA_GARROSH, 0ms, [this]
		{
			if (Creature* thrall = Thrall())
				thrall->SetVisible(true);
		});
		// ... et accourt en criant.
		AtLine(LINE_THRALL_STOP, 0ms, [this]
		{
			if (Creature* thrall = Thrall())
				thrall->GetMotionMaster()->MovePoint(1, ThrallWavePoint, false, ThrallWavePoint.GetOrientation());
		});
		AtLine(LINE_THRALL_ELEMENTS, 0ms, [this]
		{
			if (Creature* thrall = Thrall())
				if (Creature* jaina = Jaina())
					thrall->SetFacingToObject(jaina);
		});
	}

	void StartSecondPart()
	{
		// Le ciel d'orage est encore la (partie 1) : on le retire a la fin
		_stormZone = conversation->GetZoneId();

		// Pendant tout le dialogue, Jaina et Kalecgos ne tournent pas : leurs
		// regards passent par la tete seule (champ Target). Retire a la fin
		// (OnRemove).
		for (Creature* actor : { Jaina(), Kalecgos() })
			if (actor)
				actor->SetUnitFlag2(UNIT_FLAG2_CANNOT_TURN);

		// Thrall se releve et revient en marchant tenir la vague pendant sa
		// replique (5,8 s, ~14 m)
		AtLine(LINE_THRALL_CHILDREN, 0ms, [this]
		{
			if (Creature* thrall = Thrall())
			{
				thrall->SetEmoteState(EMOTE_ONESHOT_NONE);
				thrall->GetMotionMaster()->MovePoint(MOVE_THRALL_BACK_TO_WAVE, ThrallWavePoint, true,
					ThrallWavePoint.GetOrientation(), {}, MovementWalkRunSpeedSelectionMode::ForceWalk);
			}
		});
		// La vague se libere : Thrall la retient, tourne vers elle.
		AtLine(LINE_JAINA_KINNDY, 0ms, [this]
		{
			if (Creature* thrall = Thrall())
			{
				thrall->CastSpell(thrall, SPELL_THRALL_CHANNEL, true);
				thrall->SetFacingTo(thrall->GetAbsoluteAngle(WavePoint));
			}
		});
		// Kalecgos apparait entre Jaina et la vague.
		AtLine(LINE_KALECGOS_IRIS, -1s, [this]
		{
			if (Creature* kalec = Kalecgos())
			{
				kalec->SetVisible(true);
				kalec->CastSpell(kalec, SPELL_TELEPORT_IN, true);
				if (Creature* jaina = Jaina())
					kalec->SetTarget(jaina->GetGUID());
			}
		});
		// « Un autre Arthas ? » : Jaina tombe a genoux, la main toujours sur
		// l'Iris, et se tait (silence apres la replique de Kalecgos).
		AtLine(LINE_JAINA_YOU_ARE_RIGHT, -4s, [this]
		{
			if (Creature* jaina = Jaina())
				jaina->SetEmoteState(EMOTE_STATE_KNEEL);
		});
		// « Vous avez raison » : elle lache l'Iris, se releve et recule de
		// quelques pas sans se retourner, le regard sur Kalecgos (souvenir
		// d'Antonidas), puis vers Thrall (roman, ch. 25) : Garrosh sera son
		// ennemi
		AtLine(LINE_JAINA_YOU_ARE_RIGHT, 0ms, [this]
		{
			if (Creature* jaina = Jaina())
			{
				jaina->InterruptNonMeleeSpells(true);
				jaina->RemoveAurasDueToSpell(SPELL_IRIS_CHANNEL);
				jaina->SetEmoteState(EMOTE_ONESHOT_NONE);
				StepBack(jaina, JainaRealizePoint, jaina->GetOrientation(), MOVE_JAINA_STEP_BACK);
				if (Creature* kalec = Kalecgos())
					jaina->SetTarget(kalec->GetGUID());
			}
		});
		AtLine(LINE_JAINA_ENEMY, ENEMY_LOOK_THRALL, [this]
		{
			if (Creature* jaina = Jaina())
				if (Creature* thrall = Thrall())
					jaina->SetTarget(thrall->GetGUID());
		});
		// « Je suis mon propre maitre » : la vague se brise et retombe dans la
		// mer (3,5 s de silence ensuite) ; Thrall cesse de la retenir.
		AtLine(LINE_JAINA_OWN_MASTER, 0ms, [this]
		{
			if (Creature* thrall = Thrall())
			{
				thrall->InterruptNonMeleeSpells(true);
				thrall->RemoveAurasDueToSpell(SPELL_THRALL_CHANNEL);
				if (Creature* jaina = Jaina())
					thrall->SetTarget(jaina->GetGUID());
			}
			ScaleWave(WAVE_MAX_SCALE, WAVE_MIN_SCALE, WAVE_FALL_TIME);
		});
		AtLine(LINE_THRALL_WARRIORS, -500ms, [this]
		{
			if (GameObject* wave = ObjectAccessor::GetGameObject(*conversation, _wave))
				wave->DespawnOrUnsummon();
		});

		// Adieux (fin du ch. 25). « Moi aussi » : Thrall s'incline, monte son
		// loup spectral et repart sur l'eau ; Jaina et Kalecgos le regardent.
		AtLine(LINE_JAINA_SO_DO_I, FAREWELL_MOUNT, [this]
		{
			if (Creature* thrall = Thrall())
				thrall->Mount(DISPLAY_THRALL_WOLF);
		});
		AtLine(LINE_JAINA_SO_DO_I, FAREWELL_LEAVE, [this]
		{
			if (Creature* thrall = Thrall())
				thrall->GetMotionMaster()->MovePoint(MOVE_THRALL_LEAVE, ThrallLeavePoint, true, {}, THRALL_WOLF_SPEED);
			// Plus de regard force : chacun regarde devant lui
			for (Creature* actor : { Jaina(), Kalecgos(), Thrall() })
				if (actor)
					actor->SetTarget(ObjectGuid::Empty);
		});
		// Hors de vue : il disparait (la conversation finit juste apres)
	}

	// Prise de conscience : regard vers Thrall pendant la deuxieme replique
	static constexpr Milliseconds ENEMY_LOOK_THRALL   = 2500ms; // « Garrosh ne peut etre que mon ennemi » : vers Thrall

	// Adieux, apres le debut de « Moi aussi » (3,3 s, puis 7 s de silence ;
	// Thrall s'est incline a la fin de sa replique, emote du BroadcastText)
	static constexpr Milliseconds FAREWELL_MOUNT    = 5500ms;
	static constexpr Milliseconds FAREWELL_LEAVE    = 6500ms;
	static constexpr float THRALL_WOLF_SPEED        = 14.0f;
	static constexpr uint32 MOVE_THRALL_BACK_TO_WAVE = 11;
	static constexpr uint32 MOVE_JAINA_STEP_BACK     = 20;

	// La vague grandit (et retombe) par son echelle : un gameobject ne se
	// deplace pas en douceur cote client, mais un changement d'echelle est
	// renvoye a chaque mise a jour. Interpolation lineaire, pas de 100 ms.
	static constexpr float WAVE_MIN_SCALE = 0.05f;
	static constexpr float WAVE_MAX_SCALE = 3.5f;
	static constexpr Milliseconds WAVE_GROW_TIME = 12s;
	static constexpr Milliseconds WAVE_FALL_TIME = 4s;
	static constexpr uint32 WAVE_SCALE_STEP = 100;

	void ScaleWave(float from, float to, Milliseconds duration)
	{
		_waveScaleFrom = from;
		_waveScaleTo = to;
		_waveScaleDuration = uint32(duration.count());
		_waveScaleElapsed = 0;
		_waveScaleStepTimer = 0;
	}

	void UpdateWaveScale(uint32 diff)
	{
		if (!_waveScaleDuration)
			return;

		_waveScaleElapsed = std::min(_waveScaleElapsed + diff, _waveScaleDuration);
		if (_waveScaleStepTimer > diff && _waveScaleElapsed < _waveScaleDuration)
		{
			_waveScaleStepTimer -= diff;
			return;
		}
		_waveScaleStepTimer = WAVE_SCALE_STEP;

		float const t = float(_waveScaleElapsed) / float(_waveScaleDuration);
		if (GameObject* wave = ObjectAccessor::GetGameObject(*conversation, _wave))
			wave->SetObjectScale(_waveScaleFrom + (_waveScaleTo - _waveScaleFrom) * t);

		if (_waveScaleElapsed >= _waveScaleDuration)
			_waveScaleDuration = 0;
	}

	// Livre et Iris autour de Jaina : angle par rapport a son regard (positif
	// a sa gauche), distance et hauteur au-dessus de ses pieds
	static constexpr float BOOK_ANGLE       = 1.0f;
	static constexpr float BOOK_DISTANCE    = 1.2f;
	static constexpr float BOOK_HEIGHT      = 1.3f;
	static constexpr float BOOK_FACING      = 4.162651f; // 4,352651 releve en jeu, Jaina face a 0,19
	static constexpr float IRIS_ANGLE       = -0.3f;
	static constexpr float IRIS_DISTANCE    = 1.8f;
	static constexpr float IRIS_HEIGHT      = 1.6f;

	// facing : orientation de l'objet par rapport au regard de Jaina
	ObjectGuid SummonAround(Creature* jaina, uint32 entry, float angle, float distance, float height, float facing = 0.0f)
	{
		float const o = jaina->GetOrientation() + angle;
		Position const pos(jaina->GetPositionX() + distance * std::cos(o), jaina->GetPositionY() + distance * std::sin(o),
			jaina->GetPositionZ() + height, Position::NormalizeOrientation(jaina->GetOrientation() + facing));
		GameObject* go = conversation->SummonGameObject(entry, pos, QuaternionData::fromEulerAnglesZYX(pos.GetOrientation(), 0.0f, 0.0f), 10min, GO_SUMMON_TIMED_DESPAWN);
		return go ? go->GetGUID() : ObjectGuid::Empty;
	}

	// Ciel d'orage de l'ile des Sirenes pour la zone, le temps de la vague
	void StartStorm()
	{
		_stormZone = conversation->GetZoneId();
		conversation->GetMap()->SetZoneOverrideLight(_stormZone, LIGHT_MAP_DEFAULT, LIGHT_STORM, 5s);
	}

	void StopStorm()
	{
		if (_stormZone)
		{
			conversation->GetMap()->SetZoneOverrideLight(_stormZone, LIGHT_MAP_DEFAULT, 0, 5s);
			_stormZone = 0;
		}
	}

	TaskScheduler _scene;       // gestes et vague, cales sur les lignes
	ObjectGuid _wave;
	ObjectGuid _book;
	ObjectGuid _iris;
	uint32 _stormZone = 0;
	bool _lead = false;
	bool _sceneStarted = false;
	float _waveScaleFrom = 1.0f;
	float _waveScaleTo = 1.0f;
	uint32 _waveScaleDuration = 0;
	uint32 _waveScaleElapsed = 0;
	uint32 _waveScaleStepTimer = 0;
};


void AddSC_npcs_fray_isle()
{
	RegisterCreatureAI(npc_jaina_fray_isle);
	RegisterCreatureAI(npc_fray_isle_heckler);
	RegisterCreatureAI(npc_fray_isle_pirate);
	RegisterCreatureAI(npc_thrall_fray_isle_wave);
	RegisterCreatureAI(npc_kalecgos_fray_isle);
	RegisterConversationAI(conversation_fray_isle_tidal_wave);
	new quest_tide_of_vengeance();
}
