/*
 * Battle for Theramore - Scenario header
 *
 * Definitions partagees par le scenario "La Chute de Theramore" :
 *   - Constantes (tailles de tableaux, IDs creatures / spells / gameobjects,
 *     events, criteres, vignettes)
 *   - Positions, waypoints et tables de (re)localisation des acteurs
 *   - Phases du scenario (BFTPhases) et helper de registration d'AI
 *
 * Flow general (voir BFTPhases pour le detail) :
 *   Acte 1 : FindJaina -> TheCouncil -> Waiting -> UnknownTauren
 *            Les joueurs rejoignent Jaina dans la tour, le conseil se tient,
 *            puis Perith Stormhoove arrive annoncer l'attaque de la Horde.
 *   Acte 2 : Evacuation -> ALittleHelp -> Preparation
 *            Evacuation des civils, reparation des tanks, extinction des feux,
 *            arrivee des archimages de Dalaran par le portail, repartition
 *            des generaux de la 7e Legion qui attendent Jaina sur la place.
 *   Acte 3 : TheBattle -> TheBattle_Survive
 *            Vagues de la Horde (voir HORDE_WAVES_COUNT) sous la protection
 *            du bouclier de Rhonin.
 *   Acte 4 : HelpTheWounded -> WaitForAmara -> RetrieveRhonin
 *            Soins aux blesses, extinction des incendies, retour d'Amara,
 *            puis montee a la tour et scene de l'explosion de la bombe.
 *
 * NOTE encodage : tous les commentaires sont en francais SANS accents
 * (l'encodage TrinityCore casse sur les caracteres non-ASCII).
 */

#ifndef BATTLE_FOR_THERAMORE_H_
#define BATTLE_FOR_THERAMORE_H_

#include "CreatureAIImpl.h"
#include "Position.h"

// Decommenter pour les tests (voir les #ifdef CUSTOM_DEBUG des .cpp) :
//   - aucune scene n'est jouee, ni l'introduction ni les dialogues : leurs
//     signaux et leur fin s'appliquent aussitot ;
//   - les temps morts avant l'arrivee de Perith et avant la scene de la
//     bataille passent de 10 s a 1 s ;
//   - un seul civil, un seul blesse ou une seule emote aux troupes suffit a
//     valider son objectif.
//#define CUSTOM_DEBUG

constexpr char const* BFTScriptName             = "scenario_battle_for_theramore";
constexpr char const* DataHeader                = "BFT";

// Marque posee par HordeMembersInvoker sur les combattants d'une vague. Seuls
// ces PNJ creditent le criteria de la barre de progression : les figurants
// cosmetiques et le reste de la Horde presente sur la carte sont exclus.
constexpr char const* WaveMemberStringId        = "WaveMembers";

// =========================================================================
// Tailles des tableaux de donnees declares plus bas
// =========================================================================
// Chaque constante dimensionne un tableau ET sert de borne aux boucles qui
// le parcourent : modifier une valeur impose de mettre le tableau a jour
// (les static_assert en fin de fichier verrouillent la correspondance).

static constexpr uint8 PERITH_LOCATION          = 3;    // Acteurs qui accompagnent Perith Stormhoove
static constexpr uint8 ARCHMAGES_LOCATION       = 6;    // Archimages de Dalaran sortant du portail
static constexpr uint8 ARCHMAGES_RELOCATION     = 6;    // Positions des archimages apres la bataille
static constexpr uint8 GENERALS_LOCATION        = 6;    // Generaux de la 7e Legion (arrivee au briefing)
static constexpr uint8 GENERALS_AFTERMATH       = 5;    // Generaux reunis apres la bataille (Shandris est partie)
static constexpr uint8 ACTORS_RELOCATION        = 17;   // Acteurs et generaux teleportes au debut de la bataille
static constexpr uint8 BARRIERS_LOCATION        = 2;    // Barrieres mystiques (DATA_MYSTIC_BARRIER_01/02) - non utilisee actuellement
static constexpr uint8 FIRE_LOCATION            = 32;   // Foyers d'incendie repartis dans la ville
static constexpr uint8 TOWER_BARRIERS_LOCATION  = 8;    // Barrieres d'energie autour de la tour
static constexpr uint8 HORDE_WAVES_COUNT        = 10;   // Nombre de vagues de la Horde (tableau Waves)
static constexpr uint8 HORDE_WAVE_SIZE          = 10;   // Membres par vague (creature_summon_groups, groupes 100 a 103)
static constexpr uint8 NUMBER_OF_WOUNDED        = 6;    // Blesses a soigner pendant HelpTheWounded
static constexpr uint8 NUMBER_OF_CITIZENS       = 8;    // Civils a evacuer pendant Evacuation
static constexpr uint8 NUMBER_OF_TROOPS         = 5;    // Troupes alliees a motiver pendant Preparation
static constexpr uint8 NUMBER_OF_FIRES          = 8;    // Feux a eteindre pendant HelpTheWounded_Extinguish

// =========================================================================
// Phases logiques du scenario
// =========================================================================
// La phase courante est stockee dans l'InstanceScript et lue par les AIs via
// instance->GetData(DATA_SCENARIO_PHASE). Les suffixes _Xxx sont des
// sous-etapes internes a une meme etape de scenario.
enum class BFTPhases
{
	None,
	FindJaina,                     // Les joueurs cherchent Jaina dans la tour
	TheCouncil,                    // Conseil de guerre : dialogues Jaina / Tervosh / Kinndy / Kalecgos
	Waiting,                       // Temps mort avant l'arrivee de Perith
	UnknownTauren,                 // Perith Stormhoove annonce l'attaque de la Horde
	Evacuation,                    // Les joueurs escortent les civils hors de la ville
	ALittleHelp,                   // Reparation des tanks + premiers incendies
	Preparation,                   // Arrivee des archimages, discours aux troupes
	Preparation_Rhonin,            // Rhonin a distribue son bouclier runique aux joueurs
	TheBattle,                     // Debut de la bataille
	TheBattle_RetrieveJaina,       // Les joueurs rejoignent Jaina sur la ligne de front
	TheBattle_Survive,             // Vagues de la Horde sous la protection de Rhonin
	HelpTheWounded,                // Apres la bataille : soigner / teleporter les blesses
	HelpTheWounded_Extinguish,     // Eteindre les incendies au seau d'eau
	WaitForAmara,                  // Attente du retour d'Amara Leeson
	WaitForAmara_JoinJaina,        // Regroupement autour de Jaina
	WaitForAmara_WaitAmara,        // Amara revient par le portail
	RetrieveRhonin,                // Jaina ouvre le portail vers le sommet de la tour
	RetrieveRhonin_JoinRhonin,     // Rejoindre Rhonin -> scene de l'explosion
};

// =========================================================================
// Data IDs (InstanceScript::Get/SetData, GetCreature, GetGameObject)
// =========================================================================
enum BFTData
{
	// NPCs
	DATA_JAINA_PROUDMOORE               = 1,
	DATA_ARCHMAGE_TERVOSH,
	DATA_KINNDY_SPARKSHINE,
	DATA_KALECGOS,
	DATA_KALECGOS_DRAGON,
	DATA_PAINED,
	DATA_PERITH_STORMHOOVE,
	DATA_KNIGHT_OF_THERAMORE,
	DATA_HEDRIC_EVENCANE,
	DATA_RHONIN,
	DATA_VEREESA_WINDRUNNER,
	DATA_THALEN_SONGWEAVER,
	DATA_TARI_COGG,
	DATA_AMARA_LEESON,
	DATA_THADER_WINDERMERE,
	DATA_ROKNAH_HAG,
	DATA_CAPTAIN_DROK,
	DATA_WAVE_CALLER_GRUHTA,
	// Generaux arrives avec la flotte de la 7e Legion (Tides of War)
	DATA_MARCUS_JONATHAN,
	DATA_THADDUS_STOUTBLOW,
	DATA_HORRAN_REDMANE,
	DATA_ADMIRAL_AUBREY,
	DATA_SHANDRIS_FEATHERMOON,
	DATA_GENERAL_TIRAS_ALAN,
	// Evacuation (Tides of War, chapitre 7) : crieur et figurants des scenes du livre
	DATA_THERAMORE_CRIER,
	DATA_INNKEEPER_JANENE,
	DATA_DOCTOR_VANHOWZEN,
	DATA_MORNING_STAR_FIRST_MATE,
	DATA_DRAENEI_SHAMAN,

	DATA_SCENARIO_PHASE,               // Phase courante (BFTPhases)
	DATA_WOUNDED_TROOPS,                // Compteur de blesses soignes
	DATA_WAVE_GROUP_ID,                 // Point de spawn de la vague en cours (DATA_WAVE_*)

	// Kalecgos Events - pilotage de npc_kalecgos_dragon (survol de la ville)
	DATA_KALECGOS_CIRCLE_EVENT,         // Demarre le vol en cercle au-dessus de Theramore
	DATA_KALECGOS_CANCEL_EVENT,         // Stoppe tout et desactive la creature

	// Scene du livre demandee par un temoin de l'evacuation (EvacuationScene)
	DATA_EVACUATION_SCENE,

	// GameObjects
	DATA_PORTAL_TO_STORMWIND,
	DATA_PORTAL_TO_DALARAN,
	DATA_PORTAL_TO_ORGRIMMAR,
	DATA_MYSTIC_BARRIER_01,
	DATA_MYSTIC_BARRIER_02,
	DATA_POWDER_BARREL,

	// Invokers - identifiants des groupes de spawn (voir HordeMembersInvoker).
	// Numerotes a partir de 100 pour ne jamais entrer en collision avec les
	// data IDs d'objets ci-dessus.
	DATA_WAVE_DOORS                     = 100,  // Vague arrivant par les portes principales
	DATA_WAVE_CITADEL,                          // Vague arrivant par la citadelle
	DATA_WAVE_DOCKS,                            // Vague arrivant par les docks
	DATA_WAVE_WEST,                             // Vague arrivant par l'ouest
	DATA_WAVE_BOAT,                             // Vague debarquant du bateau
	DATA_DECORATION_ENTRANCE,                   // Figurants cosmetiques a l'entree
	DATA_DECORATION_WEST,                       // Figurants cosmetiques a l'ouest
};

// =========================================================================
// Creatures (entry IDs)
// =========================================================================
enum BFTCreatures
{
    NPC_TRAINING_DUMMY                  = 500032,

	// --- Alliance / Theramore ---
	NPC_JAINA_PROUDMOORE                = 64560,
	NPC_RHONIN                          = 64564,
	NPC_KALECGOS                        = 64565,
	NPC_KALECGOS_DRAGON                 = 500014,
	NPC_HEDRIC_EVENCANE                 = 58840,
	NPC_KNIGHT_OF_THERAMORE             = 59654,
	NPC_INVISIBLE_STALKER               = 32780,
	NPC_UNMANNED_TANK                   = 58788,
	NPC_CAPTAIN_DROK                    = 58870,
	NPC_THERAMORE_FAITHFUL              = 59595,
	NPC_THERAMORE_ARCANIST              = 59596,
	NPC_THERAMORE_OFFICER               = 58913,
	NPC_THERAMORE_MARKSMAN              = 59317,
	NPC_THERAMORE_FOOTMAN               = 58612,
	NPC_THERAMORE_CITIZEN_MALE          = 143773,
	NPC_THERAMORE_CITIZEN_FEMALE        = 143776,
	NPC_INNKEEPER_JANENE                = 121801,
	NPC_DOCTOR_VANHOWZEN                = 121902,

