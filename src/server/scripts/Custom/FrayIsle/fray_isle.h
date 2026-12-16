#ifndef FRAY_ISLE_H_
#define FRAY_ISLE_H_

#include "Define.h"
#include "Duration.h"
#include "Position.h"

/*
 * Ile de Fray (map 5004, tuiles Kalimdor de Durotar et d'Orgrimmar) : quete
 * 500006 « La maree de la vengeance », entre Brise-peur (500001) et le Destin
 * de Dalaran (500002). Tides of War, chapitres 24-25 : apres Theramore, Jaina
 * traverse le camp des pirates de Mers-du-Sud et leve avec l'Iris de
 * focalisation un raz-de-maree vers Orgrimmar. Thrall retient la vague,
 * Kalecgos la ramene a la raison.
 *
 * 1. Escorte (EscortAI, chemin 5000640 en base) : Jaina (500064) part de la
 *    plage sud quand un joueur avec la quete s'approche, abat le pirate qui
 *    l'interpelle et traverse le camp en combattant.
 * 2. La vague, au bout du chemin (roman, ch. 25) : conversation 60007
 *    (Jaina, Thrall, Kalecgos) ; Jaina canalise, la vague (gameobject
 *    1550022) se dresse au large, Thrall arrive en marchant sur l'eau.
 *    Combat entre Jaina et Thrall, puis conversation 60008 : Kalecgos
 *    apparait, Jaina cede, Thrall s'en va sur son loup spectral. A la fin :
 *    credit 500064, quete terminee.
 * 3. Kalecgos (500065) et Jaina restent 10 min apres la vague. Au rendu de la
 *    quete a Kalecgos : outro 60009, puis Jaina s'envole sur son dos. Le
 *    portail 1550040 mene au Destin de Dalaran.
 *
 * Positions : sql/custom/world/2026_12_11_01_world_fray_isle_spawns.sql
 * reprend celles-ci pour les spawns.
 */

namespace FrayIsle
{
	constexpr uint32 MAP_FRAY_ISLE              = 5004;
	constexpr uint32 QUEST_TIDE_OF_VENGEANCE    = 500006;

	// PNJ
	constexpr uint32 NPC_JAINA_PROUDMOORE       = 500064;   // escorte, vague, outro ; credit de la quete
	constexpr uint32 NPC_KALECGOS               = 500065;   // invoque pour la vague, puis rend la quete
	constexpr uint32 NPC_THRALL_EVENT           = 500067;   // Thrall pendant la vague (invoque)
	constexpr uint32 NPC_HECKLER                = 500076;   // pirate qui interpelle Jaina au depart

	// Pirates de Mers-du-Sud (copies des officiels, npc_fray_isle_pirate)
	constexpr uint32 NPC_SOUTHSEA_CUTTHROAT     = 500068;   // coupe-gorge : poison, taillade
	constexpr uint32 NPC_GLOMP                  = 500071;   // renversement

	constexpr uint32 SPELL_PIRATE_SHOOT         = 6660;     // Tir (fusil)
	constexpr uint32 SPELL_PIRATE_POISON        = 744;
	constexpr uint32 SPELL_SWASHBUCKLING_SLICE  = 75361;
	constexpr uint32 SPELL_KNOCKDOWN            = 5164;

	constexpr uint32 GO_TIDAL_WAVE              = 1550022;  // « Tidal Wave »
	constexpr uint32 GO_BOOK_OF_ANTONIDAS       = 1550041;  // livre flottant autour de Jaina pendant la vague
	constexpr uint32 GO_FOCUSING_IRIS           = 1550042;  // Iris reduite, devant elle
	constexpr uint32 CONVERSATION_TIDAL_WAVE    = 60007;    // partie 1 : dispute, jusqu'a « La Horde a choisi son destin »
	constexpr uint32 CONVERSATION_TIDAL_WAVE_2  = 60008;    // partie 2, apres le combat : « Combattez Garrosh » jusqu'a la fin

	// Echanges entre Jaina et conversation_fray_isle_tidal_wave
	enum TidalWaveActions : int32
	{
		ACTION_WAVE_LEAD            = 1,    // Jaina -> premiere conversation : joue la scene
		ACTION_WAVE_SCENE_OVER      = 2,    // partie 2 retiree -> Jaina s'en va
		ACTION_WAVE_FIGHT           = 3,    // partie 1 retiree -> Jaina se bat contre Thrall
		ACTION_THRALL_FIGHT         = 4,    // Jaina -> Thrall : combat
		ACTION_THRALL_THROWN        = 5,    // Thrall -> Jaina : il a ete projete, fin du combat
	};

