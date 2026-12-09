/*
 * This file is part of the TrinityCore Project. See AUTHORS file for Copyright information
 *
 * This program is free software; you can redistribute it and/or modify it
 * under the terms of the GNU General Public License as published by the
 * Free Software Foundation; either version 2 of the License, or (at your
 * option) any later version.
 *
 * This program is distributed in the hope that it will be useful, but WITHOUT
 * ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
 * FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
 * more details.
 *
 * You should have received a copy of the GNU General Public License along
 * with this program. If not, see <http://www.gnu.org/licenses/>.
 */

/*
 * Scripts for spells with SPELLFAMILY_MAGE and SPELLFAMILY_GENERIC spells used by mage players.
 * Ordered alphabetically using scriptname.
 * Scriptnames of files in this file should be prefixed with "spell_mage_".
 */

#include "AreaTrigger.h"
#include "AreaTriggerAI.h"
#include "DB2Stores.h"
#include "GridNotifiers.h"
#include "MotionMaster.h"
#include "ObjectAccessor.h"
#include "PetDefines.h"
#include "Player.h"
#include "ScriptMgr.h"
#include "ScriptedCreature.h"
#include "SpellAuraEffects.h"
#include "SpellHistory.h"
#include "SpellMgr.h"
#include "SpellScript.h"
#include "TaskScheduler.h"
#include "TemporarySummon.h"
#include "advstd.h"

enum MageSpells
{
	SPELL_MAGE_ALEXSTRASZAS_FURY                 = 235870,
	SPELL_MAGE_ALTER_TIME_AURA                   = 110909,
	SPELL_MAGE_ALTER_TIME_VISUAL                 = 347402,
	SPELL_MAGE_ARCANE_ALTER_TIME_AURA            = 342246,
	SPELL_MAGE_ARCANE_BARRAGE_ENERGIZE           = 321529,
	SPELL_MAGE_ARCANE_BARRAGE_R3                 = 321526,
	SPELL_MAGE_ARCANE_BLAST                      = 30451,
	SPELL_MAGE_ARCANE_CHARGE                     = 36032,
	SPELL_MAGE_ARCANE_MAGE                       = 137021,
	SPELL_MAGE_ARCANE_MISSILES                   = 5143,
	SPELL_MAGE_ARCANE_MISSILES_DAMAGE            = 7268,
	SPELL_MAGE_ARCANE_SALVO                      = 1242974,
	SPELL_MAGE_ARCANE_SALVO_TALENT               = 384452,
	SPELL_MAGE_BLAZING_BARRIER_TRIGGER           = 235314,
	SPELL_MAGE_BLINK                             = 1953,
	SPELL_MAGE_BLIZZARD_DAMAGE                   = 190357,
	SPELL_MAGE_BLIZZARD_SLOW                     = 12486,
	SPELL_MAGE_CAUTERIZE_DOT                     = 87023,
	SPELL_MAGE_CAUTERIZED                        = 87024,
	SPELL_MAGE_CHILLED                           = 205708,
	SPELL_MAGE_CLEARCASTING_BUFF                 = 263725,
	SPELL_MAGE_COMET_STORM_DAMAGE                = 153596,
	SPELL_MAGE_COMET_STORM_VISUAL                = 228601,
	SPELL_MAGE_CONE_OF_COLD                      = 120,
	SPELL_MAGE_CONE_OF_COLD_SLOW                 = 212792,
	SPELL_MAGE_CONJURE_REFRESHMENT               = 116136,
	SPELL_MAGE_CONJURE_REFRESHMENT_TABLE         = 167145,
	SPELL_MAGE_DRAGONS_BREATH                    = 31661,
	SPELL_MAGE_DRAGONHAWK_FORM                   = 32818,
	SPELL_MAGE_ETHEREAL_BLINK                    = 410939,
	SPELL_MAGE_EVERWARM_SOCKS                    = 320913,
	SPELL_MAGE_FEEL_THE_BURN                     = 383391,
	SPELL_MAGE_FIERY_RUSH_AURA                   = 383637,
	SPELL_MAGE_FINGERS_OF_FROST                  = 44544,
	SPELL_MAGE_FIRE_BLAST                        = 108853,
	SPELL_MAGE_FIRESTARTER                       = 205026,
	SPELL_MAGE_FLAMESTRIKE                       = 2120,
	SPELL_MAGE_FLAME_ACCELERANT                  = 453283,
	SPELL_MAGE_FLAME_PATCH_AREATRIGGER           = 205470,
	SPELL_MAGE_FLAME_PATCH_DAMAGE                = 205472,
	SPELL_MAGE_FLAME_PATCH_TALENT                = 205037,
	SPELL_MAGE_FLURRY_TRIGGERED_DAMAGE           = 228596,
	SPELL_MAGE_FRENETIC_SPEED                    = 236060,
    SPELL_MAGE_FROST_NOVA                        = 122,
    SPELL_MAGE_FROSTFIRE_BOLT                    = 431044,
	SPELL_MAGE_GIRAFFE_FORM                      = 32816,
	SPELL_MAGE_HEAT_SHIMMER                      = 458964,
	SPELL_MAGE_HEATING_UP                        = 48107,
	SPELL_MAGE_HOT_STREAK                        = 48108,
	SPELL_MAGE_ICE_BARRIER                       = 11426,
	SPELL_MAGE_ICE_BLOCK                         = 45438,
	SPELL_MAGE_IGNITE                            = 12654,
	SPELL_MAGE_IGNITION_BURST                    = 1217359,
	SPELL_MAGE_IMPROVED_COMBUSTION               = 383967,
	SPELL_MAGE_IMPROVED_SCORCH                   = 383608,
	SPELL_MAGE_INCANTERS_FLOW                    = 116267,
	SPELL_MAGE_LIVING_BOMB_EXPLOSION             = 44461,
	SPELL_MAGE_LIVING_BOMB_PERIODIC              = 217694,
	SPELL_MAGE_MANA_SURGE                        = 37445,
	SPELL_MAGE_MASTER_OF_TIME                    = 342249,
	SPELL_MAGE_METEOR_AREATRIGGER                = 177345,
	SPELL_MAGE_METEOR_BURN_DAMAGE                = 155158,
	SPELL_MAGE_METEOR_MISSILE                    = 153564,
	SPELL_MAGE_MOLTEN_FURY                       = 458910,
	SPELL_MAGE_PHOENIX_FLAMES                    = 257541,
	SPELL_MAGE_PHOENIX_FLAMES_DAMAGE             = 257542,
	SPELL_MAGE_PRISMATIC_BOLT                    = 1295924,
	SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE           = 1295942,
	SPELL_MAGE_PRISMATIC_BOLT_TALENT             = 1295923,
	SPELL_MAGE_PYROBLAST                         = 11366,
	SPELL_MAGE_PYROTECHNICS                      = 157644,
	SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER        = 376105,
	SPELL_MAGE_RAY_OF_FROST_BONUS                = 208141,
	SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST     = 269748,
	SPELL_MAGE_REVERBERATE                       = 281482,
	SPELL_MAGE_RING_OF_FROST_DUMMY               = 91264,
	SPELL_MAGE_RING_OF_FROST_FREEZE              = 82691,
	SPELL_MAGE_RING_OF_FROST_SUMMON              = 113724,
	SPELL_MAGE_SCALD                             = 450746,
	SPELL_MAGE_SERPENT_FORM                      = 32817,
	SPELL_MAGE_SHEEP_FORM                        = 32820,
	SPELL_MAGE_SHIMMER                           = 212653,
	SPELL_MAGE_SLOW                              = 31589,
	SPELL_MAGE_SPONTANEOUS_COMBUSTION            = 451875,
	SPELL_MAGE_SQUIRREL_FORM                     = 32813,
	SPELL_MAGE_SUPERNOVA                         = 157980,
	SPELL_MAGE_TEMPEST_BARRIER_ABSORB            = 382290,
	SPELL_MAGE_WORGEN_FORM                       = 32819,
	SPELL_PET_NETHERWINDS_FATIGUED               = 160455,
	SPELL_MAGE_ICE_LANCE_TRIGGER                 = 228598,
	SPELL_MAGE_THERMAL_VOID                      = 155149,
	SPELL_MAGE_ICY_VEINS                         = 12472,
	SPELL_MAGE_CHAIN_REACTION_DUMMY              = 278309,
	SPELL_MAGE_CHAIN_REACTION                    = 278310,
	SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE         = 210833,
	SPELL_MAGE_WILDFIRE_TALENT                   = 383489,
	SPELL_MAGE_WINTERS_CHILL                     = 228358,
	SPELL_MAGE_FROSTBOLT                         = 116,
	SPELL_MAGE_FLURRY                            = 44614,
	SPELL_MAGE_FLURRY_DAMAGE                     = 228354,
	SPELL_MAGE_SHATTER                           = 1246769,
	SPELL_MAGE_FREEZING                          = 1221389,
	SPELL_MAGE_SHATTER_DAMAGE                    = 1246949,
	SPELL_MAGE_FROST_SPLINTER                    = 443722,
	SPELL_MAGE_ARCANE_SPLINTER                   = 443763,
	SPELL_MAGE_SPLINTERING_SORCERY               = 443739,
	SPELL_MAGE_AUGURY_ABOUNDS                    = 1280165,
	SPELL_MAGE_CONTROLLED_INSTINCTS              = 444483,
	SPELL_MAGE_CONTROLLED_INSTINCTS_FROST        = 444487,
	SPELL_MAGE_CONTROLLED_INSTINCTS_ARCANE       = 444720,
	SPELL_MAGE_CONTROLLED_INSTINCTS_DFROST       = 463192,
	SPELL_MAGE_CONTROLLED_INSTINCTS_DARCANE      = 454214,
	SPELL_TEMPORAL_REALIGNMENT_HEAL              = 1244092,
	SPELL_TEMPORAL_REALIGNMENT_DEBUFF            = 1244093,
	SPELL_MAGE_ICICLE_TALENT                     = 1246832,
	SPELL_MAGE_ICICLES_BUFF                      = 205473,
	SPELL_MAGE_GLACIAL_SPIKE                     = 199786,
	SPELL_MAGE_GLACIAL_SPIKE_BUFF                = 199844,
	SPELL_MAGE_SPELLFIRE_SPHERES                 = 448601,
	SPELL_MAGE_SPELLFIRE_SPHERES_GENERATOR       = 449849,
	SPELL_MAGE_SPELLFIRE_SPHERE                  = 448604,
	SPELL_MAGE_COMBUSTION                        = 190319,
	SPELL_MAGE_COMBUSTION_NPC                    = 413004,
	SPELL_MAGE_INVOCATION_ARCANE_PHOENIX         = 448658,
	SPELL_MAGE_ARCANE_PHOENIX                    = 448659,
	SPELL_MAGE_CODEX_OF_THE_SUNSTRIDERS          = 449382,
	SPELL_MAGE_ARCANE_PHOENIX_PYROBLAST          = 450461,
	SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_IN        = 452021,
	SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_OUT       = 452042,
	SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_DELAY     = 452714,

	// NPC
	SPELL_MAGE_FLURRY_NPC                        = 284858,
	SPELL_MAGE_ICE_LANCE_NPC                     = 284871,
	SPELL_MAGE_ICE_LANCE_TRIGGER_NPC             = 284874,
	SPELL_MAGE_GLACIAL_SPIKE_NPC                 = 284840,

	SPELL_MAGE_ARCANE_BLAST_NPC                  = 291336,
	SPELL_MAGE_ARCANE_BARRAGE_NPC                = 44425
};

enum MageCreatures
{
	NPC_MAGE_ARCANE_PHOENIX                      = 223453
};

enum MageActions
{
	ACTION_MAGE_ARCANE_PHOENIX_LEAVE             = 1
};

// Visuels des spheres de feu-sorcier flottant autour du mage (1 par stack de Sphere de feu-sorcier).
static constexpr uint8 MAX_SPELLFIRE_SPHERES = 3;
static constexpr uint32 SpellfireSphereVisuals[MAX_SPELLFIRE_SPHERES] =
{
	452321, 452323, 452326
};

// Visuels des glacons flottant autour du mage (1 par stack d'Icicles).
static constexpr uint8 MAX_ICICLES = 5;
static constexpr uint32 IcicleVisuals[MAX_ICICLES] =
{
	214124, 214125, 214126, 214127, 214130
};

// 110909 - Alter Time Aura
// 342246 - Alter Time Aura
class spell_mage_alter_time_aura : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_ALTER_TIME_VISUAL,
			SPELL_MAGE_MASTER_OF_TIME,
			SPELL_MAGE_BLINK,
		});
	}

	void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		Unit* unit = GetTarget();
		_health = unit->GetHealth();
		_pos = unit->GetPosition();
	}

	void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		Unit* unit = GetTarget();
		if (unit->GetDistance(_pos) <= 100.0f && GetTargetApplication()->GetRemoveMode() == AURA_REMOVE_BY_EXPIRE)
		{
			unit->SetHealth(_health);
			unit->NearTeleportTo(_pos);

			if (unit->HasAura(SPELL_MAGE_MASTER_OF_TIME))
			{
				SpellInfo const* blink = sSpellMgr->AssertSpellInfo(SPELL_MAGE_BLINK, DIFFICULTY_NONE);
				unit->GetSpellHistory()->ResetCharges(blink->ChargeCategoryId);
			}
			unit->CastSpell(unit, SPELL_MAGE_ALTER_TIME_VISUAL);
		}
	}

	void Register() override
	{
		OnEffectApply += AuraEffectApplyFn(spell_mage_alter_time_aura::OnApply, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_alter_time_aura::AfterRemove, EFFECT_0, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, AURA_EFFECT_HANDLE_REAL);
	}

private:
	uint64 _health = 0;
	Position _pos;
};

// 127140 - Alter Time Active
// 342247 - Alter Time Active
class spell_mage_alter_time_active : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_ALTER_TIME_AURA,
			SPELL_MAGE_ARCANE_ALTER_TIME_AURA,
		});
	}

	void RemoveAlterTimeAura(SpellEffIndex /*effIndex*/)
	{
		Unit* unit = GetCaster();
		unit->RemoveAura(SPELL_MAGE_ALTER_TIME_AURA, ObjectGuid::Empty, 0, AURA_REMOVE_BY_EXPIRE);
		unit->RemoveAura(SPELL_MAGE_ARCANE_ALTER_TIME_AURA, ObjectGuid::Empty, 0, AURA_REMOVE_BY_EXPIRE);
	}

	void Register() override
	{
		OnEffectHit += SpellEffectFn(spell_mage_alter_time_active::RemoveAlterTimeAura, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 44425 - Arcane Barrage
class spell_mage_arcane_barrage : public SpellScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_ARCANE_BARRAGE_R3, SPELL_MAGE_ARCANE_BARRAGE_ENERGIZE })
			&& ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
	}

	void ConsumeArcaneCharges()
	{
		Unit* caster = GetCaster();

		// Consume all arcane charges
		if (int32 arcaneCharges = -caster->ModifyPower(POWER_ARCANE_CHARGES, -caster->GetMaxPower(POWER_ARCANE_CHARGES), false))
			if (AuraEffect const* auraEffect = caster->GetAuraEffect(SPELL_MAGE_ARCANE_BARRAGE_R3, EFFECT_0, caster->GetGUID()))
				caster->CastSpell(caster, SPELL_MAGE_ARCANE_BARRAGE_ENERGIZE, { SPELLVALUE_BASE_POINT0, arcaneCharges * auraEffect->GetAmount() / 100 });
	}

	void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
	{
		if (GetHitUnit()->GetGUID() != _primaryTarget)
			SetHitDamage(CalculatePct(GetHitDamage(), GetEffectInfo(EFFECT_1).CalcValue(GetCaster())));
	}

	void MarkPrimaryTarget(SpellEffIndex /*effIndex*/)
	{
		_primaryTarget = GetHitUnit()->GetGUID();
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_barrage::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
		OnEffectLaunchTarget += SpellEffectFn(spell_mage_arcane_barrage::MarkPrimaryTarget, EFFECT_1, SPELL_EFFECT_DUMMY);
		AfterCast += SpellCastFn(spell_mage_arcane_barrage::ConsumeArcaneCharges);
	}

	ObjectGuid _primaryTarget;
};

