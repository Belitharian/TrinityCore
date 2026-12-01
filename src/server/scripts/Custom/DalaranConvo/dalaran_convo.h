#ifndef DALARAN_CONVO_H_
#define DALARAN_CONVO_H_

#include "Define.h"

/*
 * Le Destin de Dalaran (map 5003)
 *
 * Plus d'instance ni de scenario : le gossip de Jaina, sur le balcon, lance
 * la scene 500200 (package 50200). Jaina raconte a Anduin l'histoire du
 * Kirin Tor ; la camera visite les souvenirs, des acteurs de la scene places
 * sur les PNJ et GameObjects spawn a la main sur la map.
 *
 * Scene : sql/custom/scenes/dalaran_fate/dalaran_fate.lua, generee par
 * sql/custom/scenes/build_dalaran_fate.py.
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

	// Scene : Jaina raconte le Kirin Tor (scene_template 500200, package 50200)
	SCENE_DALARAN_FATE                      = 500200,

	// Ciel de la map, pose a l'arrivee
	SPELL_SKYBOX                            = 389962,
};

#endif // DALARAN_CONVO_H_