	// --- Horde (assaillants) ---
	NPC_ROKNAH_GRUNT                    = 64732,
	NPC_ROKNAH_LOA_SINGER               = 64733,
	NPC_ROKNAH_HAG                      = 64734,
	NPC_ROKNAH_FELCASTER                = 65507,
	NPC_WAVE_CALLER_GRUHTA              = 65510,
	// Entry "credit" du criteria de la barre de progression : aucune
	// creature ne la porte, les quatre entries de vague la creditent a la
	// main depuis OnUnitDeath (voir CRITERIA_SURVIVE_WAVES).
	NPC_WAVE_MEMBER_CREDIT              = 64736,
    NPC_PORTAL_TO_ORGRIMMAR             = 216644,
	NPC_HORDE_BOMBARDIER                = 149639,
	NPC_HORDE_DEMOLISHER                = 144289,

	// --- Creatures custom du serveur (plage 500000+) ---
	NPC_ARCHMAGE_TERVOSH 	            = 500000,
	NPC_KINNDY_SPARKSHINE 	            = 500001,
	NPC_PAINED 	                        = 500002,
	NPC_PERITH_STORMHOOVE               = 500003,
	NPC_ALLIANCE_PEASANT                = 500004,
	NPC_VEREESA_WINDRUNNER              = 500006,
	NPC_TARI_COGG                       = 500007,
	NPC_AMARA_LEESON                    = 500008,
	NPC_THADER_WINDERMERE               = 500009,
	NPC_THALEN_SONGWEAVER               = 500010,
	NPC_THERAMORE_WOUNDED_TROOP         = 500012,
	NPC_THERAMORE_FIRE_CREDIT           = 500013,
	NPC_THERAMORE_CRIER                 = 500025,
	NPC_MORNING_STAR_FIRST_MATE         = 500043,   // Second de L'Etoile du matin, sur le quai
	NPC_DRAENEI_SHAMAN                  = 500044,   // Chaman draenei qui hate la traversee

	// --- Generaux de la 7e Legion ---
	NPC_MARCUS_JONATHAN                 = 500036,
	NPC_THADDUS_STOUTBLOW               = 500033,
	NPC_HORRAN_REDMANE                  = 500038,
	NPC_ADMIRAL_AUBREY                  = 500040,
	NPC_SHANDRIS_FEATHERMOON            = 500039,
	NPC_GENERAL_TIRAS_ALAN              = 500041
};

// =========================================================================
// Constantes diverses : events internes, sorts, GO, criteres, vignettes...
// =========================================================================
enum BFTMisc
{
	// Spells (cosmetiques et utilitaires du scenario)
	SPELL_TELEPORT_DUMMY                = 51347,
	SPELL_THERAMORE_EXPLOSION_SCENE     = 128446,
	SPELL_CHAT_BUBBLE                   = 140812,
	SPELL_ARCANE_FX                     = 200065,
	SPELL_CAMERA_SHAKE_VOLCANO          = 246439,
	SPELL_REPAIR                        = 290880,
	SPELL_TELEPORT_TARGET               = 268294,
	SPELL_PORTAL_CHANNELING_02          = 287432,
	SPELL_PORTAL_CHANNELING_03          = 288451,
	SPELL_PORTAL_CHANNELING_01          = 286636,
	SPELL_RENEW                         = 294342,
	SPELL_THALYSSRA_SPAWNS              = 302492,
	SPELL_WATER_CHANNELLING             = 305033,
	SPELL_COSMETIC_FIRE_LIGHT           = 320348,
	SPELL_RUNIC_SHIELD                  = 346057,
	SPELL_SHOW_OFF_FIRE                 = 364153,
	SPELL_CHANNEL_BLUE_MOVING           = 381450,
	SPELL_STASIS                        = 398620,
	SPELL_COSMETIC_LARGE_FIRE           = 414772,
	SPELL_COSMETIC_EAT_SOUP             = 364139,
	SPELL_COSMETIC_DRINK                = 162443,
    SPELL_COSMETIC_DEATH                = 387851,
    SPELL_COSMETIC_FREEZE               = 114959,
	SPELL_THROW_BOMB                    = 414422,
	SPELL_WATER_BUCKET_AURA             = 42336,    // Seau d'eau : sa propre barre de remplacement (OverrideSpellData 740)
	SPELL_EVACUATE_OVERRIDE             = 1295294,  // Override Spells : bouton "Evacuer le blesse" pres d'un blesse
	SPELL_EVACUATE_WOUNDED              = 2000000,  // Evacuer le blesse (spell_theramore_evacuate_wounded)
	SPELL_THROW_BOULDER                 = 258181,
    SPELL_ARCANE_DISSOLVE               = 1244360,

	EVACUATE_OVERRIDE_DATA              = 50000,    // OverrideSpellData de SPELL_EVACUATE_OVERRIDE : bouton + seau
	EVACUATE_ONLY_OVERRIDE_DATA         = 50001,    // Bouton seul, quand le joueur n'a plus le seau (feux eteints)

	// GameObjects
	GOB_POWDER_BARREL                   = 294148,
	GOB_MYSTIC_BARRIER_01               = 323860,
	GOB_MYSTIC_BARRIER_02               = 323862,
	GOB_PORTAL_TO_STORMWIND             = 353823,
	GOB_PORTAL_TO_DALARAN               = 323842,
	GOB_PORTAL_TO_ORGRIMMAR             = 353822,
	GOB_ENERGY_BARRIER_TOWER            = 396264,
	GOB_LAVISH_REFRESHMENT_TABLE        = 1550006,
	GOB_ALLIANCE_BATTLESHIP             = 1550016,  // Flotte de la 7e Legion
	GOB_MORNING_STAR                    = 1550017,  // L'Etoile du matin
	GOB_SEA_WOLF                        = 1550018,  // Loup de mer
	GOB_GANGPLANK                       = 1550019,  // Passerelle des navires

	// Navires du port : gameobjects retires des ADT, ouverts et fermes par
	// groupe de spawn (2026_10_27_00_world_theramore_ships.sql)
	SPAWN_GROUP_SEVENTH_FLEET           = 50000,    // Flotte de la 7e Legion, a la validation de l'etape Une petite aide
	SPAWN_GROUP_MORNING_STAR            = 50001,    // L'Etoile du matin, au port jusqu'a la validation de l'etape Une petite aide
	SPAWN_GROUP_SEA_WOLF                = 50002,    // Loup de mer et son baril de poudre

	// GetData de npc_wounded_theramore_troop
	DATA_WOUNDED_EVACUABLE              = 1,        // Encore a evacuer
	DATA_WOUNDED_TELEPORTED             = 2,        // Evacue et teleporte (faux pour le dernier, la bombe brouille le sort)

	// Actions (DoAction) de l'evacuation
	ACTION_EVACUATION_START             = 1,        // Crieur : debut des proclamations
	ACTION_EVACUATION_END               = 2,        // Crieur : fin des proclamations ; civils : montent a bord
	ACTION_ANSWER_CRIER                 = 3,        // Civil : repond (agace) au crieur
	ACTION_FIGHT_FIRE                   = 4,        // Janene : eteint l'incendie devant l'auberge pendant la bataille
	ACTION_WOUNDED_EVACUATION_END       = 5,        // Blesse : etape validee, plus de bouton "Evacuer le blesse"

	// Scenes (scene_template)
	SCENE_THERAMORE_INTRO               = 500000,   // Survol de la ville a l'entree (package 50000)
	// Dialogues joues par des scenes client (packages 50001 a 50011, Lua dans
	// sql/custom/scenes/battle_for_theramore, ScriptName scene_bft_dialogue)
	SCENE_BFT_COUNCIL                   = 500001,   // Conseil de guerre dans la tour
	SCENE_BFT_UNKNOWN_TAUREN            = 500002,   // Perith annonce l'attaque, sauf-conduit
	SCENE_BFT_A_LITTLE_HELP             = 500003,   // Renforts de Dalaran, repartition des generaux
	SCENE_BFT_THE_BATTLE                = 500004,   // Trahison et capture de Thalen
	SCENE_BFT_EVACUATION_DOCKS          = 500005,   // Quai de L'Etoile du matin
	SCENE_BFT_EVACUATION_JANENE         = 500006,   // Janene reste a son auberge
	SCENE_BFT_EVACUATION_DOCTOR         = 500007,   // Le docteur garde ceux qui savent soigner
	SCENE_BFT_HELP_THE_WOUNDED          = 500008,   // Apres-bataille, partie I (Hedric)
	SCENE_BFT_WOUNDED_KINNDY            = 500009,   // Apres-bataille, partie II (Kinndy)
	SCENE_BFT_WAIT_FOR_AMARA            = 500010,   // Avertissement de Kalecgos, retour d'Amara
	SCENE_BFT_RETRIEVE_RHONIN           = 500011,   // Sommet de la tour, avant l'explosion

	// Criteria Trees - chaque criteria tree valide une etape du scenario et
	// declenche la transition correspondante dans OnCompletedCriteriaTree.
	CRITERIA_TREE_FIND_JAINA            = 1000000,
	CRITERIA_TREE_LOCALIZE_JAINA        = 1000001,
	CRITERIA_TREE_THE_COUNCIL           = 1000002,
	CRITERIA_TREE_WAITING               = 1000004,
	CRITERIA_TREE_UNKNOW_TAUREN         = 1000006,
	CRITERIA_TREE_EVACUATION            = 1000008,
	CRITERIA_TREE_A_LITTLE_HELP         = 1000010,
	CRITERIA_TREE_MEET_JAINA            = 1000010,
	CRITERIA_TREE_PREPARATION           = 1000012,
	CRITERIA_TREE_TALK_TO_THADER        = 1000013,
	CRITERIA_TREE_TALK_TO_RHONIN        = 1000014,
	CRITERIA_TREE_REPAIR_TANKS          = 1000015,
	CRITERIA_TREE_TOOPS_MOTIVATED       = 1000016,
	CRITERIA_TREE_THE_BATTLE            = 1000017,
	CRITERIA_TREE_RETRIEVE_JAINA        = 1000018,
	CRITERIA_TREE_SURVIVE_THE_BATTLE    = 1000019,
	CRITERIA_TREE_MAINTAIN_PROTECTION   = 1000088,
	CRITERIA_TREE_SURVIVE_WAVES         = 1000020,
	CRITERIA_TREE_HELP_THE_WOUNDED      = 1000021,
	CRITERIA_TREE_FOLLOW_JAINA          = 1000022,
	CRITERIA_TREE_HELP_THE_TROOPS       = 1000023,
	CRITERIA_TREE_EXTINGUISH_FIRES      = 1000024,
	CRITERIA_TREE_WAIT_ARCHMAGE_LEESON  = 1000025,
	CRITERIA_TREE_JOIN_JAINA            = 1000026,
	CRITERIA_TREE_ARCHMAGE_LEESON       = 1000027,
	CRITERIA_TREE_RETRIEVE_RHONIN       = 1000028,
	CRITERIA_TREE_RETRIEVE              = 1000029,
	CRITERIA_TREE_REDUCE_EXPLOSION      = 1000030,
	CRITERIA_TREE_DESTROY_SEA_WOLF      = 1000074,
	CRITERIA_TREE_KILL_CAPTAIN_DROK     = 1000075,

	// Criteria (et non criteria tree) : compteur de membres de vague tues,
	// lu directement par le script pour enchainer les vagues.
	CRITERIA_SURVIVE_WAVES              = 100011,