// 44425 - Arcane Barrage
// 450499 - Arcane Barrage (PNJ)
// Salve arcanique : releve les stacks avant le calcul des degats (phase de lancement),
// puis consomme l'aura apres le cast et tente le proc de Trait prismatique.
class spell_mage_arcane_salvo_consumer : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_ARCANE_SALVO, SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE });
	}

	void SnapshotArcaneSalvo()
	{
		if (AuraEffect const* salvo = GetCaster()->GetAuraEffect(SPELL_MAGE_ARCANE_SALVO, EFFECT_0))
		{
			_salvoStacks = salvo->GetBase()->GetStackAmount();
			_salvoPct = salvo->GetAmount();
		}
	}

	// Les PNJ n'ont pas de spellmods : le bonus de Salve arcanique est applique ici
	void ApplyNpcBonus(SpellEffIndex /*effIndex*/)
	{
		if (_salvoPct && !GetCaster()->GetSpellModOwner())
			SetHitDamage(GetHitDamage() + CalculatePct(GetHitDamage(), _salvoPct));
	}

	void ConsumeArcaneSalvo()
	{
		if (!_salvoStacks)
			return;

		Unit* caster = GetCaster();

		// Trait prismatique : 1 % de chances par charge de Salve arcanique consommee
		if (AuraEffect const* prismatic = caster->GetAuraEffect(SPELL_MAGE_PRISMATIC_BOLT_TALENT, EFFECT_0))
			if (roll_chance(_salvoStacks * prismatic->GetAmount()))
				caster->CastSpell(caster, SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE, TRIGGERED_FULL_MASK);

		caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_SALVO);
	}

	void Register() override
	{
		BeforeCast += SpellCastFn(spell_mage_arcane_salvo_consumer::SnapshotArcaneSalvo);
		OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_salvo_consumer::ApplyNpcBonus, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
		AfterCast += SpellCastFn(spell_mage_arcane_salvo_consumer::ConsumeArcaneSalvo);
	}

	uint8 _salvoStacks = 0;
	int32 _salvoPct = 0;
};

// 333820 - Arcane Missiles (PNJ)
// Salve arcanique : chaque vague ajoute un stack (20 max)
class spell_mage_arcane_salvo_generator : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_ARCANE_SALVO });
	}

	void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
	{
		if (Unit* caster = GetCaster())
			if (caster->HasAura(SPELL_MAGE_ARCANE_SALVO_TALENT))
				caster->CastSpell(caster, SPELL_MAGE_ARCANE_SALVO, TRIGGERED_FULL_MASK);
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_arcane_salvo_generator::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
	}
};

// 30451 - Arcane Blast
// 291336 - Arcane Blast (PNJ)
// 1222815 - Arcane Blast (PNJ)
// Les joueurs passent par l'override de barre d'action de Trait prismatique ! (1295942) ;
// les PNJ lancent toujours Deflagration des arcanes, on la remplace donc ici par Trait prismatique.
class spell_mage_arcane_blast_prismatic_bolt : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_PRISMATIC_BOLT, SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE });
	}

	SpellCastResult CheckCast()
	{
		Unit* caster = GetCaster();
		Unit* target = GetExplTargetUnit();
		if (caster->IsPlayer() || !target || !caster->HasAura(SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE))
			return SPELL_CAST_OK;

		// Relance au prochain update : impossible de demarrer un autre cast pendant la preparation de celui-ci
		ObjectGuid const targetGuid = target->GetGUID();
		caster->m_Events.AddEventAtOffset([caster, targetGuid]
		{
			Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid);
			if (victim && victim->IsAlive() && caster->HasAura(SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE))
				caster->CastSpell(victim, SPELL_MAGE_PRISMATIC_BOLT);
		}, 0ms);

		return SPELL_FAILED_DONT_REPORT;
	}

	void Register() override
	{
		OnCheckCast += SpellCheckCastFn(spell_mage_arcane_blast_prismatic_bolt::CheckCast);
	}
};

// 195302 - Arcane Charge
class spell_mage_arcane_charge_clear : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_ARCANE_CHARGE });
	}

	void RemoveArcaneCharge(SpellEffIndex /*effIndex*/)
	{
		GetHitUnit()->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_CHARGE);
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_charge_clear::RemoveArcaneCharge, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 1449 - Arcane Explosion
class spell_mage_arcane_explosion : public SpellScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		if (!ValidateSpellInfo({ SPELL_MAGE_ARCANE_MAGE, SPELL_MAGE_REVERBERATE }))
			return false;

		if (!ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } }))
			return false;

		return spellInfo->GetEffect(EFFECT_1).IsEffect(SPELL_EFFECT_SCHOOL_DAMAGE);
	}

	void CheckRequiredAuraForBaselineEnergize(SpellEffIndex effIndex)
	{
		if (!GetUnitTargetCountForEffect(EFFECT_1) || !GetCaster()->HasAura(SPELL_MAGE_ARCANE_MAGE))
			PreventHitDefaultEffect(effIndex);
	}

	void HandleReverberate(SpellEffIndex effIndex)
	{
		bool procTriggered = [&]()
		{
			Unit const* caster = GetCaster();
			AuraEffect const* triggerChance = caster->GetAuraEffect(SPELL_MAGE_REVERBERATE, EFFECT_0);
			if (!triggerChance)
				return false;

			AuraEffect const* requiredTargets = caster->GetAuraEffect(SPELL_MAGE_REVERBERATE, EFFECT_1);
			if (!requiredTargets)
				return false;

			return GetUnitTargetCountForEffect(EFFECT_1) >= requiredTargets->GetAmount() && roll_chance(triggerChance->GetAmount());
		}();

		if (!procTriggered)
			PreventHitDefaultEffect(effIndex);
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_explosion::CheckRequiredAuraForBaselineEnergize, EFFECT_0, SPELL_EFFECT_ENERGIZE);
		OnEffectHitTarget += SpellEffectFn(spell_mage_arcane_explosion::HandleReverberate, EFFECT_2, SPELL_EFFECT_ENERGIZE);
	}
};

// 235313 - Blazing Barrier
class spell_mage_blazing_barrier : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_BLAZING_BARRIER_TRIGGER });
	}

	void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
	{
		canBeRecalculated = false;
		if (Unit* caster = GetCaster())
			amount = caster->SpellBaseHealingBonusDone(GetSpellInfo()->GetSchoolMask()) * 7.0f;
	}

	void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
	{
		PreventDefaultAction();
		Unit* caster = eventInfo.GetDamageInfo()->GetVictim();
		Unit* target = eventInfo.GetDamageInfo()->GetAttacker();

		if (caster && target)
			caster->CastSpell(target, SPELL_MAGE_BLAZING_BARRIER_TRIGGER, true);
	}

	void Register() override
	{
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_blazing_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
		OnEffectProc += AuraEffectProcFn(spell_mage_blazing_barrier::HandleProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
	}
};

// 190356 - Blizzard
// 4658 - AreaTrigger Create Properties
struct areatrigger_mage_blizzard : AreaTriggerAI
{
	areatrigger_mage_blizzard(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger), _tickTimer(TICK_PERIOD) { }

	static constexpr Milliseconds TICK_PERIOD = Milliseconds(1000);

	void OnUpdate(uint32 diff) override
	{
		_tickTimer -= Milliseconds(diff);

		while (_tickTimer <= 0s)
		{
			if (Unit* caster = at->GetCaster())
				caster->CastSpell(at->GetPosition(), SPELL_MAGE_BLIZZARD_DAMAGE);

			_tickTimer += TICK_PERIOD;
		}
	}

private:
	Milliseconds _tickTimer;
};

// 190357 - Blizzard (Damage)
class spell_mage_blizzard_damage : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_BLIZZARD_SLOW });
	}

	void HandleSlow(SpellEffIndex /*effIndex*/)
	{
		GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_BLIZZARD_SLOW, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_blizzard_damage::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 198063 - Burning Determination
class spell_mage_burning_determination : public AuraScript
{
	bool CheckProc(ProcEventInfo& eventInfo)
	{
		if (SpellInfo const* spellInfo = eventInfo.GetSpellInfo())
			if (spellInfo->GetAllEffectsMechanicMask() & ((1 << MECHANIC_INTERRUPT) | (1 << MECHANIC_SILENCE)))
				return true;

		return false;
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_burning_determination::CheckProc);
	}
};

// 86949 - Cauterize
class spell_mage_cauterize : public SpellScript
{
	void SuppressSpeedBuff(SpellEffIndex effIndex)
	{
		PreventHitDefaultEffect(effIndex);
	}

	void Register() override
	{
		OnEffectLaunch += SpellEffectFn(spell_mage_cauterize::SuppressSpeedBuff, EFFECT_2, SPELL_EFFECT_TRIGGER_SPELL);
	}
};

class spell_mage_cauterize_AuraScript : public AuraScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		return ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } }) && ValidateSpellInfo
		({
			SPELL_MAGE_CAUTERIZE_DOT,
			SPELL_MAGE_CAUTERIZED,
			spellInfo->GetEffect(EFFECT_2).TriggerSpell
		});
	}

	void HandleAbsorb(AuraEffect* /*aurEff*/, DamageInfo& dmgInfo, uint32& absorbAmount)
	{
		AuraEffect const* effect1 = GetEffect(EFFECT_1);
		if (!effect1 ||
			!GetTargetApplication()->HasEffect(EFFECT_1) ||
			dmgInfo.GetDamage() < GetTarget()->GetHealth() ||
			dmgInfo.GetDamage() > GetTarget()->GetMaxHealth() * 2 ||
			GetTarget()->HasAura(SPELL_MAGE_CAUTERIZED))
		{
			absorbAmount = 0;
			return;
		}

		PreventDefaultAction();
		GetTarget()->SetHealth(GetTarget()->CountPctFromMaxHealth(effect1->GetAmount()));
		GetTarget()->CastSpell(GetTarget(), GetEffectInfo(EFFECT_2).TriggerSpell, TRIGGERED_FULL_MASK);
		GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_CAUTERIZE_DOT, TRIGGERED_FULL_MASK);
		GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_CAUTERIZED, TRIGGERED_FULL_MASK);
	}

	void Register() override
	{
		OnEffectAbsorb += AuraEffectAbsorbOverkillFn(spell_mage_cauterize_AuraScript::HandleAbsorb, EFFECT_0);
	}
};

// 79684 - Clearcasting
class spell_mage_clearcasting : public AuraScript
{
	bool Validate(SpellInfo const* spell) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_CLEARCASTING_BUFF }) && ValidateSpellEffect({ { spell->Id, EFFECT_1 } });
	}

	bool CheckProc(ProcEventInfo& /*eventInfo*/)
	{
		return roll_chance(GetEffectInfo(EFFECT_1).CalcValue());
	}

	static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
	{
		eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_MAGE_CLEARCASTING_BUFF, CastSpellExtraArgsInit
			{
				.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
			});
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_clearcasting::CheckProc);
		OnEffectProc += AuraEffectProcFn(spell_mage_clearcasting::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 235219 - Cold Snap
class spell_mage_cold_snap : public SpellScript
{
	static uint32 constexpr SpellsToReset[] =
	{
		SPELL_MAGE_CONE_OF_COLD,
		SPELL_MAGE_ICE_BARRIER,
		SPELL_MAGE_ICE_BLOCK,
	};

	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo(SpellsToReset) && ValidateSpellInfo({ SPELL_MAGE_FROST_NOVA });
	}

	void HandleDummy(SpellEffIndex /*effIndex*/)
	{
		for (uint32 spellId : SpellsToReset)
			GetCaster()->GetSpellHistory()->ResetCooldown(spellId, true);

		GetCaster()->GetSpellHistory()->RestoreCharge(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FROST_NOVA, GetCastDifficulty())->ChargeCategoryId);
	}

	void Register() override
	{
		OnEffectHit += SpellEffectFn(spell_mage_cold_snap::HandleDummy, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
	}
};

class CometStormEvent : public BasicEvent
{
public:
	CometStormEvent(Unit* caster, ObjectGuid originalCastId, Position const& dest) : _caster(caster), _originalCastId(originalCastId), _dest(dest), _count(0) { }

	bool Execute(uint64 time, uint32 /*diff*/) override
	{
		Position destPosition = {_dest.GetPositionX() + frand(-3.0f, 3.0f), _dest.GetPositionY() + frand(-3.0f, 3.0f), _dest.GetPositionZ()};
		_caster->CastSpell(destPosition, SPELL_MAGE_COMET_STORM_VISUAL,
			CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(_originalCastId));
		++_count;

		if (_count >= 7)
			return true;

		_caster->m_Events.AddEvent(this, Milliseconds(time) + randtime(100ms, 275ms));
		return false;
	}

private:
	Unit* _caster;
	ObjectGuid _originalCastId;
	Position _dest;
	uint8 _count;
};

// 153595 - Comet Storm (launch)
class spell_mage_comet_storm : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_COMET_STORM_VISUAL });
	}

	void EffectHit(SpellEffIndex /*effIndex*/)
	{
		GetCaster()->m_Events.AddEventAtOffset(new CometStormEvent(GetCaster(), GetSpell()->m_castId, *GetHitDest()), randtime(100ms, 275ms));
	}

	void Register() override
	{
		OnEffectHit += SpellEffectFn(spell_mage_comet_storm::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 228601 - Comet Storm (damage)
class spell_mage_comet_storm_damage : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_COMET_STORM_DAMAGE });
	}

	void HandleEffectHitTarget(SpellEffIndex /*effIndex*/)
	{
		GetCaster()->CastSpell(*GetHitDest(), SPELL_MAGE_COMET_STORM_DAMAGE,
			CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(GetSpell()->m_originalCastId));
	}

	void Register() override
	{
		OnEffectHit += SpellEffectFn(spell_mage_comet_storm_damage::HandleEffectHitTarget, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 120 - Cone of Cold
class spell_mage_cone_of_cold : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_CONE_OF_COLD_SLOW });
	}

	void HandleSlow(SpellEffIndex /*effIndex*/)
	{
		GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_CONE_OF_COLD_SLOW, true);
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_cone_of_cold::HandleSlow, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 190336 - Conjure Refreshment
class spell_mage_conjure_refreshment : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_CONJURE_REFRESHMENT,
			SPELL_MAGE_CONJURE_REFRESHMENT_TABLE
		});
	}

	void HandleDummy(SpellEffIndex /*effIndex*/)
	{
		if (Player* caster = GetCaster()->ToPlayer())
		{
			Group* group = caster->GetGroup();
			if (group)
				caster->CastSpell(caster, SPELL_MAGE_CONJURE_REFRESHMENT_TABLE, true);
			else
				caster->CastSpell(caster, SPELL_MAGE_CONJURE_REFRESHMENT, true);
		}
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_conjure_refreshment::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 410939 - Ethereal Blink
class spell_mage_ethereal_blink : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_BLINK, SPELL_MAGE_SHIMMER });
	}

	void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
	{
		PreventDefaultAction();

		// this proc only works for players because teleport relocation happens after an ACK
		GetTarget()->CastSpell(*procInfo.GetProcSpell()->m_targets.GetDst(), aurEff->GetSpellEffectInfo().TriggerSpell, CastSpellExtraArgs(aurEff)
			.SetTriggeringSpell(procInfo.GetProcSpell())
			.SetCustomArg(GetTarget()->GetPosition()));
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_ethereal_blink::HandleProc, EFFECT_1, SPELL_AURA_PROC_TRIGGER_SPELL);
	}
};