	// Objets de la scene, passes de la partie 1 a Jaina puis a la partie 2
	enum TidalWaveGuids : int32
	{
		GUID_WAVE                   = 0,
		GUID_BOOK                   = 1,
		GUID_IRIS                   = 2,
	};

	constexpr uint32 PATH_ESCORT                = 5000640;  // waypoint_path

	// Lignes de la conversation 60007 (build_conversations.py)
	enum WaveLines
	{
		LINE_JAINA_ARRIVAL          = 54323,    // « Personne ne m'arretera. »
		LINE_JAINA_GARROSH          = 54324,
		LINE_THRALL_STOP            = 54325,    // « Jaina ! Arretez ! »
		LINE_JAINA_THRALL           = 54326,
		LINE_THRALL_ELEMENTS        = 54327,
		LINE_JAINA_HORDE            = 54328,
		LINE_THRALL_CHILDREN        = 54329,
		LINE_JAINA_KINNDY           = 54330,    // la vague se libere, Thrall la retient
		LINE_KALECGOS_IRIS          = 54331,    // Kalecgos apparait
		LINE_JAINA_JUSTICE          = 54332,
		LINE_KALECGOS_DEAD          = 54333,
		LINE_THRALL_VENGEANCE       = 54334,
		LINE_JAINA_YOU_ARE_RIGHT    = 54351,    // « Vous avez raison, Kalec », a genoux
		LINE_JAINA_ENEMY            = 54352,    // elle se releve : « Garrosh ne peut etre que mon ennemi »
		LINE_JAINA_RELEASE          = 54335,    // Jaina cede : « Je m'en servirai pour proteger mon peuple »
		LINE_JAINA_OWN_MASTER       = 54350,    // « Je suis mon propre maitre » : la vague se brise
		LINE_JAINA_MOURN            = 54336,    // ajouts : la dispute s'allonge
		LINE_JAINA_GARROSH_WAR      = 54337,
		LINE_THRALL_BUTCHER         = 54338,
		LINE_JAINA_RIGHT            = 54339,
		LINE_KALECGOS_ARTHAS        = 54340,    // suivie d'un long silence : Jaina tombe a genoux
		// Adieux (fin du ch. 25), a la suite de LINE_JAINA_RELEASE
		LINE_THRALL_WARRIORS        = 54341,    // « le sang de guerriers, pas d'enfants »
		LINE_JAINA_HEART            = 54342,
		LINE_THRALL_MAELSTROM       = 54343,
		LINE_JAINA_SO_DO_I          = 54344,    // derniere de 60008, puis 7 s : Thrall part
		// Outro (60009), au rendu de la quete
		LINE_JAINA_ASK_KALECGOS     = 54345,
		LINE_KALECGOS_BEAR          = 54346,
		LINE_JAINA_ORGRIMMAR        = 54347,    // derniere : Jaina part sur Kalecgos
	};

	// Sorts
	constexpr uint32 SPELL_FIREBALL             = 133;
	constexpr uint32 SPELL_FEIGN_DEATH          = 421412;
	constexpr uint32 SPELL_BURNING              = 374605;
    constexpr uint32 SPELL_FROSTBOLT            = 116;
    constexpr uint32 SPELL_FIRE_BLAST           = 108853;   // Trait de feu (instantane)
    constexpr uint32 SPELL_CONE_OF_COLD         = 350003;   // Cône de froid

	// Orage pendant la vague : musique (hotfix _10) et ciel (hotfix _07)
	constexpr uint32 LIGHT_MAP_DEFAULT          = 500004;   // Light par defaut de la map 5004
	constexpr uint32 LIGHT_STORM                = 500009;   // ciel d'orage de l'ile des Sirenes (LightParams de la 9871), sur la map 5004
	constexpr uint32 SPELL_IRIS_CHANNEL         = 274717;
	constexpr uint32 SPELL_THRALL_CHANNEL       = 285934;   // Thrall retient la vague
	constexpr uint32 SPELL_TELEPORT_IN          = 357601;   // arrivee de Kalecgos