    // Vignettes - marqueurs affiches sur la minimap / au-dessus des PNJ.
    // VIGNETTE_NONE sert a effacer la vignette d'une creature.
    VIGNETTE_NONE                       = 0,
    VIGNETTE_ALLIANCE_TROOPS            = 50000,
    VIGNETTE_INTERACTION                = 50001,
    VIGNETTE_LADY_JAINA_PROUDMOORE      = 50003,
    VIGNETTE_RHONIN                     = 50004,
    VIGNETTE_THADER_WINDERMERE          = 50005,
    VIGNETTE_WAVE_CALLER_GRUHTA         = 50017,    // Icone boss
    VIGNETTE_THERAMORE_CITIZEN          = 50018,    // Citoyens a evacuer
    VIGNETTE_UNMANNED_TANK              = 50019,    // Chars a reparer
    VIGNETTE_CAPTAIN_DROK               = 50022,
    VIGNETTE_POWDER_BARREL              = 50023,    // Baril a faire sauter (Sea Wolf)
    // Pendant la bataille : position des heros sur la carte, sans surbrillance.
    VIGNETTE_BATTLE_JAINA               = 50024,
    VIGNETTE_BATTLE_RHONIN              = 50025,
    // Temoins de l'evacuation a qui parler (objectifs de l'etape)
    VIGNETTE_INNKEEPER_JANENE           = 50033,
    VIGNETTE_DOCTOR_VANHOWZEN           = 50034,
    VIGNETTE_MORNING_STAR_FIRST_MATE    = 50035,

	// Sounds
	SOUND_FEARFUL_CROWD                 = 15003,
	SOUND_COUNTERSPELL                  = 3227,

	// Point IDs passes a MovePoint -> recus par MovementInform
	MOVEMENT_INFO_POINT_NONE            = 0,
	MOVEMENT_INFO_POINT_01              = 89644940,
	MOVEMENT_INFO_POINT_02              = 89644941,
	MOVEMENT_INFO_POINT_03              = 89644942,
	MOVEMENT_INFO_POINT_04              = 89644943,

	// Events de scenario (TriggerGameEvent / SetData) declenches par les AIs
	EVENT_FIND_JAINA_01                 = 65800,    // Find Jaina - Tower
	EVENT_THE_COUNCIL                   = 65801,
	EVENT_WAITING                       = 65802,
	EVENT_THE_UNKNOWN_TAUREN            = 65803,
	EVENT_FIND_JAINA_02                 = 65804,    // Find Jaina - Citadel
	EVENT_FIND_JAINA_03                 = 65805,    // Find Jaina - Gate before the battle
	EVENT_FIND_JAINA_04                 = 65806,    // Find Jaina - Gate after the battle
	EVENT_FIND_JAINA_05                 = 65807,    // Find Jaina - After wounded / fires
	EVENT_WAIT_ARCHMAGE_LESSON          = 65808,
	EVENT_RETRIEVE_RHONIN               = 65809,
	EVENT_REDUCE_IMPACT                 = 65810,
	EVENT_DESTROY_SEA_WOLF              = 65823,
    EVENT_MAINTAIN_THE_PROTECTION       = 65824,
};

// =========================================================================
// Talks (groupId / textId des dialogues scriptes)
// =========================================================================
// Les valeurs (right side) sont les groupId des entrees creature_text en BDD.
// Elles se repetent d'un PNJ a l'autre : c'est normal, chaque PNJ possede sa
// propre table, donc SAY_REUNION_1 (Jaina, 0) et SAY_REUNION_2 (Kinndy, 0)
// ne pointent pas sur le meme texte. Les noms (left side) suivent l'ordre
// chronologique du scenario, pas l'ordre des groupId.
// Les repliques des cinematiques sont dites par les scenes de dialogue :
// sql/custom/scenes/build_scenes.py en fait des BroadcastText (macro T des
// scripts Lua), il faut le relancer apres une modification de creature_text.
enum BFTTalks
{
	// --- Retrouvailles dans la tour (phase TheCouncil) ---
	SAY_REUNION_1         = 0,
	SAY_REUNION_2         = 0,
	SAY_REUNION_3         = 1,
	SAY_REUNION_4         = 1,
	SAY_REUNION_5         = 2,
	SAY_REUNION_6         = 0,
	SAY_REUNION_7         = 0,
	SAY_REUNION_8         = 1,
	SAY_REUNION_9         = 1,
	SAY_REUNION_9_BIS     = 2,
	SAY_REUNION_10        = 3,
	SAY_REUNION_11        = 2,
	SAY_REUNION_12        = 4,
	SAY_REUNION_13        = 3,
	SAY_REUNION_14        = 3,
	SAY_REUNION_15        = 5,
	SAY_REUNION_16        = 4,
	SAY_REUNION_17        = 5,

	// --- Avertissement de Perith + evacuation (UnknownTauren / Evacuation) ---
	SAY_WARN_1            = 0,
	SAY_WARN_2            = 6,
	SAY_WARN_3            = 1,
	SAY_WARN_4            = 2,
	SAY_WARN_5            = 7,
	SAY_WARN_6            = 3,
	SAY_WARN_7            = 4,
	SAY_WARN_8            = 8,
	SAY_WARN_9            = 9,
	SAY_WARN_10           = 10,
	SAY_WARN_11           = 0,
	SAY_WARN_12           = 11,
	SAY_WARN_13           = 5,
	SAY_WARN_14           = 0,
	SAY_WARN_15           = 12,
	SAY_WARN_16           = 1,
	SAY_WARN_17           = 2,
	SAY_WARN_18           = 3,
	SAY_WARN_19           = 13,
	SAY_WARN_20           = 4,
	SAY_WARN_21           = 14,
	SAY_WARN_22           = 5,
	SAY_WARN_23           = 6,
	SAY_WARN_24           = 15,
	SAY_WARN_25           = 7,
	SAY_WARN_26           = 16,
	SAY_WARN_27           = 17,
	SAY_WARN_28           = 18,
	SAY_WARN_29           = 8,
	SAY_WARN_30           = 9,
	SAY_WARN_31           = 19,
	SAY_WARN_32           = 10,
	SAY_WARN_33           = 20,
	SAY_WARN_34           = 11,
	SAY_WARN_35           = 21,
	SAY_WARN_36           = 6,
	SAY_WARN_37           = 22,

	// --- Preparatifs avant l assaut (phases Preparation) ---
	SAY_PRE_BATTLE_1      = 0,
	SAY_PRE_BATTLE_2      = 23,
	SAY_PRE_BATTLE_3      = 1,
	SAY_PRE_BATTLE_4      = 24,
	SAY_PRE_BATTLE_5      = 0,
	SAY_PRE_BATTLE_6      = 25,
	SAY_PRE_BATTLE_7      = 26,
	SAY_PRE_BATTLE_8      = 0,
	SAY_PRE_BATTLE_9      = 27,
	SAY_PRE_BATTLE_10     = 28,
	SAY_PRE_BATTLE_11     = 1,
	SAY_PRE_BATTLE_12     = 29,
	SAY_PRE_BATTLE_13     = 0,
	SAY_PRE_BATTLE_14     = 30,
	SAY_PRE_BATTLE_15     = 31,

	// --- Repartition des generaux (insere entre SAY_PRE_BATTLE_12 et 13) ---
	SAY_GENERALS_MARCUS_INTRO   = 1,    // Marcus : la flotte a jete l'ancre (arrivee, apres les archimages)
	SAY_GENERALS_JAINA_THANKS   = 68,   // Jaina : remercie les generaux
	SAY_GENERALS_MARCUS_01      = 0,    // Marcus : la 7e Legion est a vos ordres
	SAY_GENERALS_JAINA_GATES    = 64,   // Jaina : Marcus et les nains aux portes principales
	SAY_GENERALS_STOUTBLOW_01   = 0,
	SAY_GENERALS_REDMANE_01     = 0,
	SAY_GENERALS_JAINA_DOCKS    = 65,   // Jaina : Aubrey aux docks avec Tervosh
	SAY_GENERALS_AUBREY_01      = 0,
	SAY_GENERALS_JAINA_WEST     = 66,   // Jaina : Shandris a la porte Ouest
	SAY_GENERALS_SHANDRIS_01    = 0,
	SAY_GENERALS_JAINA_CITADEL  = 67,   // Jaina : Tiras'alan a la citadelle avec Rhonin
	SAY_GENERALS_TIRAS_ALAN_01  = 0,

	// --- Bataille (TheBattle / TheBattle_Survive) ---
	SAY_BATTLE_01         = 32,
	SAY_BATTLE_GATE_BREAKS = 33,        // Jaina : la barriere va ceder
	SAY_BATTLE_05         = 0,
	SAY_BATTLE_06         = 0,

	// --- Trahison et capture de Thalen (Tides of War, chapitre 17) ---
	SAY_THALEN_NOTICE_JAINA     = 69,   // Jaina : la barriere faiblit, quelqu'un la defait de l'interieur
	SAY_THALEN_TRAITOR_JAINA    = 34,   // Jaina : "Tissechant ! TRAITRE !"
	SAY_THALEN_SNEER            = 1,    // Thalen ricane
	SAY_THALEN_SPARED_JAINA     = 70,   // Jaina s'etonne que Peine ne l'ait pas tue
	SAY_THALEN_USEFUL_PAINED    = 7,    // Peine : un traitre est utile, il parlera
	SAY_THALEN_ONSLAUGHT_JAINA  = 71,   // Jaina : nous ne sommes pas l'Assaut ecarlate
	SAY_THALEN_TEA_PAINED       = 8,    // Peine : l'inviter a prendre le the ?
	SAY_THALEN_EVENCANE_JAINA   = 72,   // Jaina : il sera remis au capitaine Evencane
	SAY_THALEN_ESCORT_HEDRIC    = 4,    // Hedric : deux soldats l'emportent
	SAY_THALEN_VOUCHED_AMARA    = 1,    // Amara : Rhonin s'etait porte garant de lui
	SAY_THALEN_ALONE_JAINA      = 73,   // Jaina : a-t-il agi seul ?
	SAY_THALEN_ALONE_AMARA      = 2,    // Amara : je l'espere, sinon...
	
	// --- Annonces de vagues : une replique par point d arrivee ---
	SAY_BATTLE_ALERT      = 36,
	SAY_BATTLE_CITADEL    = 37,
	SAY_BATTLE_GATE       = 38,
	SAY_BATTLE_DOCKS      = 39,
	SAY_BATTLE_WEST       = 62,

	// --- Apres la bataille (HelpTheWounded / WaitForAmara) ---
	SAY_POST_BATTLE_01    = 43,
	SAY_POST_BATTLE_02    = 2,
	SAY_POST_BATTLE_02_BIS = 3,     // Hedric : Thalen a ete libere, Vereesa le poursuit
	SAY_POST_BATTLE_02_TER = 63,    // Jaina : reaction a la fuite de Thalen
	SAY_POST_BATTLE_03    = 44,
	SAY_POST_BATTLE_04    = 4,
	SAY_POST_BATTLE_05    = 45,
	SAY_POST_BATTLE_06    = 5,
	SAY_POST_BATTLE_07    = 46,
	SAY_POST_BATTLE_08    = 6,
	SAY_POST_BATTLE_09    = 47,
	SAY_POST_BATTLE_10    = 7,      // Kinndy : "Je ne pense pas que je pourrai rire..."
	SAY_POST_BATTLE_11    = 48,     // Jaina  : "Tu te souviendras comment rire..."
	SAY_POST_BATTLE_11_BIS = 9,     // Kinndy : "Pourquoi moi, madame ?..."
	SAY_POST_BATTLE_12    = 49,
	SAY_POST_BATTLE_13    = 50,
	SAY_POST_BATTLE_14    = 8,
	SAY_POST_BATTLE_15    = 51,