// 410941 - Ethereal Blink
class spell_mage_ethereal_blink_triggered : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_BLINK, SPELL_MAGE_SHIMMER, SPELL_MAGE_SLOW })
			&& ValidateSpellEffect({ { SPELL_MAGE_ETHEREAL_BLINK, EFFECT_3 } });
	}

	void FilterTargets(std::list<WorldObject*>& targets)
	{
		Position const* src = std::any_cast<Position>(&GetSpell()->m_customArg);
		WorldLocation const* dst = GetExplTargetDest();
		if (!src || !dst)
		{
			targets.clear();
			return;
		}

		targets.remove_if([&](WorldObject* target)
		{
			return !target->IsInBetween(*src, *dst, (target->GetCombatReach() + GetCaster()->GetCombatReach()) / 2.0f);
		});

		AuraEffect const* reductionEffect = GetCaster()->GetAuraEffect(SPELL_MAGE_ETHEREAL_BLINK, EFFECT_2);
		if (!reductionEffect)
			return;

		FloatSeconds reduction = FloatSeconds(reductionEffect->GetAmount()) * targets.size();

		if (AuraEffect const* cap = GetCaster()->GetAuraEffect(SPELL_MAGE_ETHEREAL_BLINK, EFFECT_3))
			if (reduction > FloatSeconds(cap->GetAmount()))
				reduction = FloatSeconds(cap->GetAmount());

		if (reduction > 0s)
		{
			GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_BLINK, -duration_cast<SpellHistory::Duration>(reduction));
			GetCaster()->GetSpellHistory()->ModifyCooldown(SPELL_MAGE_SHIMMER, -duration_cast<SpellHistory::Duration>(reduction));
		}
	}

	void TriggerSlow(SpellEffIndex /*effIndex*/)
	{
		SpellEffectValue effectivenessPct = 100;
		if (AuraEffect const* effectivenessEffect = GetCaster()->GetAuraEffect(SPELL_MAGE_ETHEREAL_BLINK, EFFECT_1))
			effectivenessPct = effectivenessEffect->GetAmount();

		SpellEffectValue slowPct = sSpellMgr->AssertSpellInfo(SPELL_MAGE_SLOW, DIFFICULTY_NONE)->GetEffect(EFFECT_0).CalcBaseValue(GetCaster(), GetHitUnit(), 0, -1);
		ApplyPct(slowPct, effectivenessPct);

		GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_SLOW, CastSpellExtraArgs(GetSpell())
			.AddSpellMod(SPELLVALUE_BASE_POINT0, slowPct));
	}

	void Register() override
	{
		OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_ethereal_blink_triggered::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
		OnEffectHitTarget += SpellEffectFn(spell_mage_ethereal_blink_triggered::TriggerSlow, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 383395 - Feel the Burn
class spell_mage_feel_the_burn : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FEEL_THE_BURN });
	}

	void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
	{
		if (Unit* caster = GetCaster())
			if (AuraEffect const* valueHolder = caster->GetAuraEffect(SPELL_MAGE_FEEL_THE_BURN, EFFECT_0))
				amount = valueHolder->GetAmount();

		canBeRecalculated = false;
	}

	void Register() override
	{
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_feel_the_burn::CalcAmount, EFFECT_0, SPELL_AURA_MASTERY);
	}
};

// 383637 - Fiery Rush (attached to 190319 - Combustion)
class spell_mage_fiery_rush_aura : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FIERY_RUSH_AURA });
	}

	void AfterRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/) const
	{
		GetTarget()->RemoveAurasDueToSpell(SPELL_MAGE_FIERY_RUSH_AURA);
	}

	void Register() override
	{
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_fiery_rush_aura::AfterRemove, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
	}
};

// 112965 - Fingers of Frost
class spell_mage_fingers_of_frost : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FINGERS_OF_FROST });
	}

	bool CheckFrostboltProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
	{
		return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_MAGE, flag128(0, 0x2000000, 0, 0))
			&& roll_chance(aurEff->GetAmount());
	}

	bool CheckFrozenOrbProc(AuraEffect const* aurEff, ProcEventInfo& eventInfo)
	{
		return eventInfo.GetSpellInfo() && eventInfo.GetSpellInfo()->IsAffected(SPELLFAMILY_MAGE, flag128(0, 0, 0x80, 0))
			&& roll_chance(aurEff->GetAmount());
	}

	void Trigger(AuraEffect* aurEff, ProcEventInfo& eventInfo)
	{
		eventInfo.GetActor()->CastSpell(GetTarget(), SPELL_MAGE_FINGERS_OF_FROST, aurEff);
	}

	void Register() override
	{
		DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_fingers_of_frost::CheckFrostboltProc, EFFECT_0, SPELL_AURA_DUMMY);
		DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_fingers_of_frost::CheckFrozenOrbProc, EFFECT_1, SPELL_AURA_DUMMY);
		AfterEffectProc += AuraEffectProcFn(spell_mage_fingers_of_frost::Trigger, EFFECT_0, SPELL_AURA_DUMMY);
		AfterEffectProc += AuraEffectProcFn(spell_mage_fingers_of_frost::Trigger, EFFECT_1, SPELL_AURA_DUMMY);
	}
};

// 133 - Fireball
// 11366 - Pyroblast
class spell_mage_firestarter : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FIRESTARTER });
	}

	void CalcCritChance(Unit const* victim, float& critChance)
	{
		if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_MAGE_FIRESTARTER, EFFECT_0))
			if (victim->GetHealthPct() >= aurEff->GetAmount())
				critChance = 100.0f;
	}

	void Register() override
	{
		OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_firestarter::CalcCritChance);
	}
};

// 321712 - Pyroblast
class spell_mage_firestarter_dots : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FIRESTARTER });
	}

	void CalcCritChance(AuraEffect const* /*aurEff*/, Unit const* victim, float& critChance)
	{
		if (AuraEffect const* aurEff = GetCaster()->GetAuraEffect(SPELL_MAGE_FIRESTARTER, EFFECT_0))
			if (victim->GetHealthPct() >= aurEff->GetAmount())
				critChance = 100.0f;
	}

	void Register() override
	{
		DoEffectCalcCritChance += AuraEffectCalcCritChanceFn(spell_mage_firestarter_dots::CalcCritChance, EFFECT_ALL, SPELL_AURA_PERIODIC_DAMAGE);
	}
};

// 108853 - Fire Blast
class spell_mage_fire_blast : public SpellScript
{
	void CalcCritChance(Unit const* /*victim*/, float& critChance)
	{
		critChance = 100.0f;
	}

	void Register() override
	{
		OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_fire_blast::CalcCritChance);
	}
};

// 453282 - Flame Accelerant
class spell_mage_flame_accelerant : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FLAME_ACCELERANT });
	}

	void HandlePeriodicTick(AuraEffect const* /*aurEff*/) const
	{
		Unit* target = GetTarget();
		target->CastSpell(target, SPELL_MAGE_FLAME_ACCELERANT, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_flame_accelerant::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
	}
};

// 205029 - Flame On
class spell_mage_flame_on : public AuraScript
{
   bool Validate(SpellInfo const* spellInfo) override
   {
	   return ValidateSpellInfo({ SPELL_MAGE_FIRE_BLAST })
		   && sSpellCategoryStore.HasRecord(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId)
		   && ValidateSpellEffect({ { spellInfo->Id, EFFECT_2 } });
   }

   void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
   {
	   canBeRecalculated = false;
	   amount = -GetPctOf<SpellEffectValue>(GetEffectInfo(EFFECT_2).CalcValue() * int32(IN_MILLISECONDS), sSpellCategoryStore.AssertEntry(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId)->ChargeRecoveryTime);
   }

   void Register() override
   {
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_flame_on::CalculateAmount, EFFECT_1, SPELL_AURA_CHARGE_RECOVERY_MULTIPLIER);
   }
};

// 205037 - Flame Patch (attached to 2120 - Flamestrike)
class spell_mage_flame_patch : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FLAME_PATCH_TALENT, SPELL_MAGE_FLAME_PATCH_AREATRIGGER });
	}

	bool Load() override
	{
		return GetCaster()->HasAura(SPELL_MAGE_FLAME_PATCH_TALENT);
	}

	void HandleFlamePatch() const
	{
		GetCaster()->CastSpell(GetExplTargetDest()->GetPosition(), SPELL_MAGE_FLAME_PATCH_AREATRIGGER, CastSpellExtraArgsInit{
			.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
			.TriggeringSpell = GetSpell()
		});
	}

	void Register() override
	{
		AfterCast += SpellCastFn(spell_mage_flame_patch::HandleFlamePatch);
	}
};

// 205470 - Flame Patch
// Id - 6122
struct at_mage_flame_patch : public AreaTriggerAI
{
	using AreaTriggerAI::AreaTriggerAI;

	void OnCreate(Spell const* /*creatingSpell*/) override
	{
		_scheduler.Schedule(1s, [this](TaskContext& task)
		{
			if (Unit* caster = at->GetCaster())
				caster->CastSpell(at->GetPosition(), SPELL_MAGE_FLAME_PATCH_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
			task.Repeat(1s);
		});
	}

	void OnUpdate(uint32 diff) override
	{
		_scheduler.Update(diff);
	}

private:
	TaskScheduler _scheduler;
};

// 44614 - Flurry
class spell_mage_flurry : public SpellScript
{
	class FlurryEvent : public BasicEvent
	{
	public:
		FlurryEvent(Unit* caster, ObjectGuid const& target, ObjectGuid const& originalCastId, int32 count)
			: _caster(caster), _target(target), _originalCastId(originalCastId), _count(count) { }

		bool Execute(uint64 time, uint32 /*diff*/) override
		{
			Unit* target = ObjectAccessor::GetUnit(*_caster, _target);

			if (!target)
				return true;

			_caster->CastSpell(target, SPELL_MAGE_FLURRY_TRIGGERED_DAMAGE, CastSpellExtraArgs(TRIGGERED_IGNORE_CAST_IN_PROGRESS).SetOriginalCastId(_originalCastId));

			if (!--_count)
				return true;

			_caster->m_Events.AddEvent(this, Milliseconds(time) + randtime(300ms, 400ms));
			return false;
		}

	private:
		Unit* _caster;
		ObjectGuid _target;
		ObjectGuid _originalCastId;
		int32 _count;
	};

	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FLURRY_TRIGGERED_DAMAGE });
	}

	void EffectHit(SpellEffIndex /*effIndex*/) const
	{
		GetCaster()->m_Events.AddEventAtOffset(new FlurryEvent(GetCaster(), GetHitUnit()->GetGUID(), GetSpell()->m_castId, GetEffectValueAsInt() - 1), randtime(300ms, 400ms));
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_flurry::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 228354 - Flurry (damage)
class spell_mage_flurry_damage : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_WINTERS_CHILL });
	}

	void HandleDamage(SpellEffIndex /*effIndex*/) const
	{
		GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_WINTERS_CHILL, true);
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_flurry_damage::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 116 - Frostbolt
class spell_mage_frostbolt : public SpellScript
{
	bool Validate(SpellInfo const* /*spell*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_CHILLED });
	}

	void HandleChilled()
	{
		if (Unit* target = GetHitUnit())
			GetCaster()->CastSpell(target, SPELL_MAGE_CHILLED, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
	}

	void Register() override
	{
		OnHit += SpellHitFn(spell_mage_frostbolt::HandleChilled);
	}
};

// 457735 - Heat Shimmer
class spell_mage_heat_shimmer : public AuraScript
{
	bool Validate(SpellInfo const* /*spell*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_HEAT_SHIMMER });
	}

	static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
	{
		eventInfo.GetActor()->CastSpell(eventInfo.GetActor(), SPELL_MAGE_HEAT_SHIMMER);
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_heat_shimmer::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 2948 - Scorch
class spell_mage_heat_shimmer_remove : public SpellScript
{
	bool Validate(SpellInfo const* /*spell*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_HEAT_SHIMMER });
	}

	void HandleHit() const
	{
		GetCaster()->RemoveAurasDueToSpell(SPELL_MAGE_HEAT_SHIMMER);
	}

	void Register() override
	{
		AfterHit += SpellHitFn(spell_mage_heat_shimmer_remove::HandleHit);
	}
};

// 44448 - Pyroblast Clearcasting Driver
class spell_mage_hot_streak : public AuraScript
{
	// Sorts de feu des PNJ (sans famille Mage) : Fire Blast, Phoenix Flames (degats), Scorch, Fireball,
	// Fireball (Magistere Brasael).
	static constexpr std::array<uint32, 5> NpcFireSpells = { 108853, 257542, 296457, 338914, 283953 };

	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_DRAGONS_BREATH,
			SPELL_MAGE_ALEXSTRASZAS_FURY,
			SPELL_MAGE_HOT_STREAK,
			SPELL_MAGE_HEATING_UP,
			SPELL_MAGE_PHOENIX_FLAMES_DAMAGE
		});
	}

	bool CheckProc(ProcEventInfo const& procEvent) const
	{
		Unit const* caster = GetTarget();
		SpellInfo const* spellInfo = procEvent.GetSpellInfo();
		if (!spellInfo)
			return false;

		// spell_proc ne filtre plus la famille : les sorts de feu des PNJ (famille 0) doivent passer.
		// Une creature peut aussi utiliser les sorts joueurs (ex. Amara : Fireball 133, Scorch 2948).
		bool const isMageFireSpell = spellInfo->IsAffected(SPELLFAMILY_MAGE, flag128(0x00C00013, 0x00100000, 0x0, 0x0));
		if (caster->IsCreature())
		{
			if (!isMageFireSpell && !advstd::ranges::contains(NpcFireSpells, spellInfo->Id))
				return false;
		}
		else if (!isMageFireSpell)
			return false;

		switch (spellInfo->Id)
		{
			case SPELL_MAGE_DRAGONS_BREATH:
				// talent requirement
				if (!caster->HasAura(SPELL_MAGE_ALEXSTRASZAS_FURY))
					return false;
				break;
			case SPELL_MAGE_PHOENIX_FLAMES_DAMAGE:
				// primary target only
				if (procEvent.GetActionTarget()->GetGUID() != procEvent.GetProcSpell()->m_targets.GetObjectTargetGUID())
					return false;
				break;
			default:
				break;
		}

		return true;
	}

	void HandleProc(ProcEventInfo const& eventInfo) const
	{
		Unit* caster = GetTarget();

		// Creature : Hot Streak! n'est pas consomme par SpellMod, on attend que l'IA le depense.
		if (caster->IsCreature() && caster->HasAura(SPELL_MAGE_HOT_STREAK))
			return;

		if (eventInfo.GetHitMask() & PROC_HIT_CRITICAL)
		{
			CastSpellExtraArgs args;
			args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;

			if (!caster->HasAura(SPELL_MAGE_HEATING_UP))
				caster->CastSpell(caster, SPELL_MAGE_HEATING_UP, args);
			else
			{
				caster->RemoveAura(SPELL_MAGE_HEATING_UP);
				caster->CastSpell(caster, SPELL_MAGE_HOT_STREAK, args);
			}
		}
		else
			caster->RemoveAura(SPELL_MAGE_HEATING_UP);
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_hot_streak::CheckProc);
		OnProc += AuraProcFn(spell_mage_hot_streak::HandleProc);
	}
};

// 48108 - Hot Streak! (attached to 11366 - Pyroblast and 2120 - Flamestrike)
class spell_mage_hot_streak_ignite_marker : public SpellScript
{
	bool Validate(SpellInfo const* /*spell*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_HOT_STREAK });
	}

	int32 CalcCastTime(int32 castTime) override
	{
		// Creature : pas de SpellMod, la presence du buff suffit (consomme dans ConsumeForCreature).
		// Le SpellMod de Bonne serie qui rend le sort instantane ne s'applique pas non plus :
		// on annule ici le temps d'incantation.
		if (GetCaster()->IsCreature())
		{
			_affectedByHotStreak = GetCaster()->HasAura(SPELL_MAGE_HOT_STREAK);
			return _affectedByHotStreak ? 0 : castTime;
		}

		_affectedByHotStreak = GetSpell()->m_appliedMods.contains(GetCaster()->GetAura(SPELL_MAGE_HOT_STREAK));
		return castTime;
	}

	void ConsumeForCreature() const
	{
		if (_affectedByHotStreak && GetCaster()->IsCreature())
			GetCaster()->RemoveAurasDueToSpell(SPELL_MAGE_HOT_STREAK);
	}

	void Register() override
	{
		AfterCast += SpellCastFn(spell_mage_hot_streak_ignite_marker::ConsumeForCreature);
	}

	bool _affectedByHotStreak = false;

public:
	static bool IsActive(Spell const* spell)
	{
		if (spell)
			if (spell_mage_hot_streak_ignite_marker const* script = spell->GetScript<spell_mage_hot_streak_ignite_marker>())
				return script->_affectedByHotStreak;
		return false;
	}
};

// 386737 - Hyper Impact
class spell_mage_hyper_impact : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_SUPERNOVA });
	}

	void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
	{
		eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_SUPERNOVA, true);
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_hyper_impact::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 11426 - Ice Barrier
class spell_mage_ice_barrier : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_CHILLED
		});
	}

	void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
	{
		canBeRecalculated = false;
		amount = CalculatePct(GetUnitOwner()->GetMaxHealth(), GetEffectInfo(EFFECT_1).CalcValue());
		if (Player const* player = GetUnitOwner()->ToPlayer())
			AddPct(amount, player->GetRatingBonusValue(CR_VERSATILITY_DAMAGE_DONE) + player->GetTotalAuraModifier(SPELL_AURA_MOD_VERSATILITY));
	}

	void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
	{
		Unit* caster = eventInfo.GetDamageInfo()->GetVictim();
		Unit* target = eventInfo.GetDamageInfo()->GetAttacker();

		if (caster && target)
			caster->CastSpell(target, SPELL_MAGE_CHILLED, true);
	}

	void Register() override
	{
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_ice_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
		OnEffectProc += AuraEffectProcFn(spell_mage_ice_barrier::HandleProc, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
	}
};

// 45438 - Ice Block
class spell_mage_ice_block : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_EVERWARM_SOCKS });
	}

	void PreventStunWithEverwarmSocks(WorldObject*& target)
	{
		if (GetCaster()->HasAura(SPELL_MAGE_EVERWARM_SOCKS))
			target = nullptr;
	}

	void PreventEverwarmSocks(WorldObject*& target)
	{
		if (!GetCaster()->HasAura(SPELL_MAGE_EVERWARM_SOCKS))
			target = nullptr;
	}

	void Register() override
	{
		OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ice_block::PreventStunWithEverwarmSocks, EFFECT_0, TARGET_UNIT_CASTER);
		OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ice_block::PreventEverwarmSocks, EFFECT_5, TARGET_UNIT_CASTER);
		OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ice_block::PreventEverwarmSocks, EFFECT_6, TARGET_UNIT_CASTER);
	}
};

// Ice Lance - 30455
class spell_mage_ice_lance : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_ICE_LANCE_TRIGGER,
			SPELL_MAGE_THERMAL_VOID,
			SPELL_MAGE_ICY_VEINS,
			SPELL_MAGE_CHAIN_REACTION_DUMMY,
			SPELL_MAGE_CHAIN_REACTION,
			SPELL_MAGE_FINGERS_OF_FROST
		});
	}

	void IndexTarget(SpellEffIndex /*effIndex*/)
	{
		_orderedTargets.push_back(GetHitUnit()->GetGUID());
	}

