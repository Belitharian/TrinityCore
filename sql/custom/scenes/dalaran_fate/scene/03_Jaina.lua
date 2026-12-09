-- Jaina (balcon) : d apres « ... - Jaina ». Emerald : elle ne marche plus
-- (la balustrade la cachait) et reste a son spawn. D abord elle suit Anduin
-- de la tete et du buste seulement (Anduin est a une centaine de degres sur
-- son cote : un regard direct la ferait pivoter) ; sur « Chaque jour, je me
-- demande... », elle se tourne entierement vers lui.
WaitForTrigger("scene start")
LookWithin(jaina, anduin, 70)

WaitForTrigger("Camera - Jaina Close Up 1")
jaina:SetFacingToTarget(anduin, HEAD_OFFSET)
jaina:SetHeadFacingToTarget(anduin, HEAD_OFFSET)