	// --- Avertissement sur l iris / la bombe (RetrieveRhonin) ---
	SAY_IRIS_WARN_01      = 6,
	SAY_IRIS_WARN_02      = 52,
	SAY_IRIS_WARN_03      = 7,
	SAY_IRIS_WARN_04      = 53,
	SAY_IRIS_WARN_05      = 8,
	SAY_IRIS_WARN_06      = 54,
	SAY_IRIS_WARN_07      = 55,
	SAY_IRIS_WARN_08      = 9,
	SAY_IRIS_WARN_09      = 2,
	SAY_IRIS_WARN_10      = 0,
	SAY_IRIS_WARN_11      = 56,

	// --- Explosion de la bombe (scene finale) ---
	SAY_IRIS_XPLOSION_01  = 57,
	SAY_IRIS_XPLOSION_02  = 3,
	SAY_IRIS_XPLOSION_03  = 58,
	SAY_IRIS_XPLOSION_04  = 4,
	SAY_IRIS_XPLOSION_05  = 5,
	SAY_IRIS_XPLOSION_06  = 6,
	SAY_IRIS_XPLOSION_07  = 59,
	SAY_IRIS_XPLOSION_08  = 7,
	SAY_IRIS_XPLOSION_09  = 60,
	SAY_IRIS_XPLOSION_10  = 8,

	// --- Evacuation (Tides of War, chapitre 7) ---
	// Quai de L'Etoile du matin : second du navire et chaman draenei.
	SAY_EVAC_MATE_BOARDING      = 0,    // Second : les enfants d'abord, cap sur Gadgetzan
	SAY_EVAC_MATE_RATCHET       = 1,    // Second : pas Cabestan, trop de Horde y est passee
	SAY_EVAC_SHAMAN_ELEMENTS    = 0,    // Chaman : les elementaires de l'air et de l'eau
	SAY_EVAC_MATE_FAREWELL      = 2,    // Second : salut aux heros
	SAY_EVAC_MATE_DEPARTURE     = 3,    // Second : on largue les amarres
	// Auberge : Janene reste, le docteur cherche des volontaires.
	SAY_EVAC_JANENE_STAYS       = 0,
	SAY_EVAC_JANENE_CURFEW      = 1,
	SAY_EVAC_JANENE_HOME        = 2,
	SAY_EVAC_DOCTOR_VOLUNTEERS  = 0,
	SAY_EVAC_DOCTOR_HARBOR      = 1,

	// --- Repliques ponctuelles ---
	SAY_WOUNDED_TROOP     = 61
};

// =========================================================================
// Evacuation
// =========================================================================

// Scenes du livre jouees une fois chacune pendant l'evacuation, quand un
// joueur parle au temoin (gossip de npc_theramore_evacuation_witness, qui
// credite aussi l'objectif de l'etape : SetData(DATA_EVACUATION_SCENE, scene)).
enum class EvacuationScene : uint32
{
	Docks,      // Second de L'Etoile du matin : Gadgetzan plutot que Cabestan
	Janene,     // Janene reste a son auberge
	Doctor,     // Le docteur garde ceux qui savent soigner
	Max
};

// Reseau des rues de Theramore, releve en jeu (marqueurs .npc add 1, guid en
// commentaire) : l'anneau autour de la tour, ses branches vers l'auberge et
// les groupes de civils, et la route du port. Les quatre derniers noeuds
// (bout du ponton, passerelle et pont de L'Etoile du matin, dernier navire
// du ponton) ont ete releves au .gps.
//
// Un civil evacue part du noeud le plus proche et suit le plus court chemin
// jusqu'au pont (THERAMORE_STREET_BOARDING). Entre deux noeuds, le
// deplacement passe par les mmaps : les noeuds n'ont pas besoin d'etre serres.
struct StreetNode
{
	float x, y, z;
};

// Liaison a double sens entre deux index de TheramoreStreets.
struct StreetLink
{
	uint8 from, to;
};

static constexpr uint8 THERAMORE_STREET_NODES    = 82;
static constexpr uint8 THERAMORE_STREET_LINKS    = 82;
static constexpr uint8 THERAMORE_STREET_GANGPLANK = 78; // Bout du ponton : fin des rues, embarquement en ligne droite ensuite
static constexpr uint8 THERAMORE_STREET_BOARDING = 81;  // Centre du pont de L'Etoile du matin

StreetNode const TheramoreStreets[THERAMORE_STREET_NODES] =
{
	{  -3677.20f,  -4387.31f,  10.44f },   //  0 50000596
	{  -3675.09f,  -4393.15f,  10.62f },   //  1 50000597
	{  -3672.90f,  -4400.25f,  10.67f },   //  2 50000598
	{  -3672.30f,  -4412.23f,  10.61f },   //  3 50000599
	{  -3667.00f,  -4413.37f,  10.84f },   //  4 50000600
	{  -3659.80f,  -4413.80f,  10.56f },   //  5 50000601
	{  -3650.81f,  -4414.46f,  10.21f },   //  6 50000602
	{  -3642.84f,  -4416.36f,   9.90f },   //  7 50000603
	{  -3634.42f,  -4419.92f,   9.68f },   //  8 50000604
	{  -3627.88f,  -4423.98f,  10.35f },   //  9 50000605
	{  -3620.97f,  -4429.25f,  11.34f },   // 10 50000606
	{  -3616.56f,  -4434.90f,  12.97f },   // 11 50000607
	{  -3615.53f,  -4448.48f,  14.23f },   // 12 50000608
	{  -3623.51f,  -4448.65f,  14.25f },   // 13 50000609
	{  -3621.54f,  -4453.90f,  14.25f },   // 14 50000610
	{  -3621.06f,  -4461.48f,  13.62f },   // 15 50000611
	{  -3671.33f,  -4419.50f,  11.06f },   // 16 50000612
	{  -3671.81f,  -4432.13f,  11.29f },   // 17 50000613
	{  -3673.12f,  -4451.91f,  11.36f },   // 18 50000614
	{  -3673.70f,  -4459.46f,  11.33f },   // 19 50000615
	{  -3677.59f,  -4468.20f,  11.45f },   // 20 50000616
	{  -3684.14f,  -4476.16f,  11.68f },   // 21 50000617
	{  -3678.29f,  -4484.61f,  11.05f },   // 22 50000618
	{  -3673.44f,  -4492.17f,  10.72f },   // 23 50000619
	{  -3669.64f,  -4505.60f,  10.26f },   // 24 50000620
	{  -3692.81f,  -4482.87f,  12.01f },   // 25 50000621
	{  -3718.57f,  -4495.86f,  12.72f },   // 26 50000622
	{  -3728.61f,  -4499.60f,  12.86f },   // 27 50000623
	{  -3743.12f,  -4504.18f,  12.86f },   // 28 50000624
	{  -3753.65f,  -4506.95f,  12.74f },   // 29 50000625
	{  -3767.74f,  -4509.28f,  12.48f },   // 30 50000626
	{  -3792.13f,  -4511.45f,  11.54f },   // 31 50000627
	{  -3800.77f,  -4512.91f,  11.43f },   // 32 50000628
	{  -3809.50f,  -4521.77f,   9.53f },   // 33 50000629
	{  -3821.11f,  -4532.94f,   9.22f },   // 34 50000630
	{  -3828.04f,  -4539.86f,   9.22f },   // 35 50000631
	{  -3831.78f,  -4546.34f,   9.20f },   // 36 50000632
	{  -3831.35f,  -4552.59f,   9.00f },   // 37 50000633
	{  -3832.92f,  -4558.84f,   8.74f },   // 38 50000634
	{  -3839.68f,  -4562.72f,   8.48f },   // 39 50000635
	{  -3847.67f,  -4561.05f,   8.37f },   // 40 50000636
	{  -3855.83f,  -4567.21f,   8.06f },   // 41 50000637
	{  -3866.74f,  -4578.37f,   8.71f },   // 42 50000638
	{  -3873.73f,  -4588.64f,   8.64f },   // 43 50000639
	{  -3881.41f,  -4599.35f,   8.71f },   // 44 50000640
	{  -3798.08f,  -4505.17f,  11.54f },   // 45 50000641
	{  -3800.81f,  -4497.67f,  11.55f },   // 46 50000642
	{  -3803.80f,  -4490.66f,  11.77f },   // 47 50000643
	{  -3809.35f,  -4479.39f,  12.68f },   // 48 50000644
	{  -3811.53f,  -4474.03f,  12.70f },   // 49 50000645
	{  -3812.69f,  -4464.27f,  12.70f },   // 50 50000646
	{  -3812.56f,  -4456.14f,  12.70f },   // 51 50000647
	{  -3812.18f,  -4442.73f,  12.71f },   // 52 50000648
	{  -3812.30f,  -4429.83f,  12.70f },   // 53 50000649
	{  -3816.68f,  -4431.19f,  12.72f },   // 54 50000650
	{  -3824.77f,  -4434.74f,  12.17f },   // 55 50000651
	{  -3833.62f,  -4442.06f,  11.57f },   // 56 50000652
	{  -3825.24f,  -4418.59f,  11.95f },   // 57 50000653
	{  -3819.38f,  -4420.04f,  12.31f },   // 58 50000654
	{  -3811.96f,  -4422.10f,  12.69f },   // 59 50000655
	{  -3802.01f,  -4400.28f,  11.45f },   // 60 50000656
	{  -3796.51f,  -4398.00f,  10.93f },   // 61 50000657
	{  -3789.93f,  -4395.04f,  10.53f },   // 62 50000658
	{  -3786.25f,  -4394.14f,  10.56f },   // 63 50000659
	{  -3773.13f,  -4391.76f,  10.63f },   // 64 50000660
	{  -3763.00f,  -4387.78f,  10.69f },   // 65 50000661
	{  -3756.83f,  -4383.47f,  10.65f },   // 66 50000662
	{  -3749.26f,  -4380.48f,  10.63f },   // 67 50000663
	{  -3725.81f,  -4368.23f,  10.61f },   // 68 50000664
	{  -3715.70f,  -4362.92f,  10.61f },   // 69 50000665
	{  -3716.06f,  -4359.03f,  10.61f },   // 70 50000666
	{  -3715.79f,  -4348.36f,  10.61f },   // 71 50000667
	{  -3710.10f,  -4340.80f,  10.61f },   // 72 50000668
	{  -3708.34f,  -4365.11f,  10.61f },   // 73 50000670
	{  -3703.07f,  -4367.29f,  10.61f },   // 74 50000671
	{  -3697.42f,  -4372.17f,  10.61f },   // 75 50000672
	{  -3689.73f,  -4378.56f,  10.61f },   // 76 50000673
	{  -3679.90f,  -4382.99f,  10.49f },   // 77 50000674
	{  -3995.39f,  -4718.32f,   4.12f },   // 78 bout du ponton
	{  -3989.63f,  -4734.62f,   4.57f },   // 79 pied de la passerelle
	{  -4003.34f,  -4745.31f,  12.99f },   // 80 haut de la passerelle
	{  -4018.24f,  -4742.52f,  13.26f },   // 81 pont de L'Etoile du matin
};