	void HandleOnHit(SpellEffIndex /*effIndex*/)
	{
		Unit* caster = GetCaster();
		Unit* target = GetHitUnit();

		std::ptrdiff_t index = std::distance(_orderedTargets.begin(), std::find(_orderedTargets.begin(), _orderedTargets.end(), target->GetGUID()));

		if (index == 0 // only primary target triggers these benefits
			&& target->HasAuraState(AURA_STATE_FROZEN, GetSpellInfo(), caster))
		{
			// Thermal Void
			if (Aura const* thermalVoid = caster->GetAura(SPELL_MAGE_THERMAL_VOID))
				if (!thermalVoid->GetSpellInfo()->GetEffects().empty())
					if (Aura* icyVeins = caster->GetAura(SPELL_MAGE_ICY_VEINS))
						icyVeins->SetDuration(icyVeins->GetDuration() + thermalVoid->GetSpellInfo()->GetEffect(EFFECT_0).CalcValueAsInt(caster) * IN_MILLISECONDS);

			// Chain Reaction
			if (caster->HasAura(SPELL_MAGE_CHAIN_REACTION_DUMMY))
				caster->CastSpell(caster, SPELL_MAGE_CHAIN_REACTION, true);
		}

		// put target index for chain value multiplier into EFFECT_1 base points, otherwise triggered spell doesn't know which damage multiplier to apply
		CastSpellExtraArgs args;
		args.TriggerFlags = TRIGGERED_FULL_MASK;
		args.AddSpellMod(SPELLVALUE_BASE_POINT1, index);
		caster->CastSpell(target, SPELL_MAGE_ICE_LANCE_TRIGGER, args);
	}

	void Register() override
	{
		OnEffectLaunchTarget += SpellEffectFn(spell_mage_ice_lance::IndexTarget, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
		OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance::HandleOnHit, EFFECT_0, SPELL_EFFECT_SCRIPT_EFFECT);
	}

	std::vector<ObjectGuid> _orderedTargets;
};

// 228598 - Ice Lance
class spell_mage_ice_lance_damage : public SpellScript
{
	void ApplyDamageMultiplier(SpellEffIndex /*effIndex*/)
	{
		SpellValue const* spellValue = GetSpellValue();
		if (spellValue->CustomBasePointsMask & (1 << EFFECT_1))
		{
			int32 originalDamage = GetHitDamage();
			float targetIndex = float(spellValue->EffectBasePoints[EFFECT_1]);
			float multiplier = std::pow(GetEffectInfo().CalcDamageMultiplier(GetCaster(), GetSpell()), targetIndex);
			SetHitDamage(int32(originalDamage * multiplier));
		}
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_ice_lance_damage::ApplyDamageMultiplier, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 1246769 - Shatter
class spell_mage_shatter : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FREEZING, SPELL_MAGE_SHATTER_DAMAGE });
	}

	static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
	{
		SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
		if (!spellInfo || !eventInfo.GetDamageInfo())
			return false;

		switch (spellInfo->Id)
		{
			// Apply ("Damage from Frostbolt and Flurry") : pour les joueurs, Flurry
			// (44614) n'inflige pas de degats lui-meme, ce sont ses traits (228354).
			case SPELL_MAGE_FROSTBOLT:
			case SPELL_MAGE_FLURRY_DAMAGE:
			case SPELL_MAGE_FLURRY_NPC:
				return true;
			// Consume
			case SPELL_MAGE_ICE_LANCE_TRIGGER:
			case SPELL_MAGE_ICE_LANCE_TRIGGER_NPC:
				return true;
			default:
				return false;
		}
	}

	static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
	{
		Unit* caster = eventInfo.GetActor();
		Unit* target = eventInfo.GetActionTarget();
		if (!caster || !target)
			return;

		switch (eventInfo.GetSpellInfo()->Id)
		{
			case SPELL_MAGE_FROSTBOLT:
			case SPELL_MAGE_FLURRY_DAMAGE:
			case SPELL_MAGE_FLURRY_NPC:
				caster->CastSpell(target, SPELL_MAGE_FREEZING, aurEff);
				break;

			case SPELL_MAGE_ICE_LANCE_TRIGGER:
			case SPELL_MAGE_ICE_LANCE_TRIGGER_NPC:
				ShatterFreezing(caster, target, aurEff);
				break;
			default:
				break;
		}
	}

	static void ShatterFreezing(Unit* caster, Unit* target, AuraEffect const* aurEff)
	{
		Aura* freezing = target->GetAura(SPELL_MAGE_FREEZING, caster->GetGUID());

		// PNJ qui partagent leurs auras : le Freezing peut avoir ete pose par un autre PNJ.
		if (!freezing)
			if (Creature* creature = caster->ToCreature(); creature && creature->SharesAurasWithCreatures())
				freezing = target->GetAura(SPELL_MAGE_FREEZING);

		if (!freezing)
			return;

		// EFFECT_3 : stacks consommes par Ice Lance (4)
		AuraEffect const* consumeEff = aurEff->GetBase()->GetEffect(EFFECT_3);
		uint8 const maxConsume = consumeEff ? uint8(std::max<SpellEffectValue>(consumeEff->GetAmount(), 0)) : 4;

		uint8 const stacks = freezing->GetStackAmount();
		uint8 const toConsume = std::min<uint8>(maxConsume, stacks);
		if (!toConsume)
			return;

		for (uint8 i = 0; i < toConsume; ++i)
			caster->CastSpell(target, SPELL_MAGE_SHATTER_DAMAGE, aurEff);

		if (stacks > toConsume)
			freezing->SetStackAmount(stacks - toConsume);
		else
			freezing->Remove();
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_shatter::CheckProc);
		OnEffectProc += AuraEffectProcFn(spell_mage_shatter::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// Etalonne `count` Frost Splinters dans une fenetre adaptee au nombre de tirs :
// intervalle de base ~380-560ms par splinter, resserre quand le count est eleve
// pour eviter une salve qui s'eternise. Augury Abounds peut remplacer `count`
// par une salve de 8. Les flags omettent DISALLOW_PROC_EVENTS pour que
// Controlled Instincts puisse procer dessus.
inline void ScheduleSplinterSalvo(Unit* caster, Unit* target, uint32 splinter, uint32 count)
{
	if (!caster->IsAlive())
		return;

	// 1280165 - Augury Abounds : chaque conjuration a EFFECT_0 % (10) de chances
	// de devenir a la place une salve de EFFECT_1 (8) splinters.
	if (Aura const* augury = caster->GetAura(SPELL_MAGE_AUGURY_ABOUNDS))
	{
		AuraEffect const* chanceEff = augury->GetEffect(EFFECT_0);
		AuraEffect const* burstEff = augury->GetEffect(EFFECT_1);
		if (chanceEff && burstEff && roll_chance(chanceEff->GetAmount()))
			count = uint32(burstEff->GetAmount());
	}

	constexpr Milliseconds BASE_MIN = 380ms;
	constexpr Milliseconds BASE_MAX = 560ms;
	constexpr TriggerCastFlags SPLINTER_FLAGS = TriggerCastFlags(
		TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS);

	Milliseconds const minStep = count > 4 ? BASE_MIN * 4 / count : BASE_MIN;
	Milliseconds const maxStep = count > 4 ? BASE_MAX * 4 / count : BASE_MAX;

	ObjectGuid const targetGuid = target->GetGUID();
	Milliseconds offset = 0ms;

	for (uint32 i = 0; i < count; ++i)
	{
		caster->m_Events.AddEventAtOffset([caster, splinter, targetGuid]
		{
			// Le lanceur est mort entre-temps : le reste de la salve est annule.
			if (!caster->IsAlive())
				return;

			Unit* victim = ObjectAccessor::GetUnit(*caster, targetGuid);
			if (victim && victim->IsAlive())
				caster->CastSpell(victim, splinter, SPLINTER_FLAGS);
		}, offset);
		offset += randtime(minStep, maxStep);
	}
}

// Ajoute un stack de Sphere de feu-sorcier (448604) et son visuel (jusqu'a 3),
// utilise a la fois par le proc de Bonne s?rie et le generateur hors combat.
static void GrantSpellfireSphere(Unit* caster)
{
	Aura const* spheres = caster->GetAura(SPELL_MAGE_SPELLFIRE_SPHERE);
	uint8 const stacks = spheres ? spheres->GetStackAmount() : 0;
	if (stacks >= MAX_SPELLFIRE_SPHERES)
		return;

	caster->CastSpell(caster, SpellfireSphereVisuals[stacks], TRIGGERED_FULL_MASK);
	caster->CastSpell(caster, SPELL_MAGE_SPELLFIRE_SPHERE, TRIGGERED_FULL_MASK);
}

// 448601 - Spellfire Spheres
class spell_mage_spellfire_spheres : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_SPELLFIRE_SPHERE, SPELL_MAGE_SPELLFIRE_SPHERES_GENERATOR, SPELL_MAGE_HOT_STREAK });
	}

	static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
	{
		return spell_mage_hot_streak_ignite_marker::IsActive(eventInfo.GetProcSpell()) && roll_chance(25);
	}

	static void HandleProc(AuraScript const&, AuraEffect const* /*aurEff*/, ProcEventInfo const& eventInfo)
	{
		GrantSpellfireSphere(eventInfo.GetActor());
	}

	void OnApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_SPELLFIRE_SPHERES_GENERATOR, TRIGGERED_FULL_MASK);
	}

	void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		GetTarget()->RemoveAurasDueToSpell(SPELL_MAGE_SPELLFIRE_SPHERES_GENERATOR);
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_spellfire_spheres::CheckProc);
		OnEffectProc += AuraEffectProcFn(spell_mage_spellfire_spheres::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
		OnEffectApply += AuraEffectApplyFn(spell_mage_spellfire_spheres::OnApply, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_spellfire_spheres::OnRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
	}
};

// 449849 - Spellfire Spheres (generateur hors combat)
class spell_mage_spellfire_spheres_generator : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_SPELLFIRE_SPHERE });
	}

	void HandlePeriodic(AuraEffect const* /*aurEff*/)
	{
		Unit* target = GetTarget();
		if (target->IsInCombat())
			return;

		GrantSpellfireSphere(target);
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_spellfire_spheres_generator::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
	}
};

// Combustion du lanceur : celle des joueurs (190319) ou celle des PNJ (413004).
static Aura* GetCombustionAura(Unit const* unit)
{
	if (Aura* combustion = unit->GetAura(SPELL_MAGE_COMBUSTION))
		return combustion;

	return unit->GetAura(SPELL_MAGE_COMBUSTION_NPC);
}

// Retire toutes les spheres de feu-sorcier (aura 448604 et visuels) et renvoie leur nombre.
static uint8 ConsumeSpellfireSpheres(Unit* caster)
{
	Aura const* spheres = caster->GetAura(SPELL_MAGE_SPELLFIRE_SPHERE);
	uint8 const stacks = spheres ? spheres->GetStackAmount() : 0;

	caster->RemoveAurasDueToSpell(SPELL_MAGE_SPELLFIRE_SPHERE);
	for (uint32 visual : SpellfireSphereVisuals)
		caster->RemoveAurasDueToSpell(visual);

	return stacks;
}

// Puissance des sorts empruntee au maitre pour les invocations d'un PNJ. Elles n'ont aucun
// bonus de gardien (Guardian::SetBonusDamage n'est renseigne que pour un maitre joueur), et
// hors gardien leur SP de PNJ suit leur propre niveau : les sorts de joueur qu'elles lancent
// (BasePoints nuls, tout passe par le coefficient) prennent donc la SP du maitre a la place.
static void ApplySummonerSpellPower(Unit* caster, SpellInfo const* spellInfo, SpellEffectInfo const& spellEffectInfo, int32& flatMod)
{
	TempSummon* summon = caster->ToTempSummon();
	if (!summon)
		return;

	Unit* summoner = summon->GetSummonerUnit();
	if (!summoner || summoner->IsPlayer())
		return;

	SpellSchoolMask const schoolMask = spellInfo->GetSchoolMask();
	int32 const ownSpellPower = caster->SpellBaseDamageBonusDone(schoolMask);
	int32 const summonerSpellPower = summoner->SpellBaseDamageBonusDone(schoolMask);
	flatMod += int32((summonerSpellPower - ownSpellPower) * spellEffectInfo.BonusCoefficient);
}

// 448658 - Invocation: Arcane Phoenix (attached to 190319 - Combustion and 413004 - Combustion (PNJ))
// "Lorsque vous lancez Combustion, invoque un phenix arcanique pour vous aider au combat."
class spell_mage_invocation_arcane_phoenix : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_INVOCATION_ARCANE_PHOENIX, SPELL_MAGE_ARCANE_PHOENIX });
	}

	bool Load() override
	{
		return GetCaster()->HasAura(SPELL_MAGE_INVOCATION_ARCANE_PHOENIX);
	}

	// Apres le cast : l'aura de Combustion est deja posee, le phenix peut s'aligner sur sa duree.
	void SummonPhoenix() const
	{
		Unit* caster = GetCaster();

		// Un seul phenix : le precedent s'envole (voir spell_mage_arcane_phoenix::HandleRemove)
		caster->RemoveAurasDueToSpell(SPELL_MAGE_ARCANE_PHOENIX);
		caster->CastSpell(caster, SPELL_MAGE_ARCANE_PHOENIX, CastSpellExtraArgsInit{
			.TriggerFlags = TRIGGERED_FULL_MASK,
			.TriggeringSpell = GetSpell()
		});
	}

	void Register() override
	{
		AfterCast += SpellCastFn(spell_mage_invocation_arcane_phoenix::SummonPhoenix);
	}
};

