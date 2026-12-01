--! scene 500011
--! name Emerald - BFT - Retrieve Rhonin
-- Dernier acte au sommet de la tour : le joueur rejoint Jaina et Rhonin qui
-- canalisent. Lancee a la validation de CRITERIA_TREE_RETRIEVE ; a la fin,
-- le serveur leve EVENT_REDUCE_IMPACT (scene 46 de l explosion).
-- Depuis le 2026-11-08, tout le dialogue (SAY_IRIS_XPLOSION_01 a 10) est dit
-- dans la scene de l explosion (cinematique 12.1.7, build_timeline_scenes.py) :
-- cette scene ne garde que la mise en place, sinon les repliques passaient
-- deux fois.

Spawn("Jaina",  NPC(NPC_JAINA_PROUDMOORE), POS(JainaPoint05))
Spawn("Rhonin", NPC(NPC_RHONIN),           POS(RhoninPoint02))
Sheathe("Jaina", false)
Sheathe("Rhonin", false)
Aura("Jaina", "channel", SV(SPELL_PORTAL_CHANNELING_01))
Aura("Rhonin", "channel", SV(SPELL_PORTAL_CHANNELING_03))
CannotTurn("Jaina", true)
CannotTurn("Rhonin", true)
Ready()

GlanceAt("Jaina", "Rhonin")
Next(2)
Finish()