StreetLink const TheramoreStreetLinks[THERAMORE_STREET_LINKS] =
{
	{  0,  1 },
	{  1,  2 },
	{  2,  3 },
	{  3,  4 },
	{  4,  5 },
	{  5,  6 },
	{  6,  7 },
	{  7,  8 },
	{  8,  9 },
	{  9, 10 },
	{ 10, 11 },
	{ 11, 12 },
	{ 12, 13 },
	{ 13, 14 },
	{ 14, 15 },
	{ 16, 17 },
	{ 17, 18 },
	{ 18, 19 },
	{ 19, 20 },
	{ 20, 21 },
	{ 21, 22 },
	{ 22, 23 },
	{ 23, 24 },
	{ 25, 26 },
	{ 26, 27 },
	{ 27, 28 },
	{ 28, 29 },
	{ 29, 30 },
	{ 30, 31 },
	{ 31, 32 },
	{ 32, 33 },
	{ 33, 34 },
	{ 34, 35 },
	{ 35, 36 },
	{ 36, 37 },
	{ 37, 38 },
	{ 38, 39 },
	{ 39, 40 },
	{ 40, 41 },
	{ 41, 42 },
	{ 42, 43 },
	{ 43, 44 },
	{ 45, 46 },
	{ 46, 47 },
	{ 47, 48 },
	{ 48, 49 },
	{ 49, 50 },
	{ 50, 51 },
	{ 51, 52 },
	{ 52, 53 },
	{ 53, 54 },
	{ 54, 55 },
	{ 55, 56 },
	{ 57, 58 },
	{ 58, 59 },
	{ 59, 60 },
	{ 60, 61 },
	{ 61, 62 },
	{ 62, 63 },
	{ 63, 64 },
	{ 64, 65 },
	{ 65, 66 },
	{ 66, 67 },
	{ 67, 68 },
	{ 68, 69 },
	{ 69, 70 },
	{ 70, 71 },
	{ 71, 72 },
	{ 73, 74 },
	{ 74, 75 },
	{ 75, 76 },
	{ 76, 77 },
	{  3, 16 },   // carrefour
	{ 21, 25 },   // carrefour
	{ 32, 45 },   // carrefour
	{ 53, 59 },   // carrefour
	{ 69, 73 },   // carrefour
	{  0, 77 },   // carrefour
	{ 44, 78 },   // quai
	{ 78, 79 },   // passerelle
	{ 79, 80 },   // a bord
	{ 80, 81 },   // centre du navire
};

// =========================================================================
// Helpers de spawn / relocalisation
// =========================================================================

// Toutes les tables de placement de creatures partagent cette struct ;
// chacune ne renseigne que les champs dont elle a besoin.
//   dataId      : entry de creature (SummonCreature) OU data ID (GetCreature),
//                 selon la table.
//   position    : point de spawn. Les tables de pure relocalisation le
//                 laissent a zero.
//   destination : point vise (MovePoint, NearTeleportTo / SetHomePosition).
//   path        : chemin suivi depuis "position", quand un MovePoint ne
//                 suffit pas.
//   delay       : attente avant le spawn.
struct Location
{
	uint32 dataId;
	Position const position;
	Position const destination;
	WaypointPath const* path = nullptr;
	Milliseconds delay = 0ms;
};

// Un GameObject a besoin de son quaternion d'orientation en plus de sa position.
struct GameObjectLocation
{
	Position const position;
	QuaternionData const quaternion;
};

// Barrieres d'energie invoquees par Rhonin autour de la tour (phase
// WaitForAmara_JoinJaina) : 4 en haut, 4 a mi-hauteur.
GameObjectLocation const TowerBarriers[TOWER_BARRIERS_LOCATION] =
{
	{ { -3775.72f, -4424.06f, 73.0f, 2.25690f }, {-0.0f, -0.0f, -0.9127f, -0.4084f}},
	{ { -3731.16f, -4424.06f, 73.0f, 0.73719f }, { -0.0f, -0.0f, -0.4084f, -0.9127f } },
	{ { -3775.72f, -4467.93f, 73.0f, 3.91021f }, { -0.0f, -0.0f, -0.9127f,  0.4084f } },
	{ { -3731.16f, -4467.93f, 73.0f, 5.44171f }, { -0.0f, -0.0f, -0.4084f,  0.9127f } },
	{ { -3753.52f, -4469.50f, 50.0f, 4.72598f }, { -0.0f, -0.0f, -0.7071f,  0.7071f } },
	{ { -3778.52f, -4444.50f, 50.0f, 3.93074f }, {  0.0f,  1.0f,  0.0000f,  0.0000f } },
	{ { -3753.52f, -4419.50f, 50.0f, 1.57061f }, { -0.0f, -0.0f, -0.7071f, -0.7071f } },
	{ { -3728.52f, -4444.50f, 50.0f, 6.28106f }, { -0.0f, -0.0f,  0.0000f,  0.7071f } },
};

// Escorte de Perith Stormhoove : spawnee derriere la porte de la tour, puis
// elle avance jusqu'a sa destination pour la scene UnknownTauren.
// Ici "dataId" contient une entry de creature (SummonCreature).
Location const perithLocation[PERITH_LOCATION] =
{
	{ NPC_KNIGHT_OF_THERAMORE,  { -3733.33f, -4422.51f, 30.51f, 3.92f }, { -3746.61f, -4435.87f, 30.55f, 3.17f } },
	{ NPC_PAINED,               { -3734.16f, -4425.18f, 30.55f, 3.92f }, { -3746.69f, -4437.91f, 30.55f, 3.57f } },
	{ NPC_PERITH_STORMHOOVE,    { -3731.74f, -4422.76f, 30.49f, 3.92f }, { -3744.75f, -4435.91f, 30.55f, 3.49f } }
};

// Archimages de Dalaran : tous spawnes sur PortalPoint01 (d'ou "position" a
// zero, elle n'est jamais lue) puis envoyes a leur place devant le portail.
// L'ordre du tableau est l'ordre de sortie du portail (voir archmagesIndex).
Location const archmagesLocation[ARCHMAGES_LOCATION] =
{
	{ NPC_RHONIN,		        { 0.f, 0.f, 0.f, 0.f }, { -3718.51f, -4542.53f, 25.82f, 3.59f } },
	{ NPC_VEREESA_WINDRUNNER,	{ 0.f, 0.f, 0.f, 0.f }, { -3716.33f, -4543.03f, 25.82f, 3.59f } },
	{ NPC_THALEN_SONGWEAVER,    { 0.f, 0.f, 0.f, 0.f }, { -3715.66f, -4544.08f, 25.82f, 3.59f } },
	{ NPC_TARI_COGG,		    { 0.f, 0.f, 0.f, 0.f }, { -3717.86f, -4539.88f, 25.82f, 3.59f } },
	{ NPC_AMARA_LEESON,         { 0.f, 0.f, 0.f, 0.f }, { -3716.01f, -4540.03f, 25.82f, 3.59f } },
	{ NPC_THADER_WINDERMERE,	{ 0.f, 0.f, 0.f, 0.f }, { -3717.01f, -4538.31f, 25.82f, 3.59f } }
};

// Relocalisation des acteurs principaux au demarrage de la bataille : ils
// sont teleportes en place le long de la ligne de front, Z recale sur le
// sol. Ici "dataId" contient un DATA_* (GetCreature), pas une entry.
// Jaina doit rester en tete : actorsRelocation[0] est lu directement.
Location const actorsRelocation[ACTORS_RELOCATION] =
{
	{ DATA_JAINA_PROUDMOORE,     { 0.f, 0.f, 0.f, 0.f }, { -3658.39f, -4372.87f,  9.35f, 0.69f } },
	{ DATA_TARI_COGG,            { 0.f, 0.f, 0.f, 0.f }, { -3666.15f, -4519.95f, 10.03f, 2.44f } },
	{ DATA_ARCHMAGE_TERVOSH,     { 0.f, 0.f, 0.f, 0.f }, { -3808.72f, -4541.01f, 10.68f, 3.09f } },
	{ DATA_HEDRIC_EVENCANE,      { 0.f, 0.f, 0.f, 0.f }, { -3661.38f, -4376.67f,  9.35f, 0.69f } },
	{ DATA_RHONIN,               { 0.f, 0.f, 0.f, 0.f }, { -3677.44f, -4521.55f, 10.21f, 0.50f } },
	{ DATA_THALEN_SONGWEAVER,    { 0.f, 0.f, 0.f, 0.f }, { -3652.05f, -4365.66f,  9.53f, 0.69f } },
	{ DATA_KINNDY_SPARKSHINE,    { 0.f, 0.f, 0.f, 0.f }, { -3786.55f, -4276.78f,  7.99f, 1.56f } },
	{ DATA_AMARA_LEESON,         { 0.f, 0.f, 0.f, 0.f }, { -3649.58f, -4369.21f,  9.57f, 0.69f } },
	{ DATA_THADER_WINDERMERE,    { 0.f, 0.f, 0.f, 0.f }, { -3779.07f, -4276.96f,  7.93f, 1.52f } },
	{ DATA_KALECGOS,             { 0.f, 0.f, 0.f, 0.f }, { -3730.39f, -4550.39f, 27.11f, 0.54f } },
	{ DATA_VEREESA_WINDRUNNER,   { 0.f, 0.f, 0.f, 0.f }, { -3728.51f, -4555.08f,  4.74f, 2.78f } },    // elle est pas visible
	// Generaux de la 7e Legion, aux cotes des defenseurs de chaque vague
	{ DATA_MARCUS_JONATHAN,      { 0.f, 0.f, 0.f, 0.f }, { -3664.50f, -4373.00f,  9.35f, 0.69f } },    // portes principales
	{ DATA_THADDUS_STOUTBLOW,    { 0.f, 0.f, 0.f, 0.f }, { -3656.00f, -4378.50f,  9.40f, 0.69f } },    // portes principales
	{ DATA_HORRAN_REDMANE,       { 0.f, 0.f, 0.f, 0.f }, { -3653.50f, -4375.00f,  9.45f, 0.69f } },    // portes principales
	{ DATA_ADMIRAL_AUBREY,       { 0.f, 0.f, 0.f, 0.f }, { -3806.50f, -4544.00f, 10.68f, 3.09f } },    // docks
	{ DATA_SHANDRIS_FEATHERMOON, { 0.f, 0.f, 0.f, 0.f }, { -3791.38f, -4279.50f,  8.23f, 1.21f } },    // porte Ouest
	{ DATA_GENERAL_TIRAS_ALAN,   { 0.f, 0.f, 0.f, 0.f }, { -3672.00f, -4524.50f, 10.10f, 1.50f } }     // citadelle
};

// L'arrivee des generaux (generalsLocation) suit leurs chemins : elle est
// declaree apres les WaypointPath, plus bas.

// Apres la bataille, les generaux se retrouvent la ou les Ruines de
// Theramore exposeront leurs corps. "dataId" contient un DATA_*.
// Shandris n'y figure pas : elle part traquer Thalen avec ses sentinelles
// et survit a la bombe.
Location const generalsAftermath[GENERALS_AFTERMATH] =
{
	{ DATA_MARCUS_JONATHAN,      { 0.f, 0.f, 0.f, 0.f }, { -3798.18f, -4373.19f, 16.75f, 1.57f } },    // face a Aubrey
	{ DATA_THADDUS_STOUTBLOW,    { 0.f, 0.f, 0.f, 0.f }, { -3800.50f, -4400.87f, 11.37f, 3.15f } },    // face a Horran
	{ DATA_HORRAN_REDMANE,       { 0.f, 0.f, 0.f, 0.f }, { -3819.44f, -4401.01f, 11.70f, 0.01f } },    // face a Thaddus
	{ DATA_ADMIRAL_AUBREY,       { 0.f, 0.f, 0.f, 0.f }, { -3798.20f, -4366.80f, 16.79f, 4.71f } },    // face a Marcus
	{ DATA_GENERAL_TIRAS_ALAN,   { 0.f, 0.f, 0.f, 0.f }, { -3812.56f, -4372.48f, 14.06f, 6.23f } }     // face a Marcus
};