// 448659 - Arcane Phoenix
// Invoque le phenix (effet 0) et pose sur le mage une aura qui dure autant que Combustion
// (effet 1, tic d'une seconde). Avec Codex des Haut-Soleil (449382), le phenix consomme a
// son arrivee toutes les spheres de feu-sorcier du mage : chacune augmente les degats des
// sorts du mage pendant Combustion (spell_mage_codex_of_the_sunstriders_damage).
class spell_mage_arcane_phoenix : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_SPELLFIRE_SPHERE, SPELL_MAGE_CODEX_OF_THE_SUNSTRIDERS });
	}

	void HandleApply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		Unit* target = GetTarget();

		// Combustion peut durer plus longtemps que l'aura (talents)
		if (Aura const* combustion = GetCombustionAura(target))
		{
			if (combustion->GetDuration() > GetDuration())
			{
				SetMaxDuration(combustion->GetDuration());
				SetDuration(combustion->GetDuration());
			}
		}

		if (target->HasAura(SPELL_MAGE_CODEX_OF_THE_SUNSTRIDERS))
			_consumedSpheres = ConsumeSpellfireSpheres(target);
	}

	// Combustion terminee (ou dissipee) : le phenix s'en va avec elle.
	void HandlePeriodic(AuraEffect const* /*aurEff*/)
	{
		if (!GetCombustionAura(GetTarget()))
			Remove();
	}

	// Le phenix se dissout (npc_mage_arcane_phoenix::DoAction).
	void HandleRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		Unit* target = GetTarget();

		std::list<Creature*> phoenixes;
		target->GetCreatureListWithEntryInGrid(phoenixes, NPC_MAGE_ARCANE_PHOENIX, 200.f);
		for (Creature* phoenix : phoenixes)
			if (TempSummon* summon = phoenix->ToTempSummon())
				if (summon->GetSummonerGUID() == target->GetGUID())
					if (CreatureAI* ai = summon->AI())
						ai->DoAction(ACTION_MAGE_ARCANE_PHOENIX_LEAVE);
	}

	void Register() override
	{
		AfterEffectApply += AuraEffectApplyFn(spell_mage_arcane_phoenix::HandleApply, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_arcane_phoenix::HandlePeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY);
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_arcane_phoenix::HandleRemove, EFFECT_1, SPELL_AURA_PERIODIC_DUMMY, AURA_EFFECT_HANDLE_REAL);
	}

	uint8 _consumedSpheres = 0;

public:
	// Spheres consommees par le phenix actuel du mage (0 sans phenix ou sans Codex).
	static uint8 GetConsumedSpheres(Unit const* owner)
	{
		if (Aura const* aura = owner->GetAura(SPELL_MAGE_ARCANE_PHOENIX))
			if (spell_mage_arcane_phoenix const* script = aura->GetScript<spell_mage_arcane_phoenix>())
				return script->_consumedSpheres;
		return 0;
	}
};

// 449382 - Codex of the Sunstriders
// "Chaque sphere consommee augmente vos degats des sorts pendant Combustion de $s2 %."
// Les PNJ n'ont pas de spellmods : le bonus est applique sur les degats directs des sorts,
// tant que le phenix (donc Combustion) est la.
class spell_mage_codex_of_the_sunstriders_damage : public UnitScript
{
public:
	spell_mage_codex_of_the_sunstriders_damage() : UnitScript("spell_mage_codex_of_the_sunstriders_damage") { }

	void ModifySpellDamageTaken(Unit* /*target*/, Unit* attacker, int32& damage, SpellInfo const* /*spellInfo*/) override
	{
		if (!attacker || damage <= 0)
			return;

		AuraEffect const* codex = attacker->GetAuraEffect(SPELL_MAGE_CODEX_OF_THE_SUNSTRIDERS, EFFECT_1);
		if (!codex)
			return;

		if (uint8 const spheres = spell_mage_arcane_phoenix::GetConsumedSpheres(attacker))
			AddPct(damage, spheres * codex->GetAmount());
	}
};

// 450461 - Pyroblast (Phenix arcanique)
// BasePoints nuls, tout passe par le coefficient : le phenix d'un PNJ prend la SP de son maitre.
class spell_mage_arcane_phoenix_pyroblast : public SpellScript
{
	void CalculateDamage(SpellEffectInfo const& spellEffectInfo, Unit const* /*victim*/, int32& /*damage*/, int32& flatMod, float& /*pctMod*/) const
	{
		ApplySummonerSpellPower(GetCaster(), GetSpellInfo(), spellEffectInfo, flatMod);
	}

	void Register() override
	{
		CalcDamage += SpellCalcDamageFn(spell_mage_arcane_phoenix_pyroblast::CalculateDamage);
	}
};

// 223453 - Arcane Phoenix
// Plane au-dessus de son maitre pendant Combustion et lance Explosion pyrotechnique
// (450461) en boucle sur la cible de celui-ci.
struct npc_mage_arcane_phoenix : public ScriptedAI
{
	npc_mage_arcane_phoenix(Creature* creature) : ScriptedAI(creature) { }

	void IsSummonedBy(WorldObject* summoner) override
	{
		Unit* owner = summoner->ToUnit();
		if (!owner)
			return;

		_ownerGUID = owner->GetGUID();

		// Sa duree est celle de l'aura Phenix arcanique (448659), alignee sur Combustion
		if (TempSummon* summon = me->ToTempSummon())
			summon->SetTempSummonType(TEMPSUMMON_MANUAL_DESPAWN);

		me->SetFaction(owner->GetFaction());
		me->SetUnitFlag(UNIT_FLAG_NON_ATTACKABLE);
		me->SetReactState(REACT_PASSIVE);

		// En vol, en levitation au-dessus du sol. Son gabarit est FLOATING | SESSILE : le
		// core coupe la gravite sans changer l'AnimTier, et ne le met jamais a jour sur une
		// creature enracinee. On force donc l'animation de vol (aussi dans creature_template_addon).
		me->SetCanFly(true);
		me->SetDisableGravity(true);
		me->SetHoverHeight(HOVER_HEIGHT);
		me->SetHover(true);
		me->SetAnimTier(AnimTier::Fly);
		me->GetMotionMaster()->MoveFollow(owner, PET_FOLLOW_DIST, PET_FOLLOW_ANGLE);

		// Apparition
		DoCastSelf(SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_IN, TRIGGERED_FULL_MASK);
	}

	// Depart (fin de Combustion) : court delai (452714), puis dissolution (452042).
	void DoAction(int32 action) override
	{
		if (action != ACTION_MAGE_ARCANE_PHOENIX_LEAVE || _leaving)
			return;

		_leaving = true;
		me->InterruptNonMeleeSpells(false);
		me->GetMotionMaster()->Clear();
		me->StopMoving();
		DoCastSelf(SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_DELAY, TRIGGERED_FULL_MASK);
		me->DespawnOrUnsummon(LEAVE_DESPAWN_DELAY);
	}

	void UpdateAI(uint32 diff) override
	{
		Unit* owner = ObjectAccessor::GetUnit(*me, _ownerGUID);
		if (!owner || !owner->IsAlive())
		{
			me->DespawnOrUnsummon();
			return;
		}

		if (_leaving)
		{
			// Fin du delai : il se dissout
			if (!_dissolved && !me->HasAura(SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_DELAY))
			{
				DoCastSelf(SPELL_MAGE_ARCANE_PHOENIX_DISSOLVE_OUT, TRIGGERED_FULL_MASK);
				_dissolved = true;
			}
			return;
		}

		// Aura retiree sans passer par HandleRemove (ne devrait pas arriver)
		if (!owner->HasAura(SPELL_MAGE_ARCANE_PHOENIX))
		{
			DoAction(ACTION_MAGE_ARCANE_PHOENIX_LEAVE);
			return;
		}

		if (_castTimer > diff)
		{
			_castTimer -= diff;
			return;
		}

		_castTimer = PYROBLAST_INTERVAL_MS;

		Unit* victim = owner->GetVictim();
		if (!victim || !me->IsValidAttackTarget(victim) || !me->IsWithinDistInMap(victim, 40.f))
			return;

		// Tourne vers le joueur et tire directement sur lui
		me->SetFacingToObject(victim);
		me->CastSpell(victim, SPELL_MAGE_ARCANE_PHOENIX_PYROBLAST, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
	}

	// Ni poursuite ni retour au point d'apparition : il reste aupres de son maitre
	void AttackStart(Unit* /*who*/) override { }
	void EnterEvadeMode(EvadeReason /*why*/) override { }

private:
	static constexpr Milliseconds LEAVE_DESPAWN_DELAY = 2500ms;
	static constexpr uint32 PYROBLAST_INTERVAL_MS = 1500;
	static constexpr float HOVER_HEIGHT = 4.f;

	ObjectGuid _ownerGUID;
	uint32 _castTimer = 1000;
	bool _leaving = false;
	bool _dissolved = false;
};

// 443739 - Splintering Sorcery
class spell_mage_splintering_sorcery : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FROST_SPLINTER, SPELL_MAGE_ARCANE_SPLINTER });
	}

	static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
	{
		SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
		if (!spellInfo)
			return false;

		// Cible principale uniquement : un sort multi-cible (Arcane Barrage)
		// lancerait sinon une salve complete par cible touchee.
		if (Spell const* procSpell = eventInfo.GetProcSpell())
			if (Unit const* actionTarget = eventInfo.GetActionTarget())
				if (ObjectGuid const mainTarget = procSpell->m_targets.GetObjectTargetGUID(); !mainTarget.IsEmpty() && actionTarget->GetGUID() != mainTarget)
					return false;

		switch (spellInfo->Id)
		{
			// Frost
			case SPELL_MAGE_FROSTBOLT:
			case SPELL_MAGE_FLURRY:
			case SPELL_MAGE_FLURRY_NPC:
			case SPELL_MAGE_FROSTFIRE_BOLT:
				return true;
			// Arcane
			case SPELL_MAGE_ARCANE_MISSILES:
			case SPELL_MAGE_ARCANE_BLAST_NPC:
			case SPELL_MAGE_ARCANE_BARRAGE_NPC:
				return true;
			default:
				return false;
		}
	}

	static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
	{
		Unit* caster = eventInfo.GetActor();
		Unit* target = eventInfo.GetActionTarget();
		if (!caster || !target)
			return;

		Aura const* aura = aurEff->GetBase();
		AuraEffect const* minEff = aura->GetEffect(EFFECT_1);
		AuraEffect const* maxEff = aura->GetEffect(EFFECT_2);
		if (!minEff || !maxEff)
			return;

		uint32 splinter = eventInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_FROST
			? SPELL_MAGE_FROST_SPLINTER
			: SPELL_MAGE_ARCANE_SPLINTER;

		uint32 count = urand(uint32(minEff->GetAmount()), uint32(maxEff->GetAmount()));

		ScheduleSplinterSalvo(caster, target, splinter, count);
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_splintering_sorcery::CheckProc);
		OnEffectProc += AuraEffectProcFn(spell_mage_splintering_sorcery::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 1280165 - Augury Abounds
// "Conjurer un ou plusieurs splinters a 10 % de chances de conjurer a la place
// une salve de 8 splinters." Le tirage se fait une fois par conjuration dans
// ScheduleSplinterSalvo : l'aura ne doit plus proc sur chaque splinter (sinon
// 8 splinters ajoutes en plus, et des salves qui s'enchainent toutes seules).
class spell_mage_augury_abounds : public AuraScript
{
	static bool CheckProc(AuraScript const&, ProcEventInfo const& /*eventInfo*/)
	{
		return false;
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_augury_abounds::CheckProc);
	}
};

// 444483 - Controlled Instincts
class spell_mage_controlled_instincts : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
        ({
            SPELL_MAGE_CONTROLLED_INSTINCTS_FROST,
            SPELL_MAGE_CONTROLLED_INSTINCTS_ARCANE,
            SPELL_MAGE_CONTROLLED_INSTINCTS_DFROST,
            SPELL_MAGE_CONTROLLED_INSTINCTS_DARCANE,
        });
	}

	static bool CheckProc(AuraScript const&, ProcEventInfo const& eventInfo)
	{
        SpellInfo const* spellInfo = eventInfo.GetSpellInfo();

        uint32 splinter = eventInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_FROST
            ? SPELL_MAGE_FROST_SPLINTER
            : SPELL_MAGE_ARCANE_SPLINTER;

		return spellInfo && spellInfo->Id == splinter && eventInfo.GetDamageInfo();
	}

	static void HandleProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
	{
		Unit* caster = eventInfo.GetActor();
		Unit* target = eventInfo.GetActionTarget();
		if (!caster || !target)
			return;

		bool const isFrost = (eventInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_FROST) != 0;

		// Arcane : EFFECT_0 (Apply Aura Dummy, 40). Frost : EFFECT_3 est un
		// SPELL_EFFECT_DUMMY (pas une aura) : il n'a pas d'AuraEffect, la valeur
		// (60) se lit dans le SpellInfo.
		SpellEffectValue const pct = isFrost
			? aurEff->GetSpellInfo()->GetEffect(EFFECT_3).CalcValue(caster)
			: aurEff->GetAmount();

		int32 const cleaveDamage = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), pct);
		if (cleaveDamage <= 0)
			return;

        uint32 debuff = eventInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_FROST
            ? SPELL_MAGE_CONTROLLED_INSTINCTS_DFROST
            : SPELL_MAGE_CONTROLLED_INSTINCTS_DARCANE;

		caster->CastSpell(target, debuff, aurEff);

		CastSpellExtraArgs args(aurEff);
		args.AddSpellMod(SPELLVALUE_BASE_POINT0, cleaveDamage);
		// Declenche complet (comme les splinters) pour ne pas echouer sur GCD,
		// silence ou cast en cours ; les procs restent autorises.
		args.SetTriggerFlags(TriggerCastFlags(TRIGGERED_FULL_MASK & ~TRIGGERED_DISALLOW_PROC_EVENTS));

        uint32 damage = eventInfo.GetSchoolMask() & SPELL_SCHOOL_MASK_FROST
            ? SPELL_MAGE_CONTROLLED_INSTINCTS_FROST
            : SPELL_MAGE_CONTROLLED_INSTINCTS_ARCANE;

		caster->CastSpell(target, damage, args);
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_controlled_instincts::CheckProc);
		OnEffectProc += AuraEffectProcFn(spell_mage_controlled_instincts::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 199786 - Glacial Spike (Pointe glaciaire)
// Consomme tous les Icicles, le buff de disponibilite et les visuels au moment
// du cast. Sur impact, applique 3 stacks de Freezing sur la cible.
class spell_mage_glacial_spike : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_ICICLES_BUFF, SPELL_MAGE_GLACIAL_SPIKE_BUFF, SPELL_MAGE_FREEZING });
	}

	void ConsumeIcicles()
	{
		Unit* caster = GetCaster();
		if (!caster)
			return;

		caster->RemoveAurasDueToSpell(SPELL_MAGE_ICICLES_BUFF);
		caster->RemoveAurasDueToSpell(SPELL_MAGE_GLACIAL_SPIKE_BUFF);
		for (uint32 visual : IcicleVisuals)
			caster->RemoveAurasDueToSpell(visual);
	}

	void ApplyFreezing(SpellEffIndex /*effIndex*/)
	{
		Unit* caster = GetCaster();
		Unit* target = GetHitUnit();
		if (!caster || !target)
			return;

		// Applique 3 stacks de Freezing en un seul cast (les stacks viennent
		// d'une regle de StackAmount sur l'aura, donc on cast 3 fois).
		for (uint8 i = 0; i < 3; ++i)
			caster->CastSpell(target, SPELL_MAGE_FREEZING, TRIGGERED_FULL_MASK);
	}

	void Register() override
	{
		AfterCast += SpellCastFn(spell_mage_glacial_spike::ConsumeIcicles);
		OnEffectHitTarget += SpellEffectFn(spell_mage_glacial_spike::ApplyFreezing, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 1246832 - Icicles (Glacons) - talent passif
// Tick toutes les 6s : en combat, ajoute un visuel d'icicle et empile le buff
// Icicles. Au 5e stack, applique le buff Glacial Spike pour rendre Pointe
// glaciaire disponible.
class spell_mage_icicle : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_ICICLES_BUFF, SPELL_MAGE_GLACIAL_SPIKE_BUFF });
	}

	void HandlePeriodic(AuraEffect const* /*aurEff*/)
	{
		Unit* target = GetTarget();
		if (!target->IsInCombat())
			return;

		Aura const* icicles = target->GetAura(SPELL_MAGE_ICICLES_BUFF);
		uint8 const stacks = icicles ? icicles->GetStackAmount() : 0;

		// Cap atteint : le buff Glacial Spike est deja la, on attend la conso.
		if (stacks >= MAX_ICICLES)
			return;

		target->CastSpell(target, IcicleVisuals[stacks], TRIGGERED_FULL_MASK);
		target->CastSpell(target, SPELL_MAGE_ICICLES_BUFF, TRIGGERED_FULL_MASK);

		if (stacks + 1 == MAX_ICICLES)
			target->CastSpell(target, SPELL_MAGE_GLACIAL_SPIKE_BUFF, TRIGGERED_FULL_MASK);
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_icicle::HandlePeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
	}
};

