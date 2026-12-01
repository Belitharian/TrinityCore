-- Kel Thuzad (souvenir) : copie de « ... - Kelthuzad », au lieu de Kael thas.
-- Emerald : il canalise (sort 196368) pendant toute la scene.
WaitForTrigger("scene start")
kelthuzad:PlaySpellStateVisual(SV(196368))

WaitForTrigger("kelthuzad - cross")

undead2:FollowPathAtSpeed(kelthuzadWalkPath, 6, true)