	// Thrall pendant le combat contre Jaina (sorts de chaman de Theramore)
	constexpr uint32 SPELL_THRALL_LIGHTNING_BOLT = 1246687;
	constexpr uint32 SPELL_THRALL_LAVA_BURST    = 290423;
	constexpr uint32 SPELL_THRALL_FROST_SHOCK   = 290441;
	// Le temps du combat, Thrall passe dans une faction de la Horde sans
	// drapeau PvP, ennemie de celle de Jaina (894, Theramore, en base)
	constexpr uint32 FACTION_THRALL_FIGHT       = 29;       // Orgrimmar (immunise aux joueurs)

	// Adieux : Thrall part sur son loup spectral, Jaina sur Kalecgos en dragon
	constexpr uint32 DISPLAY_THRALL_WOLF        = 37159;    // loup spectral (PNJ 49488)

	// Outro, au rendu de la quete a Kalecgos (500065) : conversation 60009,
	// puis Kalecgos se transforme (il devient invisible) et le dragon
	// vehicule 500079 (vehicule 5864 : un siege sur l'attache 0, animation de
	// monture ; dragonkalecgos2 n'a pas l'attache 27) apparait a sa place.
	constexpr uint32 CONVERSATION_OUTRO         = 60009;
	constexpr Seconds AFTERMATH_DURATION        = 10min;    // apres la vague, Kalecgos et Jaina restent pour le rendu de la quete
	constexpr uint32 NPC_KALECGOS_DRAGON        = 500079;   // Kalecgos dragon, vehicule
	constexpr uint32 SPELL_KALECGOS_TRANSFORM   = 1238361;  // transformation de Kalecgos

	// Repliques jouees par Talk pendant l'escorte (creature_text 500064) ;
	// celles de la vague passent par la conversation.
	enum JainaTexts
	{
		SAY_JAINA_START             = 0,
		SAY_JAINA_HECKLER           = 1,
		SAY_JAINA_KILL              = 3,
	};

	enum HecklerTexts
	{
		SAY_HECKLER                 = 0,
	};

	// Escorte
	constexpr float  ESCORT_START_RANGE         = 15.0f;    // un joueur avec la quete a cette distance
	constexpr float  WAVE_RANGE                 = 60.0f;    // joueurs qui suivent la conversation de la vague
	constexpr uint32 JAINA_RESPAWN_SECONDS      = 60;

	const Position JainaStartPoint      = { -1674.31f, -4305.48f, 4.37f, 1.48f };  // retouchee en jeu
	const Position HecklerPoint         = { -1668.00f, -4292.00f, 4.50f, 4.28f };  // face a Jaina, a cote du chemin

	// La vague (bout du chemin d'escorte et positions relevees en jeu)
	const Position JainaWavePoint       = { -1624.63f, -4130.02f, 2.31f, 0.19f };  // face a la vague
	// Le modele de la vague s'etend le long de son axe : orientation a -90 degres
	// de la direction de Jaina (1.76 + pi) pour qu'elle deferle vers le large et
	// non vers la plage
	const Position WavePoint            = { -1408.59f, -4088.38f, 0.00f, 4.90f };
	const Position ThrallSpawnPoint     = { -1648.34f, -4074.39f, 0.00f, 5.12f };  // sur l'eau, au nord
	const Position ThrallWavePoint      = { -1626.61f, -4123.35f, 1.99f, 5.09f };
	const Position KalecgosWavePoint    = { -1622.73f, -4137.78f, 2.09f, 1.45f };
	// Adieux : Thrall repart d'ou il etait venu, Kalecgos s'envole vers
	// Orgrimmar (au nord)
	const Position JainaRealizePoint    = { -1626.79f, -4131.30f, 2.13f };  // « Vous avez raison » : elle lache l'Iris et recule
	const Position JainaOutroPoint      = { -1626.15f, -4123.09f, 2.01f };  // outro : elle recule avant la transformation de Kalecgos
	const Position ThrallLeavePoint     = { -1566.05f, -3925.51f, 5.86f };  // il disparait en y arrivant (~207 m)
	constexpr uint32 MOVE_THRALL_LEAVE          = 12;       // id du depart de Thrall sur son loup
	constexpr Milliseconds THRALL_LEAVE_MAX_TIME = 30s;      // filet : disparition s'il n'arrive pas
	const Position KalecgosTakeoffPoint = { -1600.0f, -4140.0f, 25.0f };
	const Position KalecgosFlightPoint  = { -1250.0f, -4190.0f, 90.0f };
}

#endif // FRAY_ISLE_H_