// 12846 - Ignite
class spell_mage_ignite : public AuraScript
{
	// Les PNJ n'ont pas de maitrise : le montant de l'aura (BasePoints seuls)
	// ne veut rien dire pour eux, on applique un pourcentage fixe.
	static constexpr SpellEffectValue NPC_IGNITE_PCT = 40;

	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_HOT_STREAK, SPELL_MAGE_PYROBLAST, SPELL_MAGE_FLAMESTRIKE })
			&& ValidateSpellEffect({ { SPELL_MAGE_IGNITE, EFFECT_0 } })
			&& sSpellMgr->AssertSpellInfo(SPELL_MAGE_IGNITE, DIFFICULTY_NONE)->GetEffect(EFFECT_0).GetPeriodicTickCount() > 0;
	}

	bool CheckProc(ProcEventInfo& eventInfo)
	{
		DamageInfo* damageInfo = eventInfo.GetDamageInfo();
		if (!damageInfo || !damageInfo->GetDamage())
			return false;

		SpellInfo const* spellInfo = eventInfo.GetSpellInfo();
		if (!spellInfo || spellInfo->Id == SPELL_MAGE_IGNITE)
			return false;

		// spell_proc ne filtre plus la famille (2026_11_10_01_world_mage_ignite_npc) :
		// les sorts de feu des PNJ (famille 0) doivent passer.
		if (GetTarget()->IsCreature())
			return (damageInfo->GetSchoolMask() & SPELL_SCHOOL_MASK_FIRE) != 0;

		// Joueurs : filtre d'origine, celui du SpellClassMask de l'effet.
		flag128 const& classMask = GetSpellInfo()->GetEffect(EFFECT_0).SpellClassMask;
		return !classMask || spellInfo->IsAffected(SPELLFAMILY_MAGE, classMask);
	}

	void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
	{
		PreventDefaultAction();

		SpellEffectInfo const& igniteDot = sSpellMgr->AssertSpellInfo(SPELL_MAGE_IGNITE, GetCastDifficulty())->GetEffect(EFFECT_0);
		SpellEffectValue pct = GetTarget()->IsCreature() ? NPC_IGNITE_PCT : aurEff->GetAmount();

		if (spell_mage_hot_streak_ignite_marker::IsActive(eventInfo.GetProcSpell()))
			pct *= 2;

		SpellEffectValue amount = CalculatePct(eventInfo.GetDamageInfo()->GetDamage(), pct) / igniteDot.GetPeriodicTickCount();

		CastSpellExtraArgs args(aurEff);
		args.AddSpellMod(SPELLVALUE_BASE_POINT0, amount);
		eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_IGNITE, args);
	}

	void Register() override
	{
		DoCheckProc += AuraCheckProcFn(spell_mage_ignite::CheckProc);
		OnEffectProc += AuraEffectProcFn(spell_mage_ignite::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 203286 - Greater Pyroblast
// L'effet 0 (DAMAGE_FROM_MAX_HEALTH_PCT) a une valeur nulle dans les DB2 : le
// pourcentage (30) est porte par l'effet 1 (Dummy, script serveur Blizzard).
class spell_mage_greater_pyroblast : public SpellScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		return ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
	}

	void HandleDamage(SpellEffIndex /*effIndex*/)
	{
		float const pct = float(GetEffectInfo(EFFECT_1).CalcValue(GetCaster()));
		uint64 const damage = GetHitUnit()->CountPctFromMaxHealth(pct);
		SetHitDamage(int32(std::min<uint64>(damage, std::numeric_limits<int32>::max())));
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_greater_pyroblast::HandleDamage, EFFECT_0, SPELL_EFFECT_DAMAGE_FROM_MAX_HEALTH_PCT);
	}
};

// 1217359 - Ignition Burst (attached to 458964 - Heat Shimmer)
class spell_mage_ignition_burst : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_IGNITION_BURST });
	}

	bool Load() override
	{
		return !GetCaster()->HasAura(SPELL_MAGE_IGNITION_BURST);
	}

	static void PreventAura(SpellScript const&, WorldObject*& target)
	{
		target = nullptr;
	}

	void Register() override
	{
		OnObjectTargetSelect += SpellObjectTargetSelectFn(spell_mage_ignition_burst::PreventAura, EFFECT_1, TARGET_UNIT_CASTER);
	}
};

// 37447 - Improved Mana Gems
// 61062 - Improved Mana Gems
class spell_mage_imp_mana_gems : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_MANA_SURGE });
	}

	void HandleProc(AuraEffect* /*aurEff*/, ProcEventInfo& eventInfo)
	{
		PreventDefaultAction();
		eventInfo.GetActor()->CastSpell(nullptr, SPELL_MAGE_MANA_SURGE, true);
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_imp_mana_gems::HandleProc, EFFECT_1, SPELL_AURA_DUMMY);
	}
};

// 383967 - Improved Combustion (attached to 190319 - Combustion)
class spell_mage_improved_combustion : public AuraScript
{
	bool Load() override
	{
		return GetUnitOwner()->HasAura(SPELL_MAGE_IMPROVED_COMBUSTION);
	}

	void CalcAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool const& /*canBeRecalculated*/) const
	{
		if (AuraEffect const* amountHolder = GetEffect(EFFECT_2))
		{
			int32 critRating = GetUnitOwner()->ToPlayer()->m_activePlayerData->CombatRatings[CR_CRIT_SPELL];
			amount = CalculatePct(critRating, amountHolder->GetAmount());
		}
	}

	void UpdatePeriodic(AuraEffect const* aurEff) const
	{
		if (AuraEffect* bonus = GetEffect(EFFECT_1))
			bonus->RecalculateAmount(aurEff);
	}

	void Register() override
	{
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_improved_combustion::CalcAmount, EFFECT_1, SPELL_AURA_MOD_RATING);
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_improved_combustion::UpdatePeriodic, EFFECT_2, SPELL_AURA_PERIODIC_DUMMY);
	}
};

// 383604 - Improved Scorch
class spell_mage_improved_scorch : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_IMPROVED_SCORCH, SPELL_MAGE_HEAT_SHIMMER });
	}

	static bool CheckProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
	{
		return eventInfo.GetActionTarget()->HealthBelowPct(aurEff->GetAmount()) || eventInfo.GetActor()->HasAura(SPELL_MAGE_HEAT_SHIMMER);
	}

	void HandleProc(AuraEffect const* aurEff, ProcEventInfo const& eventInfo) const
	{
		eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_IMPROVED_SCORCH, CastSpellExtraArgsInit{
			.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
			.TriggeringAura = aurEff
		});
	}

	void Register() override
	{
		DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_improved_scorch::CheckProc, EFFECT_0, SPELL_AURA_DUMMY);
		OnEffectProc += AuraEffectProcFn(spell_mage_improved_scorch::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// 1463 - Incanter's Flow
class spell_mage_incanters_flow : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_INCANTERS_FLOW });
	}

	void HandlePeriodicTick(AuraEffect const* /*aurEff*/)
	{
		// Incanter's flow should not cycle out of combat
		if (!GetTarget()->IsInCombat())
			return;

		if (Aura* aura = GetTarget()->GetAura(SPELL_MAGE_INCANTERS_FLOW))
		{
			uint32 stacks = aura->GetStackAmount();

			// Force always to values between 1 and 5
			if ((modifier == -1 && stacks == 1) || (modifier == 1 && stacks == 5))
			{
				modifier *= -1;
				return;
			}

			aura->ModStackAmount(modifier);
		}
		else
			GetTarget()->CastSpell(GetTarget(), SPELL_MAGE_INCANTERS_FLOW, true);
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_incanters_flow::HandlePeriodicTick, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
	}

private:
	int8 modifier = 1;
};

// 44457 - Living Bomb
class spell_mage_living_bomb : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_PERIODIC });
	}

	void HandleDummy(SpellEffIndex effIndex)
	{
		PreventHitDefaultEffect(effIndex);
		GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_LIVING_BOMB_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT2, 1));
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_living_bomb::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 44461 - Living Bomb
class spell_mage_living_bomb_explosion : public SpellScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		return spellInfo->NeedsExplicitUnitTarget() && ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_PERIODIC });
	}

	void FilterTargets(std::list<WorldObject*>& targets)
	{
		targets.remove(GetExplTargetWorldObject());
	}

	void HandleSpread(SpellEffIndex /*effIndex*/)
	{
		if (GetSpellValue()->EffectBasePoints[EFFECT_0] > 0)
			GetCaster()->CastSpell(GetHitUnit(), SPELL_MAGE_LIVING_BOMB_PERIODIC, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT2, 0));
	}

	void Register() override
	{
		OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_living_bomb_explosion::FilterTargets, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
		OnEffectHitTarget += SpellEffectFn(spell_mage_living_bomb_explosion::HandleSpread, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 217694 - Living Bomb
class spell_mage_living_bomb_periodic : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_LIVING_BOMB_EXPLOSION });
	}

	void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
	{
		if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
			return;

		if (Unit* caster = GetCaster())
			caster->CastSpell(GetTarget(), SPELL_MAGE_LIVING_BOMB_EXPLOSION, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, aurEff->GetAmount()));
	}

	void Register() override
	{
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_living_bomb_periodic::AfterRemove, EFFECT_2, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
	}
};

// 153561 - Meteor
class spell_mage_meteor : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_METEOR_AREATRIGGER });
	}

	void EffectHit(SpellEffIndex /*effIndex*/)
	{
		GetCaster()->CastSpell(*GetHitDest(), SPELL_MAGE_METEOR_AREATRIGGER, CastSpellExtraArgsInit{
			.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
			.TriggeringSpell = GetSpell()
		});
	}

	void Register() override
	{
		OnEffectHit += SpellEffectFn(spell_mage_meteor::EffectHit, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

// 177345 - Meteor
// Id - 3467
struct at_mage_meteor : public AreaTriggerAI
{
	using AreaTriggerAI::AreaTriggerAI;

	void OnRemove() override
	{
		if (Unit* caster = at->GetCaster())
			caster->CastSpell(at->GetPosition(), SPELL_MAGE_METEOR_MISSILE);
	}
};

// 175396 - Meteor Burn
// Id - 1712
struct at_mage_meteor_burn : public AreaTriggerAI
{
	using AreaTriggerAI::AreaTriggerAI;

	void OnUnitEnter(Unit* unit) override
	{
		if (Unit* caster = at->GetCaster())
			if (caster->IsValidAttackTarget(unit))
				caster->CastSpell(unit, SPELL_MAGE_METEOR_BURN_DAMAGE, TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR);
	}

	void OnUnitExit(Unit* unit, AreaTriggerExitReason /*reason*/) override
	{
		unit->RemoveAurasDueToSpell(SPELL_MAGE_METEOR_BURN_DAMAGE, at->GetCasterGuid());
	}
};

// 457803 - Molten Fury
class spell_mage_molten_fury : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_MOLTEN_FURY });
	}

	static void HandleEffectProc(AuraScript const&, AuraEffect const* aurEff, ProcEventInfo const& eventInfo)
	{
		if (!eventInfo.GetActionTarget()->HealthAbovePct(aurEff->GetAmount()))
			eventInfo.GetActor()->CastSpell(eventInfo.GetActionTarget(), SPELL_MAGE_MOLTEN_FURY, CastSpellExtraArgsInit{
				.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
				.TriggeringAura = aurEff
			});
		else
			eventInfo.GetActionTarget()->RemoveAurasDueToSpell(SPELL_MAGE_MOLTEN_FURY, eventInfo.GetActor()->GetGUID());
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_molten_fury::HandleEffectProc, EFFECT_0, SPELL_AURA_DUMMY);
	}
};

// Echelonne `orbAmount` casts de `orbSpell` sur le caster lui-meme,
// avec un intervalle fixe de `period` ms entre chaque orbe.
inline void ScheduleOrbSalvo(Unit* caster, uint32 orbSpell, uint8 orbAmount, Milliseconds period)
{
	Milliseconds offset = 0ms;

	for (uint8 i = 0; i < orbAmount; ++i)
	{
		caster->m_Events.AddEventAtOffset([caster, orbSpell]()
		{
			caster->CastSpell(caster, orbSpell, TRIGGERED_FULL_MASK);
		}, offset);

		offset += period;
	}
}

// 153626 - Orb Mastery
// 440458 - Orb Mastery
class spell_mage_arcane_orb : public SpellScript
{
	enum
	{
		SPELL_MAGE_ARCANE_ORB           = 153626,
		SPELL_MAGE_ARCANE_ORB_NPC       = 440458,

		SPELL_MAGE_CLEARCASTING_BUFF    = 263725,

		SPELL_MAGE_ORB_MASTERY_TALENT   = 1243435,
	};

	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_MAGE_ARCANE_ORB,
			SPELL_MAGE_ARCANE_ORB_NPC,
			SPELL_MAGE_CLEARCASTING_BUFF,
			SPELL_MAGE_ORB_MASTERY_TALENT
		});
	}

	void HandleDummy(SpellEffIndex /*effIndex*/)
	{
		Unit* caster = GetCaster();
		if (!caster || !caster->HasAura(SPELL_MAGE_CLEARCASTING_BUFF) || !caster->HasAura(SPELL_MAGE_ORB_MASTERY_TALENT))
			return;

		SpellInfo const* spellInfo = sSpellMgr->AssertSpellInfo(SPELL_MAGE_ORB_MASTERY_TALENT, DIFFICULTY_NONE);
		uint8 const orbAmount = static_cast<uint8>(spellInfo->GetEffect(EFFECT_0).CalcValue());
		//Milliseconds const period = Milliseconds(static_cast<int32>(spellInfo->GetEffect(EFFECT_1).CalcValue()));
		uint32 const orbSpell = caster->IsCreature() ? SPELL_MAGE_ARCANE_ORB_NPC : SPELL_MAGE_ARCANE_ORB;

		ScheduleOrbSalvo(caster, orbSpell, orbAmount, 325ms);
	}

	void ConsumeClearCasting()
	{
		Unit* caster = GetCaster();
		if (Aura* aura = caster->GetAura(SPELL_MAGE_CLEARCASTING_BUFF))
			aura->ModStackAmount(-1);
	}

	void Register() override
	{
		OnEffectLaunch += SpellEffectFn(spell_mage_arcane_orb::HandleDummy, EFFECT_0, SPELL_EFFECT_CREATE_AREATRIGGER);
		AfterCast += SpellCastFn(spell_mage_arcane_orb::ConsumeClearCasting);
	}
};

enum SilvermoonPolymorph
{
	NPC_AUROSALIA       = 18744
};

/// @todo move out of here and rename - not a mage spell
// 32826 - Polymorph (Visual)
class spell_mage_polymorph_visual : public SpellScript
{
	static const uint32 PolymorhForms[6];

	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo(PolymorhForms);
	}

	void HandleDummy(SpellEffIndex /*effIndex*/)
	{
		if (Unit* target = GetCaster()->FindNearestCreature(NPC_AUROSALIA, 30.0f))
			if (target->GetTypeId() == TYPEID_UNIT)
				target->CastSpell(target, PolymorhForms[urand(0, 5)], true);
	}

	void Register() override
	{
		// add dummy effect spell handler to Polymorph visual
		OnEffectHitTarget += SpellEffectFn(spell_mage_polymorph_visual::HandleDummy, EFFECT_0, SPELL_EFFECT_DUMMY);
	}
};

