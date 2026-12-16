#ifndef DALARAN_CONVO_H_
#define DALARAN_CONVO_H_

#include "Define.h"

/*
 * Le Destin de Dalaran (map 5003)
 *
 * Plus d'instance ni de scenario. Deroule :
 *   - le joueur arrive par le portail d'entree (decor, non cliquable),
 *     depuis Theramore : portail ouvert apres la quete Brise-peur
 *     (gameobject 1550028, sort serveur 1550028) ;
 *   - sur le balcon, l'areatrigger 500000 lance la conversation 60000
 *     (Anduin : « Mon pere ne demande pas au Kirin Tor... », Jaina) ; a la
 *     fin, Jaina donne la quete 500002 (apres Brise-peur, 500001) ;
 *   - quete en cours : le gossip de Jaina lance la scene 500200 (package
 *     50200). Jaina raconte a Anduin l'histoire du Kirin Tor ; la camera
 *     visite les souvenirs, des acteurs de la scene places sur les PNJ et
 *     GameObjects spawn a la main sur la map. La fin de la scene valide la
 *     quete, rendue a Jaina ;
 *   - le portail de sortie n'apparait qu'une fois la scene vue (conditions) ;
 *     il mene a la Purge de Dalaran (gameobject 1550025, sort serveur 1550025, quete
 *     500003 donnee par Jaina au rendu).
 *
 * Scene : sql/custom/scenes/dalaran_fate/scene/*.lua, generee par
 * sql/custom/scenes/build_dalaran_fate.py.
 * Quete, introduction, portails : sql/custom/world/2026_12_01_01_world_dalaran_fate_quest.sql
 *
 * Commentaires en francais sans accents (encodage TC).
 */

enum DalaranFateMisc
{
	MAP_DALARAN_FATE                        = 5003,

	NPC_JAINA_PROUDMOORE                    = 68108,
	NPC_ANDUIN_WRYNN                        = 68106,
	GOSSIP_MENU_JAINA                       = 65006,

	// Recherche des vrais PNJ du balcon, masques pendant la scene
	BALCONY_SEARCH_RANGE                    = 30,

	// Orientation courante de Jaina et Anduin, lue par la scene a son debut
	// (00_Emerald.lua : degres x 100, + 1)
	WORLD_STATE_JAINA_FACING                = 900002,
	WORLD_STATE_ANDUIN_FACING               = 900003,

	// Quete : donnee par Jaina a la fin de l'introduction, validee par la scene
	// (credit sur Jaina), rendue a Jaina. Gossip et portail de sortie en
	// dependent (conditions).
	QUEST_DALARAN_FATE                      = 500002,

	// Introduction : areatrigger du balcon, conversation Anduin / Jaina
	CONVERSATION_INTRODUCTION               = 60000,
	INTRODUCTION_REPLAY_DELAY               = 30,       // secondes avant de pouvoir la rejouer

	// Scene : Jaina raconte le Kirin Tor (scene_template 500200, package 50200)
	SCENE_DALARAN_FATE                      = 500200,

	// La cloche Divine (500005), donnee par Jaina : Anduin et Jaina parlent de
	// la direction du Kirin Tor (conversation 60006, lignes 54318-54321,
	// generee par sql/custom/scenes/build_conversations.py)
	QUEST_DIVINE_BELL                       = 500005,
	CONVERSATION_KIRIN_TOR                  = 60006,
	CONVERSATION_ACTOR_IDX_KIRIN_TOR_ANDUIN = 0,
	CONVERSATION_ACTOR_IDX_KIRIN_TOR_JAINA  = 1,
	CONVERSATION_LINE_KIRIN_TOR_PORTAL      = 54321,    // « Je sais. Le portail pour Darnassus est ouvert. »

	// Le ciel de la map (sort 389962, ciel de Legion Remix) est pose par
	// spell_area : sql/custom/world/2026_12_01_00_world_dalaran_fate_skybox.sql
};

#endif // DALARAN_CONVO_H_