// Regroupement des archimages autour de Jaina apres la bataille
// (phase WaitForAmara). "dataId" contient un DATA_*.
Location const archmagesRelocation[ARCHMAGES_RELOCATION] =
{
	{ DATA_AMARA_LEESON,         { 0.f, 0.f, 0.f, 0.f }, { -3629.75f, -4462.69f, 13.62f, 0.58f } },
	{ DATA_TARI_COGG,            { 0.f, 0.f, 0.f, 0.f }, { -3629.33f, -4458.57f, 14.33f, 5.77f } },
	{ DATA_THADER_WINDERMERE,    { 0.f, 0.f, 0.f, 0.f }, { -3611.58f, -4452.25f, 14.24f, 3.41f } },
	{ DATA_RHONIN,               { 0.f, 0.f, 0.f, 0.f }, { -3624.61f, -4456.55f, 13.62f, 4.12f } },
	{ DATA_KINNDY_SPARKSHINE,    { 0.f, 0.f, 0.f, 0.f }, { -3618.42f, -4463.22f, 13.62f, 2.41f } },
	{ DATA_ARCHMAGE_TERVOSH,     { 0.f, 0.f, 0.f, 0.f }, { -3626.40f, -4453.89f, 14.24f, 0.44f } }
};

// Position des fantassins pour Thalen
Position const thalenFootmenPos[2] =
{
    { -3653.13f, -4363.35f, 9.71f, 0.070452f },
    { -3649.88f, -4366.72f, 9.58f, 1.327454f }
};