uint32 const spell_mage_polymorph_visual::PolymorhForms[6] =
{
	SPELL_MAGE_SQUIRREL_FORM,
	SPELL_MAGE_GIRAFFE_FORM,
	SPELL_MAGE_SERPENT_FORM,
	SPELL_MAGE_DRAGONHAWK_FORM,
	SPELL_MAGE_WORGEN_FORM,
	SPELL_MAGE_SHEEP_FORM
};

// 235450 - Prismatic Barrier
class spell_mage_prismatic_barrier : public AuraScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		return ValidateSpellEffect({ { spellInfo->Id, EFFECT_5 } });
	}

	void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated)
	{
		canBeRecalculated = false;
		if (Unit* caster = GetCaster())
			amount = CalculatePct(caster->GetMaxHealth(), GetEffectInfo(EFFECT_5).CalcValue(caster));
	}

	void Register() override
	{
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_prismatic_barrier::CalculateAmount, EFFECT_0, SPELL_AURA_SCHOOL_ABSORB);
	}
};

// 1295924 - Prismatic Bolt
class spell_mage_prismatic_bolt : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE });
	}

	void ConsumeOverride()
	{
		GetCaster()->RemoveAurasDueToSpell(SPELL_MAGE_PRISMATIC_BOLT_OVERRIDE);
	}

	void Register() override
	{
		AfterCast += SpellCastFn(spell_mage_prismatic_bolt::ConsumeOverride);
	}
};

// 1295939 - Prismatic Bolt (zone)
class spell_mage_prismatic_bolt_area : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellEffect({ { SPELL_MAGE_PRISMATIC_BOLT, EFFECT_3 } });
	}

	// Seuls les "autres adversaires proches" subissent la zone
	void ExcludePrimaryTarget(std::list<WorldObject*>& targets)
	{
		if (Unit* primary = GetExplTargetUnit())
			targets.remove(primary);
	}

	// Degats reduits au-dela de N cibles (EFFECT_3 de Trait prismatique)
	void HandleTargetCap(SpellEffIndex /*effIndex*/)
	{
		int32 const cap = sSpellMgr->AssertSpellInfo(SPELL_MAGE_PRISMATIC_BOLT, GetCastDifficulty())->GetEffect(EFFECT_3).CalcValueAsInt(GetCaster());
		int64 const count = GetUnitTargetCountForEffect(EFFECT_1);
		if (cap > 0 && count > cap)
			SetHitDamage(int32(GetHitDamage() * std::sqrt(float(cap) / float(count))));
	}

	void Register() override
	{
		OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_prismatic_bolt_area::ExcludePrimaryTarget, EFFECT_1, TARGET_UNIT_DEST_AREA_ENEMY);
		OnEffectHitTarget += SpellEffectFn(spell_mage_prismatic_bolt_area::HandleTargetCap, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 157642 - Pyrotechnics
class spell_mage_pyrotechnics : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_PYROTECHNICS });
	}

	void HandleProc(AuraEffect const* /*aurEff*/, ProcEventInfo const& procInfo)
	{
		if (procInfo.GetHitMask() & PROC_HIT_CRITICAL)
		{
			PreventDefaultAction();
			procInfo.GetActor()->RemoveAurasDueToSpell(SPELL_MAGE_PYROTECHNICS);
		}
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_pyrotechnics::HandleProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
	}
};

// 376103 - Radiant Spark
class spell_mage_radiant_spark : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER });
	}

	bool CheckProc(AuraEffect const* /*aurEff*/, ProcEventInfo& procInfo)
	{
		return !procInfo.GetActor()->HasAura(SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER, GetCasterGUID());
	}

	void HandleProc(AuraEffect* aurEff, ProcEventInfo& procInfo)
	{
		Aura* vulnerability = procInfo.GetActionTarget()->GetAura(aurEff->GetSpellEffectInfo().TriggerSpell, GetCasterGUID());
		if (vulnerability && vulnerability->GetStackAmount() == vulnerability->CalcMaxStackAmount())
		{
			PreventDefaultAction();
			vulnerability->Remove();
			procInfo.GetActor()->CastSpell(procInfo.GetActor(), SPELL_MAGE_RADIANT_SPARK_PROC_BLOCKER, true);
		}
	}

	void Register() override
	{
		DoCheckEffectProc += AuraCheckEffectProcFn(spell_mage_radiant_spark::CheckProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
		OnEffectProc += AuraEffectProcFn(spell_mage_radiant_spark::HandleProc, EFFECT_2, SPELL_AURA_PROC_TRIGGER_SPELL);
	}
};

// 205021 - Ray of Frost
class spell_mage_ray_of_frost : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo ({ SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST });
	}

	void HandleOnHit()
	{
		if (Unit* caster = GetCaster())
			caster->CastSpell(caster, SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST, TRIGGERED_IGNORE_CAST_IN_PROGRESS);
	}

	void Register() override
	{
		OnHit += SpellHitFn(spell_mage_ray_of_frost::HandleOnHit);
	}
};

class spell_mage_ray_of_frost_aura : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo ({ SPELL_MAGE_RAY_OF_FROST_BONUS, SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST });
	}

	void HandleEffectPeriodic(AuraEffect const* aurEff)
	{
		if (Unit* caster = GetCaster())
		{
			if (aurEff->GetTickNumber() > 1) // First tick should deal base damage
			   caster->CastSpell(caster, SPELL_MAGE_RAY_OF_FROST_BONUS, true);
		}
	}

	void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		if (Unit* caster = GetCaster())
			caster->RemoveAurasDueToSpell(SPELL_MAGE_RAY_OF_FROST_FINGERS_OF_FROST);
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ray_of_frost_aura::HandleEffectPeriodic, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE);
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_ray_of_frost_aura::OnRemove, EFFECT_1, SPELL_AURA_PERIODIC_DAMAGE, AURA_EFFECT_HANDLE_REAL);
	}
};

// 5143 - Arcane Missiles
class spell_mage_arcane_missiles : public AuraScript
{
	void ConsumeClearCasting(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		Unit* caster = GetCaster();
		if (Aura* aura = caster->GetAura(SPELL_MAGE_CLEARCASTING_BUFF))
			aura->ModStackAmount(-1);
	}

	void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
	{
		Unit* caster = GetCaster();
		Unit* target = GetTarget();

		if (caster && target)
		{
			caster->CastSpell(target, SPELL_MAGE_ARCANE_MISSILES_DAMAGE, CastSpellExtraArgsInit
				{
					.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR
				});

			// Salve arcanique : chaque vague ajoute un stack (20 max)
			if (caster->HasAura(SPELL_MAGE_ARCANE_SALVO_TALENT))
				caster->CastSpell(caster, SPELL_MAGE_ARCANE_SALVO, TRIGGERED_FULL_MASK);
		}
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_arcane_missiles::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY);
		OnEffectRemove += AuraEffectRemoveFn(spell_mage_arcane_missiles::ConsumeClearCasting, EFFECT_0, SPELL_AURA_PERIODIC_DUMMY, AuraEffectHandleModes::AURA_EFFECT_HANDLE_REAL);
	}
};

// 136511 - Ring of Frost
class spell_mage_ring_of_frost : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_SUMMON, SPELL_MAGE_RING_OF_FROST_FREEZE })
			&& ValidateSpellEffect({ { SPELL_MAGE_RING_OF_FROST_SUMMON, EFFECT_0 } });
	}

	void HandleEffectPeriodic(AuraEffect const* /*aurEff*/)
	{
		if (TempSummon* ringOfFrost = GetRingOfFrostMinion())
			GetTarget()->CastSpell(ringOfFrost->GetPosition(), SPELL_MAGE_RING_OF_FROST_FREEZE, true);
	}

	void Apply(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		std::list<TempSummon*> minions;
		GetTarget()->GetAllMinionsByEntry(minions, sSpellMgr->AssertSpellInfo(SPELL_MAGE_RING_OF_FROST_SUMMON, GetCastDifficulty())->GetEffect(EFFECT_0).MiscValue);

		// Get the last summoned RoF, save it and despawn older ones
		for (TempSummon* summon : minions)
		{
			if (TempSummon* ringOfFrost = GetRingOfFrostMinion())
			{
				if (summon->GetTimer() > ringOfFrost->GetTimer())
				{
					ringOfFrost->DespawnOrUnsummon();
					_ringOfFrostGUID = summon->GetGUID();
				}
				else
					summon->DespawnOrUnsummon();
			}
			else
				_ringOfFrostGUID = summon->GetGUID();
		}
	}

	void Register() override
	{
		OnEffectPeriodic += AuraEffectPeriodicFn(spell_mage_ring_of_frost::HandleEffectPeriodic, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL);
		OnEffectApply += AuraEffectApplyFn(spell_mage_ring_of_frost::Apply, EFFECT_0, SPELL_AURA_PERIODIC_TRIGGER_SPELL, AURA_EFFECT_HANDLE_REAL_OR_REAPPLY_MASK);
	}

private:
	TempSummon* GetRingOfFrostMinion() const
	{
		if (Creature* creature = ObjectAccessor::GetCreature(*GetOwner(), _ringOfFrostGUID))
			return creature->ToTempSummon();
		return nullptr;
	}

	ObjectGuid _ringOfFrostGUID;
};

// 82691 - Ring of Frost (freeze efect)
class spell_mage_ring_of_frost_freeze : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_SUMMON, SPELL_MAGE_RING_OF_FROST_FREEZE })
			&& ValidateSpellEffect({ { SPELL_MAGE_RING_OF_FROST_SUMMON, EFFECT_2 } });
	}

	void FilterTargets(std::list<WorldObject*>& targets)
	{
		WorldLocation const* dest = GetExplTargetDest();
		SpellEffectInfo const& spellEffectInfo = sSpellMgr->AssertSpellInfo(SPELL_MAGE_RING_OF_FROST_SUMMON, GetCastDifficulty())->GetEffect(EFFECT_2);
		SpellRange radius = {
			.Min = spellEffectInfo.CalcRadius(nullptr, SpellTargetIndex::TargetA).Max,
			.Max = spellEffectInfo.CalcRadius(nullptr, SpellTargetIndex::TargetB).Max
		};

		targets.remove_if([dest, radius](WorldObject* target)
		{
			Unit* unit = target->ToUnit();
			if (!unit)
				return true;
			return unit->HasAura(SPELL_MAGE_RING_OF_FROST_DUMMY) || unit->HasAura(SPELL_MAGE_RING_OF_FROST_FREEZE) || !unit->IsInRange3d(dest, radius.Min, radius.Max);
		});
	}

	void Register() override
	{
		OnObjectAreaTargetSelect += SpellObjectAreaTargetSelectFn(spell_mage_ring_of_frost_freeze::FilterTargets, EFFECT_0, TARGET_UNIT_DEST_AREA_ENEMY);
	}
};

class spell_mage_ring_of_frost_freeze_AuraScript : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_RING_OF_FROST_DUMMY });
	}

	void OnRemove(AuraEffect const* /*aurEff*/, AuraEffectHandleModes /*mode*/)
	{
		if (GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
			if (GetCaster())
				GetCaster()->CastSpell(GetTarget(), SPELL_MAGE_RING_OF_FROST_DUMMY, true);
	}

	void Register() override
	{
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_ring_of_frost_freeze_AuraScript::OnRemove, EFFECT_0, SPELL_AURA_MOD_STUN, AURA_EFFECT_HANDLE_REAL);
	}
};

// 450746 - Scald (attached to 2948 - Scorch)
class spell_mage_scald : public SpellScript
{
	bool Validate(SpellInfo const* spellInfo) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_SCALD, SPELL_MAGE_HEAT_SHIMMER })
			&& ValidateSpellEffect({ { spellInfo->Id, EFFECT_1 } });
	}

	bool Load() override
	{
		return GetCaster()->HasAura(SPELL_MAGE_SCALD);
	}

	void CalculateDamage(SpellEffectInfo const& /*spellEffectInfo*/, Unit const* victim, int32& /*damage*/, int32& /*flatMod*/, float& pctMod) const
	{
		Unit* caster = GetCaster();
		if (!victim->HealthBelowPct(GetEffectInfo(EFFECT_1).CalcValue(caster)) || !caster->HasAura(SPELL_MAGE_HEAT_SHIMMER))
			return;

		if (AuraEffect const* aurEff = caster->GetAuraEffect(SPELL_MAGE_SCALD, EFFECT_0))
			AddPct(pctMod, aurEff->GetAmount());
	}

	void Register() override
	{
		CalcDamage += SpellCalcDamageFn(spell_mage_scald::CalculateDamage);
	}
};

// 2948 - Scorch
class spell_mage_scorch : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FRENETIC_SPEED, SPELL_MAGE_HEAT_SHIMMER });
	}

	void CalcCritChance(Unit const* victim, float& critChance)
	{
		if (victim->GetHealthPct() < GetEffectInfo(EFFECT_1).CalcValue(GetCaster()) || GetCaster()->HasAura(SPELL_MAGE_HEAT_SHIMMER))
			critChance = 100.0f;
	}

	void HandleFreneticSpeed(SpellEffIndex /*effIndex*/)
	{
		Unit* caster = GetCaster();
		if (GetHitUnit()->GetHealthPct() < GetEffectInfo(EFFECT_1).CalcValue(GetCaster()) || GetCaster()->HasAura(SPELL_MAGE_HEAT_SHIMMER))
			caster->CastSpell(caster, SPELL_MAGE_FRENETIC_SPEED, CastSpellExtraArgsInit{
				.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
				.TriggeringSpell = GetSpell()
			});
	}

	void Register() override
	{
		OnCalcCritChance += SpellOnCalcCritChanceFn(spell_mage_scorch::CalcCritChance);
		OnEffectHitTarget += SpellEffectFn(spell_mage_scorch::HandleFreneticSpeed, EFFECT_0, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 451875 - Spontaneous Combustion (attached to 190319 - Combustion)
class spell_mage_spontaneous_combustion : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_SPONTANEOUS_COMBUSTION, SPELL_MAGE_FIRE_BLAST, SPELL_MAGE_PHOENIX_FLAMES });
	}

	bool Load() override
	{
		return GetCaster()->HasAura(SPELL_MAGE_SPONTANEOUS_COMBUSTION);
	}

	void HandleCharges() const
	{
		GetCaster()->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_MAGE_FIRE_BLAST, DIFFICULTY_NONE)->ChargeCategoryId);
		GetCaster()->GetSpellHistory()->ResetCharges(sSpellMgr->AssertSpellInfo(SPELL_MAGE_PHOENIX_FLAMES, DIFFICULTY_NONE)->ChargeCategoryId);
	}

	void Register() override
	{
		AfterCast += SpellCastFn(spell_mage_spontaneous_combustion::HandleCharges);
	}
};

// 157980 - Supernova
class spell_mage_supernova : public SpellScript
{
	void HandleDamage(SpellEffIndex /*effIndex*/)
	{
		if (GetExplTargetUnit() == GetHitUnit())
		{
			int32 damage = GetHitDamage();
			AddPct(damage, GetEffectInfo(EFFECT_0).CalcValue());
			SetHitDamage(damage);
		}
	}

	void Register() override
	{
		OnEffectHitTarget += SpellEffectFn(spell_mage_supernova::HandleDamage, EFFECT_1, SPELL_EFFECT_SCHOOL_DAMAGE);
	}
};

// 382289 - Tempest Barrier
class spell_mage_tempest_barrier : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_TEMPEST_BARRIER_ABSORB });
	}

	void HandleEffectProc(AuraEffect const* aurEff, ProcEventInfo const& /*eventInfo*/)
	{
		PreventDefaultAction();
		Unit* target = GetTarget();
		SpellEffectValue amount = CalculatePct(target->GetMaxHealth(), aurEff->GetAmount());
		target->CastSpell(target, SPELL_MAGE_TEMPEST_BARRIER_ABSORB, CastSpellExtraArgsInit{
			.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR,
			.TriggeringAura = aurEff,
			.SpellValueOverrides = { { SPELLVALUE_BASE_POINT0, amount } }
		});
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_tempest_barrier::HandleEffectProc, EFFECT_0, SPELL_AURA_PROC_TRIGGER_SPELL);
	}
};

