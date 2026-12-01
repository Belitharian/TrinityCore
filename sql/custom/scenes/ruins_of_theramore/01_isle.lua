--! scene 500012
--! name Emerald - RFT - Isle
-- L ilot apres la bataille (etape Trouver Jaina, Tides of War) : Kalecgos
-- rejoint Jaina, elle refuse de l ecouter et se teleporte seule dans les
-- ruines. Lancee a la validation de CRITERIA_TREE_FIND_JAINA_01 ; a la fin,
-- le serveur fait reapparaitre Jaina dans les ruines et y envoie les joueurs.

-- Jaina reste a sa place pendant toute la scene : elle ne se retourne pas,
-- ses regards ne tournent que la tete et le buste (CannotTurn).
Spawn("Jaina", NPC(NPC_JAINA_PROUDMOORE), POS(JainaPoint01))
Spawn("Kalec", NPC(NPC_KALECGOS),         POS(KalecgosPoint01))
CannotTurn("Jaina", true)
CannotTurn("Kalec", true)
Ready()

-- Kalecgos accourt vers Jaina.
Follow("Kalec", PATH(KalecgosPath01))
Next(3)

Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_01))
LookAt("Kalec", "Jaina")
LookAt("Jaina", "Kalec")
Next(2)

Say("Jaina", T(NPC_JAINA_PROUDMOORE, SAY_ISLE_JAINA_01))
Next(12)

Say("Jaina", T(NPC_JAINA_PROUDMOORE, SAY_ISLE_JAINA_02))
Next(20.5)

-- Kalecgos s approche d elle a pas lents, le temps de sa replique.
Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_02))
MoveTo("Kalec", WALK * CONST(KALECGOS_WALK_SPEED_RATE), POS(KalecgosPoint02))
Next(25.5)

Say("Jaina", T(NPC_JAINA_PROUDMOORE, SAY_ISLE_JAINA_03))
Next(10.5)

Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_03))
Next(4.5)

Say("Jaina", T(NPC_JAINA_PROUDMOORE, SAY_ISLE_JAINA_04))
Next(13)

-- "...l energie arcanique vous a deja..." : Jaina le coupe sur "deja". Le
-- son dure 8,24 s, "de-" arrive a ~8,0 s et la voix de Jaina demarre a
-- 0,18 s dans son propre fichier : sa replique part a 7,85 s, sans attendre
-- la fin de celle de Kalecgos (Speech remis a "fini").
Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_04))
Speech = { done = true }
Next(7.85)

Say("Jaina", T(NPC_JAINA_PROUDMOORE, SAY_ISLE_JAINA_05))
Next(3.5)

Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_05))
Next(7.5)

-- "...Revenons plus tard, quand ce sera sur, et..." : Jaina le coupe sur
-- "et". Le son dure 7,6 s, "et" va de 7,30 a 7,55 s et la voix de Jaina
-- demarre a 0,20 s dans son propre fichier : sa replique part a 7,15 s.
Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_06))
Speech = { done = true }
Next(7.15)

Say("Jaina", T(NPC_JAINA_PROUDMOORE, SAY_ISLE_JAINA_06))
Next(14)

-- Jaina lance sa teleportation : l echo d Aluneth (visuel joue par le
-- serveur, signal "Aluneth"). Kalecgos recule devant sa magie, sans la
-- quitter des yeux, a la vitesse du recul d Hedric devant le portail (plus
-- lent, ses pieds glissaient sur l animation).
Cue("Aluneth")
MoveBackward("Kalec", BACK_STEADY, POS(KalecgosBackOffPoint), "Jaina")
Next(6)

-- Explosion arcanique (signal "AlunethFreed") : Jaina se dissout.
ClearLookOf("Kalec")
ClearLookOf("Jaina")
Cue("AlunethFreed")
Aura("Jaina", "dissolve", SV(SPELL_COSMETIC_ARCANE_DISSOLVE))
Next(0.8)

Hide("Jaina", 2)
Next(2)

-- Kalecgos se tourne vers les joueurs.
Say("Kalec", T(NPC_KALECGOS, SAY_ISLE_KALECGOS_07))
FaceTo("Kalec", PLAYER)
Next(4)
Finish()