// =========================================================================
// Chemins scriptes (WaypointPath)
// =========================================================================
// Le premier champ de chaque path est son identifiant : c'est la valeur
// recue dans WaypointPathEnded(pointId, pathId) cote AI, d'ou la
// numerotation qui repart de 1 pour chaque PNJ.
// Tervosh s'approche de la table du conseil (debut de TheCouncil).
WaypointPath const TervoshPath01 =
{
	1,
	{
		{ 0, -3757.20f, -4446.58f, 30.55f, 1.42f },
		{ 1, -3756.53f, -4443.35f, 30.55f, 1.25f },
		{ 2, -3755.68f, -4441.48f, 30.55f, 0.97f },
		{ 3, -3753.32f, -4440.05f, 30.55f, 0.01f },
		{ 4, -3751.34f, -4440.64f, 30.55f, 0.46f },
		{ 5, -3749.70f, -4440.37f, 30.54f, 0.46f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Tervosh monte a l'etage de la tour (fin du conseil).
WaypointPath const TervoshPath02 =
{
	2,
	{
		{ 0, -3748.30f, -4439.27f, 30.55f, 0.78f },
		{ 1, -3746.77f, -4436.25f, 30.55f, 1.40f },
		{ 2, -3747.73f, -4433.83f, 30.55f, 2.15f },
		{ 3, -3751.01f, -4432.27f, 30.68f, 2.99f },
		{ 4, -3753.79f, -4432.02f, 31.87f, 3.16f },
		{ 5, -3756.99f, -4432.37f, 33.02f, 3.39f },
		{ 6, -3759.40f, -4433.32f, 33.82f, 3.63f },
		{ 7, -3761.81f, -4435.31f, 34.96f, 4.01f },
		{ 8, -3764.31f, -4439.69f, 35.21f, 0.31f },
		{ 9, -3760.45f, -4442.08f, 35.21f, 2.08f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Retour de Tervosh dans la salle du conseil (phase UnknownTauren).
WaypointPath const TervoshPath03 =
{
	3,
	{
		{ 0 , -3761.81f, -4441.01f, 35.21f, 2.67f },
		{ 1 , -3762.99f, -4440.28f, 35.21f, 2.37f },
		{ 2 , -3763.56f, -4437.21f, 35.21f, 1.33f },
		{ 3 , -3761.65f, -4434.85f, 34.83f, 0.61f },
		{ 4 , -3759.32f, -4433.47f, 33.82f, 0.45f },
		{ 5 , -3756.29f, -4432.44f, 32.74f, 0.16f },
		{ 6 , -3752.55f, -4432.24f, 31.40f, 6.17f },
		{ 7 , -3749.87f, -4433.35f, 30.55f, 5.68f },
		{ 8 , -3747.98f, -4435.74f, 30.55f, 5.05f },
		{ 9 , -3747.66f, -4438.79f, 30.55f, 4.53f },
		{ 10, -3748.67f, -4441.65f, 30.55f, 4.46f },
		{ 11, -3748.51f, -4444.42f, 30.55f, 4.94f },
		{ 12, -3748.51f, -4447.08f, 30.55f, 4.31f },
		{ 13, -3750.97f, -4448.87f, 30.55f, 3.45f },
		{ 14, -3753.54f, -4449.37f, 30.55f, 3.18f },
		{ 15, -3757.23f, -4449.74f, 30.55f, 4.07f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Sortie de Kinndy de la salle du conseil ; reutilise ensuite par Pained.
WaypointPath const KinndyPath01 =
{
	1,
	{
		{ 0 , -3747.85f, -4440.07f, 30.55f, 1.36f },
		{ 1 , -3747.79f, -4437.71f, 30.55f, 0.33f },
		{ 2 , -3745.78f, -4436.35f, 30.55f, 5.46f },
		{ 3 , -3743.54f, -4437.23f, 30.55f, 5.03f },
		{ 4 , -3742.10f, -4441.03f, 30.55f, 5.12f },
		{ 5 , -3741.28f, -4444.33f, 30.55f, 4.78f },
		{ 6 , -3741.65f, -4447.89f, 31.58f, 4.40f },
		{ 7 , -3742.86f, -4450.98f, 32.74f, 4.24f },
		{ 8 , -3744.70f, -4453.56f, 33.82f, 3.91f },
		{ 9 , -3747.31f, -4455.54f, 35.00f, 3.64f },
		{ 10, -3749.82f, -4456.48f, 36.02f, 3.37f },
		{ 11, -3753.10f, -4456.95f, 37.19f, 3.15f },
		{ 12, -3755.77f, -4456.66f, 37.99f, 2.87f },
		{ 13, -3758.91f, -4455.53f, 37.99f, 2.70f },
		{ 14, -3762.38f, -4452.92f, 37.99f, 2.33f },
		{ 15, -3762.73f, -4450.42f, 37.99f, 4.62f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Retour de Kinndy dans la salle du conseil (phase UnknownTauren).
WaypointPath const KinndyPath02 =
{
	2,
	{
		{ 0, -3761.76f, -4453.74f, 37.99f, 5.44f },
		{ 1, -3759.69f, -4455.62f, 37.99f, 5.65f },
		{ 2, -3756.62f, -4457.10f, 37.99f, 6.08f },
		{ 3, -3752.35f, -4457.36f, 36.91f, 0.10f },
		{ 4, -3747.91f, -4456.21f, 35.28f, 0.51f },
		{ 5, -3744.90f, -4453.93f, 33.98f, 0.79f },
		{ 6, -3742.48f, -4450.88f, 32.63f, 1.10f },
		{ 7, -3741.36f, -4446.71f, 31.06f, 1.51f },
		{ 8, -3742.50f, -4441.13f, 30.55f, 1.95f },
		{ 9, -3745.87f, -4443.12f, 30.55f, 3.83f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Descente de Kalecgos depuis la tour jusqu'a la porte est (bataille).
WaypointPath const KalecPath01 =
{
	1,
	{
		{ 0 , -3746.33f, -4437.25f, 30.55f, 0.79f },
		{ 1 , -3740.72f, -4431.76f, 30.55f, 0.76f },
		{ 2 , -3736.23f, -4427.42f, 30.55f, 0.76f },
		{ 3 , -3731.04f, -4422.38f, 30.47f, 0.78f },
		{ 4 , -3726.24f, -4417.50f, 27.83f, 0.78f },
		{ 5 , -3722.28f, -4413.71f, 25.91f, 0.71f },
		{ 6 , -3718.76f, -4410.87f, 24.44f, 0.66f },
		{ 7 , -3715.83f, -4406.72f, 22.91f, 1.24f },
		{ 8 , -3713.90f, -4401.45f, 20.97f, 1.14f },
		{ 9 , -3712.16f, -4397.84f, 19.47f, 1.08f },
		{ 10, -3709.95f, -4394.53f, 18.17f, 0.87f },
		{ 11, -3707.16f, -4392.07f, 17.14f, 0.52f },
		{ 12, -3703.63f, -4391.01f, 16.00f, 0.04f },
		{ 13, -3699.53f, -4391.18f, 14.48f, 6.16f },
		{ 14, -3694.77f, -4391.74f, 12.79f, 6.24f },
		{ 15, -3690.79f, -4391.58f, 11.52f, 0.11f },
		{ 16, -3685.71f, -4390.25f, 10.67f, 0.45f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Aller de la place vers la table de banquet (Kalecgos, puis Amara).
// Son premier noeud sert aussi de point de teleport pour Kalecgos.
WaypointPath const KalecPath02 =
{
	2,
	{
		{ 0, -3615.43f, -4440.26f, 14.23f, 4.72f },
		{ 1, -3615.46f, -4448.43f, 14.23f, 4.72f },
		{ 2, -3622.92f, -4448.69f, 14.24f, 3.18f },
		{ 3, -3621.39f, -4453.81f, 14.24f, 5.10f },
		{ 4, -3621.30f, -4459.18f, 13.62f, 4.72f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Retour de la place vers la table de banquet (Kalecgos, puis Amara).
WaypointPath const KalecPath03 =
{
	3,
	{
		{ 0, -3621.30f, -4459.18f, 13.62f, 4.72f },
		{ 1, -3621.39f, -4453.81f, 14.24f, 5.10f },
		{ 2, -3622.92f, -4448.69f, 14.24f, 3.18f },
		{ 3, -3615.46f, -4448.43f, 14.23f, 4.72f },
		{ 4, -3615.43f, -4440.26f, 14.23f, 4.72f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Rhonin quitte la table de banquet pour rejoindre le groupe.
WaypointPath const RhoninPath01 =
{
	1,
	{
		{ 0, -3622.97f, -4461.50f, 13.62f, 0.44f },
		{ 1, -3621.30f, -4459.18f, 13.62f, 4.72f },
		{ 2, -3621.39f, -4453.81f, 14.24f, 5.10f },
		{ 3, -3622.92f, -4448.69f, 14.24f, 3.18f },
		{ 4, -3615.46f, -4448.43f, 14.23f, 4.72f },
		{ 5, -3615.43f, -4440.26f, 14.23f, 4.72f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Amara Leeson quitte la table de banquet pour rejoindre le groupe.
WaypointPath const AmaraPath01 =
{
	1,
	{
		{ 0, -3627.31f, -4460.97f, 13.62f, 0.32f },
		{ 1, -3624.17f, -4459.42f, 13.62f, 0.44f },
		{ 2, -3621.30f, -4459.18f, 13.62f, 4.72f },
		{ 3, -3621.39f, -4453.81f, 14.24f, 5.10f },
		{ 4, -3622.92f, -4448.69f, 14.24f, 3.18f },
		{ 5, -3615.46f, -4448.43f, 14.23f, 4.72f },
		{ 6, -3615.43f, -4440.26f, 14.23f, 4.72f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Escorte de Thalen : les deux fantassins et Thalen ligote suivent ce meme
// chemin, depart decale (ESCORT_STAGGER), de la porte principale vers la
// citadelle. C'est la route que Jaina reprend apres la bataille.
WaypointPath const ThalenEscortPath =
{
	1,
	{
		{ 0, -3654.41f, -4365.62f,  9.50f, 3.98f },
		{ 1, -3658.87f, -4370.27f,  9.49f, 3.98f },
		{ 2, -3665.04f, -4377.06f,  9.36f, 3.94f },
		{ 3, -3671.01f, -4382.33f,  9.75f, 3.74f },
		{ 4, -3675.36f, -4386.72f, 10.36f, 4.37f },
		{ 5, -3674.33f, -4392.62f, 10.61f, 5.17f },
		{ 6, -3672.54f, -4403.67f, 10.67f, 4.74f },
		{ 7, -3672.46f, -4412.88f, 10.70f, 4.73f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Trajet de sortie de la tour, partage par l'officier de Theramore puis
// par Perith Stormhoove.
WaypointPath const OfficerPath01 =
{
	1,
	{
		{ 0, -3748.30f, -4436.64f, 30.55f, 3.89f },
		{ 1, -3749.04f, -4438.16f, 30.55f, 4.76f },
		{ 2, -3747.74f, -4440.53f, 30.55f, 5.74f },
		{ 3, -3745.61f, -4440.45f, 30.55f, 0.57f },
		{ 4, -3744.42f, -4437.99f, 30.55f, 1.44f },
		{ 5, -3743.96f, -4435.54f, 30.55f, 1.20f },
		{ 6, -3742.57f, -4433.53f, 30.55f, 0.78f },
		{ 7, -3740.16f, -4431.23f, 30.55f, 0.77f },
		{ 8, -3729.92f, -4421.16f, 30.43f, 0.76f },
		{ 9, -3723.88f, -4415.31f, 26.56f, 0.76f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Hedric rejoint le portail de Dalaran a l'arrivee des archimages.
WaypointPath const HedricPath01
{
	1,
	{
		{ 0, -3714.91f, -4528.24f, 25.82f, 5.16f },
		{ 1, -3713.09f, -4532.02f, 25.82f, 5.16f },
		{ 2, -3711.22f, -4535.91f, 25.82f, 5.16f },
		{ 3, -3710.03f, -4538.38f, 25.82f, 5.16f },
		{ 4, -3712.85f, -4539.80f, 25.82f, 3.60f },
		{ 5, -3716.85f, -4541.81f, 25.82f, 3.60f }
	},
	WaypointMoveType::Run,
	WaypointPathFlags::ExactSplinePath
};

// Hedric suit Jaina sur le meme trajet jusqu'a la place.
WaypointPath const HedricPath02
{
	2,
	{
		{ 0 , -3666.18f, -4378.58f, 9.35000f, 3.79857f },
		{ 1 , -3673.38f, -4383.78f, 9.98580f, 3.71610f },
		{ 2 , -3678.69f, -4386.71f, 10.4702f, 3.63953f },
		{ 3 , -3674.33f, -4393.23f, 10.6134f, 5.12982f },
		{ 4 , -3672.90f, -4402.25f, 10.6570f, 4.71750f },
		{ 5 , -3672.36f, -4410.95f, 10.6122f, 5.14160f },
		{ 6 , -3666.33f, -4413.72f, 10.8155f, 0.16019f },
		{ 7 , -3658.37f, -4414.11f, 10.5193f, 6.23722f },
		{ 8 , -3650.40f, -4414.56f, 10.1990f, 6.11941f },
		{ 9 , -3643.04f, -4416.15f, 9.90331f, 5.96037f },
		{ 10, -3631.56f, -4420.73f, 9.74590f, 5.75421f },
		{ 11, -3622.44f, -4427.16f, 10.7825f, 5.53626f },
		{ 12, -3615.40f, -4437.50f, 13.7058f, 4.61147f },
		{ 13, -3615.60f, -4447.22f, 14.2323f, 4.69982f },
		{ 14, -3622.47f, -4449.48f, 14.2464f, 3.43222f }

	},
	WaypointMoveType::Run,
	WaypointPathFlags::ExactSplinePath
};

// Longue marche de Jaina depuis la porte est jusqu'a la place de la
// citadelle, apres la bataille (phase HelpTheWounded).
WaypointPath const JainaPath01 =
{
	1,
	{
		{ 0 , -3661.13f, -4372.71f,  9.35f, 3.76f },
		{ 1 , -3663.74f, -4374.88f,  9.35f, 3.84f },
		{ 2 , -3669.37f, -4380.40f,  9.51f, 3.95f },
		{ 3 , -3673.05f, -4384.35f,  9.98f, 3.98f },
		{ 4 , -3674.91f, -4388.67f, 10.44f, 4.66f },
		{ 5 , -3674.43f, -4391.92f, 10.60f, 4.94f },
		{ 6 , -3672.68f, -4401.30f, 10.65f, 4.76f },
		{ 7 , -3672.45f, -4406.29f, 10.63f, 4.81f },
		{ 8 , -3670.06f, -4411.14f, 10.61f, 5.60f },
		{ 9 , -3666.06f, -4413.06f, 10.79f, 6.02f },
		{ 10, -3660.17f, -4414.00f, 10.57f, 6.23f },
		{ 11, -3654.43f, -4414.01f, 10.36f, 6.28f },
		{ 12, -3648.35f, -4414.78f, 10.10f, 6.02f },
		{ 13, -3641.69f, -4416.73f,  9.85f, 5.93f },
		{ 14, -3633.88f, -4420.13f,  9.68f, 5.79f },
		{ 15, -3626.89f, -4424.27f, 10.36f, 5.66f },
		{ 16, -3620.94f, -4429.00f, 11.27f, 5.55f },
		{ 17, -3617.26f, -4432.91f, 12.46f, 5.25f },
		{ 18, -3615.86f, -4435.97f, 13.30f, 4.95f },
		{ 19, -3615.46f, -4439.98f, 14.23f, 4.74f },
		{ 20, -3615.17f, -4448.12f, 14.23f, 3.24f },
		{ 21, -3624.34f, -4448.73f, 14.24f, 5.16f },
		{ 22, -3621.47f, -4454.07f, 14.24f, 4.75f },
		{ 23, -3619.56f, -4461.36f, 13.62f, 2.96f }
	},
	WaypointMoveType::Run,
	WaypointPathFlags::ExactSplinePath
};

// Jaina remonte de la table de banquet vers la place (fin de WaitForAmara).
WaypointPath const JainaPath02 =
{
	2,
	{
		{ 0, -3622.97f, -4461.50f, 13.62f, 0.44f },
		{ 1, -3621.30f, -4459.18f, 13.62f, 4.72f },
		{ 2, -3621.39f, -4453.81f, 14.24f, 5.10f },
		{ 3, -3622.92f, -4448.69f, 14.24f, 3.18f },
		{ 4, -3615.46f, -4448.43f, 14.23f, 4.72f },
		{ 5, -3615.43f, -4440.26f, 14.23f, 4.72f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Survol de Theramore par Kalecgos sous forme de dragon.
// NOTE : actuellement inutilise, npc_kalecgos_dragon pilote son vol par une
// spline cyclique autour de TheramorePoint01.
WaypointPath const KalecgosPath01 =
{
	1,
	{
		{ 0, -3669.02f, -4380.43f, 91.73f, 3.83f },
		{ 1, -3632.02f, -4446.40f, 86.31f, 4.46f },
		{ 2, -3698.27f, -4535.35f, 82.01f, 3.74f },
		{ 3, -3826.22f, -4533.19f, 81.69f, 3.09f },
		{ 4, -3852.28f, -4422.11f, 76.68f, 1.76f },
		{ 5, -3757.79f, -4344.35f, 73.02f, 0.48f }
	},
	WaypointMoveType::Run,
	WaypointPathFlags::FlyingPath
};

// -------------------------------------------------------------------------
// Arrivee des generaux au briefing (citadelle)
// -------------------------------------------------------------------------
// Chaque general spawne sur son point de depart puis rejoint sa place
// devant Jaina en suivant son chemin. Le point de spawn n'est pas repris
// dans le chemin : le premier noeud est la premiere destination, le
// dernier sa place au briefing (et sa position de repos).

// Marcus Jonathan.
WaypointPath const MarcusPath01 =
{
	1,
	{
		{ 0, -3707.11f, -4546.58f, 25.82f, 2.06f },
		{ 1, -3712.55f, -4546.98f, 25.82f, 3.31f },
		{ 2, -3714.47f, -4549.42f, 25.82f, 3.06f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Thaddus Stoutblow.
WaypointPath const ThaddusPath01 =
{
	1,
	{
		{ 0, -3706.48f, -4543.80f, 25.82f, 2.64f },
		{ 1, -3713.89f, -4545.59f, 25.82f, 3.35f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Horran Redmane.
WaypointPath const HorranPath01 =
{
	1,
	{
		{ 0, -3715.97f, -4527.79f, 25.82f, 5.18f },
		{ 1, -3717.43f, -4533.55f, 25.82f, 4.01f },
		{ 2, -3720.98f, -4534.48f, 25.82f, 4.20f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Amiral Aubrey.
WaypointPath const AubreyPath01 =
{
	1,
	{
		{ 0, -3714.63f, -4527.30f, 25.82f, 5.08f },
		{ 1, -3714.61f, -4532.58f, 25.82f, 4.38f },
		{ 2, -3717.84f, -4535.68f, 25.82f, 3.97f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Shandris Feathermoon : meme depart et premier point que Thaddus.
WaypointPath const ShandrisPath01 =
{
	1,
	{
		{ 0, -3706.48f, -4543.80f, 25.82f, 2.64f },
		{ 1, -3713.13f, -4542.09f, 25.82f, 3.60f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// General Tiras'alan : meme depart et premier point que Horran.
WaypointPath const TirasAlanPath01 =
{
	1,
	{
		{ 0, -3715.97f, -4527.79f, 25.82f, 5.18f },
		{ 1, -3712.89f, -4539.84f, 25.82f, 3.59f }
	},
	WaypointMoveType::Walk,
	WaypointPathFlags::ExactSplinePath
};

// Generaux arrives avec la flotte de la 7e Legion (Tides of War). Ici
// "dataId" contient une entry de creature (SummonCreature).
//   position    : spawn a l'entree de la citadelle, juste apres les archimages.
//   path        : marche jusqu'a leur place au briefing, devant Jaina.
//   delay       : Shandris et Tiras'alan partent du meme point que Thaddus et
//                 Horran ; les delais les font marcher l'un derriere l'autre.
// Leur poste de combat est dans actorsRelocation.
Location const generalsLocation[GENERALS_LOCATION] =
{
	{ NPC_MARCUS_JONATHAN,      { -3704.10f, -4552.23f, 25.82f, 2.06f }, { 0.f, 0.f, 0.f, 0.f }, &MarcusPath01,    0ms    },
	{ NPC_THADDUS_STOUTBLOW,    { -3702.53f, -4550.60f, 25.82f, 2.02f }, { 0.f, 0.f, 0.f, 0.f }, &ThaddusPath01,   380ms  },
	{ NPC_HORRAN_REDMANE,       { -3718.19f, -4524.01f, 25.82f, 5.25f }, { 0.f, 0.f, 0.f, 0.f }, &HorranPath01,    0ms    },
	{ NPC_ADMIRAL_AUBREY,       { -3717.14f, -4521.72f, 25.82f, 5.12f }, { 0.f, 0.f, 0.f, 0.f }, &AubreyPath01,    650ms  },
	{ NPC_SHANDRIS_FEATHERMOON, { -3702.53f, -4550.60f, 25.82f, 2.02f }, { 0.f, 0.f, 0.f, 0.f }, &ShandrisPath01,  800ms  },
	{ NPC_GENERAL_TIRAS_ALAN,   { -3718.19f, -4524.01f, 25.82f, 5.25f }, { 0.f, 0.f, 0.f, 0.f }, &TirasAlanPath01, 1000ms }
};

// =========================================================================
// Positions cosmetiques
// =========================================================================
// Foyers d'incendie allumes dans toute la ville a partir de la phase
// ALittleHelp : chaque position recoit un NPC_THERAMORE_FIRE_CREDIT
// portant l'aura de feu, que les joueurs eteignent au seau d'eau.
Position const FireLocation[FIRE_LOCATION]
{
	{ -3678.40f, -4371.85f, 11.68f, 2.03f },
	{ -3667.64f, -4363.02f, 10.83f, 1.19f },
	{ -3651.10f, -4380.16f, 10.88f, 2.42f },
	{ -3677.23f, -4398.54f, 10.88f, 0.00f },
	{ -3649.54f, -4408.82f, 10.50f, 0.00f },
	{ -3620.09f, -4439.64f, 13.71f, 5.01f },
	{ -3605.37f, -4456.89f, 32.25f, 4.97f },
	{ -3707.90f, -4522.16f, 37.54f, 0.32f },
	{ -3693.52f, -4541.62f, 12.30f, 0.89f },
	{ -3640.06f, -4517.35f, 9.462f, 2.54f },
	{ -3662.97f, -4483.28f, 10.67f, 1.46f },
	{ -3709.40f, -4500.12f, 12.53f, 3.76f },
	{ -3790.05f, -4526.94f, 11.03f, 3.79f },
	{ -3794.72f, -4538.27f, 10.89f, 1.98f },
	{ -3836.88f, -4554.55f, 9.221f, 1.72f },
	{ -3876.13f, -4540.68f, 11.20f, 2.08f },
	{ -3708.28f, -4468.44f, 30.39f, 3.34f },
	{ -3702.75f, -4419.57f, 44.48f, 1.29f },
	{ -3739.75f, -4400.20f, 25.44f, 0.00f },
	{ -3743.15f, -4423.85f, 27.96f, 4.65f },
	{ -3780.53f, -4376.54f, 16.14f, 2.84f },
	{ -3781.71f, -4328.35f, 10.04f, 1.32f },
	{ -3750.42f, -4317.50f, 9.403f, 0.00f },
	{ -3701.99f, -4325.82f, 11.38f, 0.00f },
	{ -3702.83f, -4340.57f, 11.41f, 4.71f },
	{ -3800.27f, -4278.82f, 26.05f, 6.27f },
	{ -3793.82f, -4365.30f, 27.49f, 4.97f },
	{ -3835.34f, -4392.50f, 11.02f, 3.50f },
	{ -3858.21f, -4435.02f, 10.52f, 2.29f },
	{ -3834.65f, -4441.25f, 24.46f, 0.00f },
	{ -3824.27f, -4452.03f, 12.81f, 3.02f },
	{ -3793.71f, -4471.57f, 14.37f, 0.00f }
};

// Positions de repli des archimages autour de la table de banquet
// (utilisees par la boucle de relocalisation de fin de scenario).
Position const UnitLocation[ARCHMAGES_RELOCATION] =
{
	{ -3615.08f, -4470.40f, 14.24f, 2.61f },
	{ -3609.72f, -4467.73f, 14.24f, 3.78f },
	{ -3619.52f, -4473.30f, 14.24f, 1.62f },
	{ -3622.97f, -4467.49f, 14.24f, 0.16f },
	{ -3618.41f, -4453.12f, 14.24f, 3.47f },
	{ -3613.38f, -4458.41f, 13.62f, 5.84f }
};

// =========================================================================
// Positions clefs du scenario
// =========================================================================
Position const KinndyPoint01    = { -3748.06f, -4442.12f, 30.55f, 1.24f }; // Kinndy rejoint la table du conseil
Position const KinndyPoint02    = { -3725.93f, -4543.47f, 25.82f, 0.11f }; // Kinndy sur la place, phase Evacuation
Position const JainaPoint01     = { -3751.32f, -4438.13f, 30.55f, 0.40f }; // Jaina a la table du conseil (declenche EVENT_THE_COUNCIL)
Position const JainaPoint02     = { -3731.47f, -4547.05f, 27.11f, 0.25f }; // Jaina sur la place, phase ALittleHelp
Position const JainaPoint03     = { -3658.39f, -4372.87f,  9.35f, 0.69f }; // Jaina sur la ligne de front (porte est)
Position const JainaPoint05     = { -3760.76f, -4439.07f, 64.94f, 4.231f }; // Jaina au sommet de la tour (RetrieveRhonin) : sa place dans la scene de l'explosion (12.1.7, plan 1110)
Position const JainaPoint06     = { -3619.56f, -4461.36f, 13.62f, 2.96f }; // Jaina a la table de banquet (WaitForAmara)
Position const RhoninPoint01    = { -3622.97f, -4461.50f, 13.62f, 0.44f }; // Rhonin a la table de banquet
Position const RhoninPoint02    = { -3767.95f, -4451.37f, 65.00f, 4.263f }; // Rhonin au sommet de la tour, en train de canaliser : sa place dans la scene de l'explosion (12.1.7)
Position const PainedPoint01    = { -3747.93f, -4442.05f, 30.54f, 1.54f }; // Pained a la table du conseil
Position const PainedPoint02    = { -3660.60f, -4372.12f,  9.36f, 0.68f }; // Pained aux cotes de Jaina, porte principale (bataille)
Position const PainedPoint03    = { -3659.07f, -4365.56f, 10.06f, 0.14f }; // Peine recule depuis Thalen
Position const TervoshPoint01   = { -3720.83f, -4551.10f, 25.82f, 1.35f }; // Tervosh sur la place, phase Evacuation
Position const KalecgosPoint01  = { -3730.39f, -4550.39f, 27.11f, 0.54f }; // Kalecgos sur la place, phase Evacuation
Position const PortalPoint01    = { -3712.42f, -4539.62f, 25.82f, 3.59f }; // Portail de Dalaran (arrivee des archimages)
Position const PortalPoint02    = { -3783.51f, -4171.07f,  7.77f, 4.73f }; // Portail d'Orgrimmar (arrivee de la Horde)
Position const PortalPoint03    = { -3759.50f, -4437.89f, 64.94f, 4.215f }; // Portail du sommet de la tour (Rhonin le detourne vers un ilot) : portail de la scene de l'explosion (12.1.7, plan 1140)
Position const HedricPoint01    = { -3717.79f, -4522.24f, 25.82f, 5.16f }; // Hedric sur la place, phase Evacuation
Position const HedricPoint02    = { -3725.24f, -4540.07f, 25.82f, 5.98f }; // Hedric recule devant le portail de Dalaran
Position const HedricPoint03    = { -3625.58f, -4447.94f, 14.24f, 4.99f }; // Hedric a la table de banquet
Position const JaneneFirePoint  = { -3626.34f, -4434.43f, 13.10f, 5.58f }; // Janene devant l'auberge, contre l'incendie (bataille)
Position const ExplodingPoint01 = { -3648.24f, -4364.96f,  9.68f, 3.78f }; // Point d'impact des explosions cosmetiques
Position const ThalenPoint02    = { -3728.51f, -4555.08f,  4.74f, 2.78f }; // Cellule de Thalen, a la citadelle (des sa capture)
Position const TablePoint01     = { -3627.93f, -4459.00f, 13.62f, 2.60f }; // Table de banquet invoquee pour le repas
Position const TheramorePoint01 = { -3753.48f, -4444.54f, 90.07f, 0.00f }; // Centre du cercle de vol de Kalecgos dragon
Position const VereesaPoint01   = { -3703.94f, -4555.59f, 25.82f, 3.61f }; // Vereesa Windrunner devant le portail
Position const TheramoreUnder   = { -3744.78f, -4437.85f, 27.47f, 0.83f }; // Position undermap

// =========================================================================
// Helpers
// =========================================================================

// Cherche l'allie avec le pourcentage de PV le plus bas dans la portee donnee.
// Renvoie nullptr si aucun allie n'est trouve, ou si le seul candidat est le
// lanceur lui-meme et que withSelf vaut false.
inline Unit* FindLowestHealthFriend(Unit const* obj, float range, bool withSelf = false)
{
	Unit* lowest = nullptr;
	uint32 lowestPct = 100;

	std::list<Unit*> friendList;
	Trinity::AnyFriendlyUnitInObjectRangeCheck check(obj, obj, range);
	Trinity::UnitListSearcher<Trinity::AnyFriendlyUnitInObjectRangeCheck> finder(obj, friendList, check);
	Cell::VisitGridObjects(obj, finder, range);

	for (Unit* u : friendList)
	{
		// Si la cible est le lanceur lui-meme, on la saute
		if (!withSelf && u->GetGUID() == obj->GetGUID())
		{
			continue;
		}

		uint32 pct = u->GetHealthPct();
		if (pct < lowestPct)
		{
			lowestPct = pct;
			lowest = u;
		}
	}

	return lowest;
}

// =========================================================================
// Verrous de coherence tableaux / constantes
// =========================================================================
// Chaque tableau est parcouru avec la constante correspondante comme borne :
// si les deux divergent, on lit hors des bornes. Ces assertions font echouer
// la compilation plutot que de laisser passer le probleme.
static_assert(sizeof(TowerBarriers) / sizeof(TowerBarriers[0]) == TOWER_BARRIERS_LOCATION,
	"TowerBarriers count must match TOWER_BARRIERS_LOCATION");
static_assert(sizeof(perithLocation) / sizeof(perithLocation[0]) == PERITH_LOCATION,
	"perithLocation count must match PERITH_LOCATION");
static_assert(sizeof(archmagesLocation) / sizeof(archmagesLocation[0]) == ARCHMAGES_LOCATION,
	"archmagesLocation count must match ARCHMAGES_LOCATION");
static_assert(sizeof(actorsRelocation) / sizeof(actorsRelocation[0]) == ACTORS_RELOCATION,
	"actorsRelocation count must match ACTORS_RELOCATION");
static_assert(sizeof(generalsLocation) / sizeof(generalsLocation[0]) == GENERALS_LOCATION,
	"generalsLocation count must match GENERALS_LOCATION");
static_assert(sizeof(generalsAftermath) / sizeof(generalsAftermath[0]) == GENERALS_AFTERMATH,
	"generalsAftermath count must match GENERALS_AFTERMATH");
static_assert(sizeof(archmagesRelocation) / sizeof(archmagesRelocation[0]) == ARCHMAGES_RELOCATION,
	"archmagesRelocation count must match ARCHMAGES_RELOCATION");
static_assert(sizeof(FireLocation) / sizeof(FireLocation[0]) == FIRE_LOCATION,
	"FireLocation count must match FIRE_LOCATION");
static_assert(sizeof(UnitLocation) / sizeof(UnitLocation[0]) == ARCHMAGES_RELOCATION,
	"UnitLocation count must match ARCHMAGES_RELOCATION");
static_assert(sizeof(TheramoreStreets) / sizeof(TheramoreStreets[0]) == THERAMORE_STREET_NODES,
	"TheramoreStreets count must match THERAMORE_STREET_NODES");
static_assert(sizeof(TheramoreStreetLinks) / sizeof(TheramoreStreetLinks[0]) == THERAMORE_STREET_LINKS,
	"TheramoreStreetLinks count must match THERAMORE_STREET_LINKS");
static_assert(THERAMORE_STREET_BOARDING < THERAMORE_STREET_NODES,
	"THERAMORE_STREET_BOARDING must be a node of TheramoreStreets");
static_assert(THERAMORE_STREET_GANGPLANK < THERAMORE_STREET_BOARDING,
	"THERAMORE_STREET_GANGPLANK must come before THERAMORE_STREET_BOARDING");

// =========================================================================
// Helper de registration pour les AIs des creatures du scenario
// =========================================================================
template <class AI>
class TheramoreCreatureScript : public CreatureScript
{
	public:
	TheramoreCreatureScript(char const* name) : CreatureScript(name)
	{
	}
	CreatureAI* GetAI(Creature* creature) const override
	{
		return GetInstanceAI<AI>(creature, BFTScriptName);
	}
};

#define RegisterTheramoreAI(ai_name) new TheramoreCreatureScript<ai_name>(#ai_name);

#endif // BATTLE_FOR_THERAMORE_H_