// 1244092 - Temporal Realignment
class spell_mage_temporal_realignment : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo
		({
			SPELL_TEMPORAL_REALIGNMENT_DEBUFF,
		});
	}

	SpellCastResult CheckTarget()
	{
		Unit* caster = GetCaster();
		if (!caster || caster->HasAura(SPELL_TEMPORAL_REALIGNMENT_DEBUFF))
			return SPELL_FAILED_BAD_TARGETS;

		return SPELL_CAST_OK;
	}

	void HandleTemporalRealignment()
	{
		if (Unit* caster = GetCaster())
			caster->CastSpell(caster, SPELL_TEMPORAL_REALIGNMENT_DEBUFF, true);
	}

	void Register() override
	{
		OnCheckCast += SpellCheckCastFn(spell_mage_temporal_realignment::CheckTarget);
		AfterHit += SpellHitFn(spell_mage_temporal_realignment::HandleTemporalRealignment);
	}
};

// 210824 - Touch of the Magi (Aura)
class spell_mage_touch_of_the_magi_aura : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE });
	}

	void HandleProc(AuraEffect* aurEff, ProcEventInfo& eventInfo)
	{
		DamageInfo* damageInfo = eventInfo.GetDamageInfo();
		if (damageInfo)
		{
			if (damageInfo->GetAttacker() == GetCaster() && damageInfo->GetVictim() == GetTarget())
			{
				SpellEffectValue extra = CalculatePct(damageInfo->GetDamage(), 25);
				if (extra > 0)
					aurEff->ChangeAmount(aurEff->GetAmount() + extra);
			}
		}
	}

	void AfterRemove(AuraEffect const* aurEff, AuraEffectHandleModes /*mode*/)
	{
		SpellEffectValue amount = aurEff->GetAmount();
		if (!amount || GetTargetApplication()->GetRemoveMode() != AURA_REMOVE_BY_EXPIRE)
			return;

		if (Unit* caster = GetCaster())
			caster->CastSpell(GetTarget(), SPELL_MAGE_TOUCH_OF_THE_MAGI_EXPLODE, CastSpellExtraArgs(TRIGGERED_FULL_MASK).AddSpellMod(SPELLVALUE_BASE_POINT0, amount));
	}

	void Register() override
	{
		OnEffectProc += AuraEffectProcFn(spell_mage_touch_of_the_magi_aura::HandleProc, EFFECT_0, SPELL_AURA_DUMMY);
		AfterEffectRemove += AuraEffectRemoveFn(spell_mage_touch_of_the_magi_aura::AfterRemove, EFFECT_0, SPELL_AURA_DUMMY, AURA_EFFECT_HANDLE_REAL);
	}
};

// 33395 Water Elemental's Freeze
class spell_mage_water_elemental_freeze : public SpellScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellInfo({ SPELL_MAGE_FINGERS_OF_FROST });
	}

	void HandleImprovedFreeze()
	{
		Unit* owner = GetCaster()->GetOwner();
		if (!owner)
			return;

		owner->CastSpell(owner, SPELL_MAGE_FINGERS_OF_FROST, true);
	}

	void Register() override
	{
		AfterHit += SpellHitFn(spell_mage_water_elemental_freeze::HandleImprovedFreeze);
	}
};

// 383493 - Wildfire
// 383492 - Wildfire
class spell_mage_wildfire_crit : public AuraScript
{
	bool Validate(SpellInfo const* /*spellInfo*/) override
	{
		return ValidateSpellEffect({ { SPELL_MAGE_WILDFIRE_TALENT, _effIndex } });
	}

	void CalculateAmount(AuraEffect const* /*aurEff*/, SpellEffectValue& amount, bool& canBeRecalculated) const
	{
		Unit* caster = GetCaster();
		if (!caster)
			return;

		AuraEffect const* wildfireCritEffect = caster->GetAuraEffect(SPELL_MAGE_WILDFIRE_TALENT, _effIndex);
		if (!wildfireCritEffect)
			return;

		canBeRecalculated = false;
		amount = wildfireCritEffect->GetAmount();
	}

	void Register() override
	{
		DoEffectCalcAmount += AuraEffectCalcAmountFn(spell_mage_wildfire_crit::CalculateAmount, EFFECT_0, _auraType);
	}

	AuraType _auraType;
	SpellEffIndex _effIndex;

public:
	explicit spell_mage_wildfire_crit(AuraType auraType, SpellEffIndex effIndex) : _auraType(auraType), _effIndex(effIndex) { }
};

// 352278 Ice Wall
class spell_ice_wall : public SpellScript
{
	void HandleSummon(SpellEffIndex effIndex)
	{
		PreventHitDefaultEffect(effIndex);
		Unit* caster = GetCaster();
		uint32 entry = uint32(GetEffectInfo().MiscValue);
		SummonPropertiesEntry const* properties = sSummonPropertiesStore.LookupEntry(uint32(GetEffectInfo().MiscValueB));
		uint32 duration = uint32(GetSpellInfo()->GetDuration());
		uint32 healthPct = GetSpellInfo()->GetEffect(EFFECT_3).BasePoints;

		WorldLocation* pos = GetHitDest();
		if (Creature* summon = caster->GetMap()->SummonCreature(entry, pos->GetPosition(), properties, Milliseconds(duration), caster, GetSpellInfo()->Id))
		{
			uint32 maxHealth = caster->CountPctFromMaxHealth(healthPct);
			summon->SetMaxHealth(maxHealth);
			summon->SetFullHealth();
			summon->SetFaction(caster->GetFaction());

			UnitState cannotMove = UnitState(UNIT_STATE_ROOT | UNIT_STATE_CANNOT_TURN);
			summon->SetControlled(true, cannotMove);
		}
	}

	void Register() override
	{
		OnEffectHit += SpellEffectFn(spell_ice_wall::HandleSummon, EFFECT_0, SPELL_EFFECT_SUMMON);
	}
};

// Ring of Fire - 353082
// AreaTriggerID - 22981
struct at_ring_of_fire : AreaTriggerAI
{
	at_ring_of_fire(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

	enum Spells
	{
		SPELL_RING_OF_FIRE_DAMAGE = 363405
	};

	void OnUnitEnter(Unit* unit) override
	{
		if (Unit* caster = at->GetCaster())
		{
			if (!caster->IsHostileTo(unit))
				return;

			if (unit->HasAura(SPELL_RING_OF_FIRE_DAMAGE))
				return;

			caster->CastSpell(unit, SPELL_RING_OF_FIRE_DAMAGE, true);
		}
	}
};

// Frozen Orb - 84714
// AreaTriggerID - 8661
struct at_mage_froze_orb : AreaTriggerAI
{
	at_mage_froze_orb(AreaTrigger* areatrigger) : AreaTriggerAI(areatrigger) { }

	enum Spells
	{
		SPELL_FROZEN_ORB_DAMAGE = 84721,
		SPELL_FROZEN_ORB_ROOT   = 289308
	};

	void OnInitialize() override
	{
		Position destPos = at->GetPosition();
		at->MovePositionToFirstCollision(destPos, 40.0f, 0.0f);

		std::vector<G3D::Vector3> points;
		points.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
		points.emplace_back(destPos.GetPositionX(), destPos.GetPositionY(), destPos.GetPositionZ());

		// Avoid degenerate spline (zero length -> timeToTarget = 0 -> NaN in UpdateSplinePosition)
		if ((points[1] - points[0]).squaredMagnitude() < 0.01f)
		{
			at->Remove();
			return;
		}

		_destination = destPos;
		at->InitSplines(points);

		_scheduler
			.Schedule(725ms, [this](TaskContext task)
			{
				Unit* caster = at->GetCaster();
				if (!caster)
					return;

				CastSpellExtraArgs args;
				args.TriggerFlags = TRIGGERED_IGNORE_CAST_IN_PROGRESS | TRIGGERED_DONT_REPORT_CAST_ERROR;

				caster->CastSpell(at->GetPosition(), SPELL_FROZEN_ORB_DAMAGE, args);

				for (ObjectGuid const& insideUnitGuid : at->GetInsideUnits())
				{
					Unit* unitInside = ObjectAccessor::GetUnit(*at, insideUnitGuid);
					if (unitInside && caster->IsValidAttackTarget(unitInside) && unitInside->IsAlive())
						caster->CastSpell(unitInside, SPELL_FROZEN_ORB_ROOT, args);
				}

				task.Repeat(725ms);
			});
	}

	// Au premier ennemi touche, l'orbe ralentit fortement et finit sa course
	// vers la destination initiale (comportement retail).
	void OnUnitEnter(Unit* unit) override
	{
		if (_slowed)
			return;

		Unit* caster = at->GetCaster();
		if (!caster)
			return;

		if (unit->GetDistance2d(caster) <= 3.f)
			return;

		if (!caster->IsValidAttackTarget(unit))
			return;

		_slowed = true;

		std::vector<G3D::Vector3> points;
		points.emplace_back(at->GetPositionX(), at->GetPositionY(), at->GetPositionZ());
		points.emplace_back(_destination.GetPositionX(), _destination.GetPositionY(), _destination.GetPositionZ());

		// Deja (presque) arrivee : rien a ralentir
		if ((points[1] - points[0]).squaredMagnitude() < 0.01f)
			return;

		at->InitSplines(points, FROZEN_ORB_SLOWED_SPEED, false);
	}

	void OnUpdate(uint32 /*diff*/) override
	{
		_scheduler.Update();
	}

private:
	static constexpr float FROZEN_ORB_SLOWED_SPEED = 1.0f; // yards/s

	TaskScheduler _scheduler;
	Position _destination;
	bool _slowed = false;
};

void AddSC_mage_spell_scripts()
{
	RegisterSpellScript(spell_mage_alter_time_aura);
	RegisterSpellScript(spell_mage_alter_time_active);
	RegisterSpellScript(spell_mage_arcane_barrage);
	RegisterSpellScript(spell_mage_arcane_blast_prismatic_bolt);
	RegisterSpellScript(spell_mage_arcane_salvo_consumer);
	RegisterSpellScript(spell_mage_arcane_salvo_generator);
	RegisterSpellScript(spell_mage_arcane_charge_clear);
	RegisterSpellScript(spell_mage_arcane_explosion);
	RegisterSpellScript(spell_mage_augury_abounds);
	RegisterSpellScript(spell_mage_blazing_barrier);
	RegisterAreaTriggerAI(areatrigger_mage_blizzard);
	RegisterSpellScript(spell_mage_blizzard_damage);
	RegisterSpellScript(spell_mage_burning_determination);
	RegisterSpellAndAuraScriptPair(spell_mage_cauterize, spell_mage_cauterize_AuraScript);
	RegisterSpellScript(spell_mage_clearcasting);
	RegisterSpellScript(spell_mage_cold_snap);
	RegisterSpellScript(spell_mage_comet_storm);
	RegisterSpellScript(spell_mage_comet_storm_damage);
	RegisterSpellScript(spell_mage_cone_of_cold);
	RegisterSpellScript(spell_mage_conjure_refreshment);
	RegisterSpellScript(spell_mage_controlled_instincts);
	RegisterSpellScript(spell_mage_ethereal_blink);
	RegisterSpellScript(spell_mage_ethereal_blink_triggered);
	RegisterSpellScript(spell_mage_feel_the_burn);
	RegisterSpellScript(spell_mage_fiery_rush_aura);
	RegisterSpellScript(spell_mage_fingers_of_frost);
	RegisterSpellScript(spell_mage_firestarter);
	RegisterSpellScript(spell_mage_firestarter_dots);
	RegisterSpellScript(spell_mage_fire_blast);
	RegisterSpellScript(spell_mage_flame_accelerant);
	RegisterSpellScript(spell_mage_flame_on);
	RegisterSpellScript(spell_mage_flame_patch);
	RegisterAreaTriggerAI(at_mage_flame_patch);
	RegisterSpellScript(spell_mage_flurry);
	RegisterSpellScript(spell_mage_flurry_damage);
	RegisterSpellScript(spell_mage_frostbolt);
	RegisterSpellScript(spell_mage_glacial_spike);
	RegisterSpellScript(spell_mage_heat_shimmer);
	RegisterSpellScript(spell_mage_heat_shimmer_remove);
	RegisterSpellScript(spell_mage_hot_streak);
	RegisterSpellScript(spell_mage_hot_streak_ignite_marker);
	RegisterSpellScript(spell_mage_hyper_impact);
	RegisterSpellScript(spell_mage_ice_barrier);
	RegisterSpellScript(spell_mage_ice_block);
	RegisterSpellScript(spell_mage_ice_lance);
	RegisterSpellScript(spell_mage_ice_lance_damage);
	RegisterSpellScript(spell_mage_icicle);
	RegisterSpellScript(spell_mage_ignite);
	RegisterSpellScript(spell_mage_greater_pyroblast);
	RegisterSpellScript(spell_mage_ignition_burst);
	RegisterSpellScript(spell_mage_imp_mana_gems);
	RegisterSpellScript(spell_mage_improved_combustion);
	RegisterSpellScript(spell_mage_improved_scorch);
	RegisterSpellScript(spell_mage_incanters_flow);
	RegisterSpellScript(spell_mage_living_bomb);
	RegisterSpellScript(spell_mage_living_bomb_explosion);
	RegisterSpellScript(spell_mage_living_bomb_periodic);
	RegisterSpellScript(spell_mage_meteor);
	RegisterAreaTriggerAI(at_mage_meteor);
	RegisterAreaTriggerAI(at_mage_meteor_burn);
	RegisterSpellScript(spell_mage_molten_fury);
	RegisterSpellScript(spell_mage_arcane_orb);
	RegisterSpellScript(spell_mage_polymorph_visual);
	RegisterSpellScript(spell_mage_prismatic_barrier);
	RegisterSpellScript(spell_mage_prismatic_bolt);
	RegisterSpellScript(spell_mage_prismatic_bolt_area);
	RegisterSpellScript(spell_mage_pyrotechnics);
	RegisterSpellScript(spell_mage_radiant_spark);
	RegisterSpellAndAuraScriptPair(spell_mage_ray_of_frost, spell_mage_ray_of_frost_aura);
	RegisterSpellScript(spell_mage_arcane_missiles);
	RegisterSpellScript(spell_mage_ring_of_frost);
	RegisterSpellAndAuraScriptPair(spell_mage_ring_of_frost_freeze, spell_mage_ring_of_frost_freeze_AuraScript);
	RegisterSpellScript(spell_mage_scald);
	RegisterSpellScript(spell_mage_scorch);
	RegisterSpellScript(spell_mage_shatter);
	RegisterSpellScript(spell_mage_spellfire_spheres);
	RegisterSpellScript(spell_mage_spellfire_spheres_generator);
	RegisterSpellScript(spell_mage_invocation_arcane_phoenix);
	RegisterSpellScript(spell_mage_arcane_phoenix);
	new spell_mage_codex_of_the_sunstriders_damage();
	RegisterSpellScript(spell_mage_arcane_phoenix_pyroblast);
	RegisterCreatureAI(npc_mage_arcane_phoenix);
	RegisterSpellScript(spell_mage_splintering_sorcery);
	RegisterSpellScript(spell_mage_spontaneous_combustion);
	RegisterSpellScript(spell_mage_supernova);
	RegisterSpellScript(spell_mage_tempest_barrier);
	RegisterSpellScript(spell_mage_temporal_realignment);
	RegisterSpellScript(spell_mage_touch_of_the_magi_aura);
	RegisterSpellScript(spell_mage_water_elemental_freeze);
	RegisterSpellScriptWithArgs(spell_mage_wildfire_crit, "spell_mage_wildfire_area_crit", SPELL_AURA_MOD_CRIT_PCT, EFFECT_3);
	RegisterSpellScriptWithArgs(spell_mage_wildfire_crit, "spell_mage_wildfire_caster_crit", SPELL_AURA_ADD_PCT_MODIFIER, EFFECT_2);
	RegisterSpellScript(spell_ice_wall);
	RegisterAreaTriggerAI(at_ring_of_fire);
	RegisterAreaTriggerAI(at_mage_froze_orb);
}
