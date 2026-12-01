-- Kalecgos et Jaina (souvenir) : d apres « ... - Kalecgos ». Emerald :
-- Kalecgos fait lentement les cent pas entre ses deux points en parlant
-- (TalkSubdued sur le haut du corps, la marche continue en bas) ; Jaina, a
-- son point, lui repond de temps en temps. Ils se suivent de la tete et du
-- buste seulement.
WaitForTrigger("scene start")

PlayLoopingSplitBodyAnim(kalec, TALK_SUBDUED)
kalec:SetHeadFacingToTarget(jaina2, HEAD_OFFSET)

scene:AddCoroutine(function()
	while true do
		Wait(4 + math.random() * 3)
		jaina2:PlayOneShotSplitBodyAnim(TALK_SUBDUED)
	end
end)

while true do
	RunToLocation(kalec, KALEC_WALK_SPEED, KALEC_POINT_2[1], KALEC_POINT_2[2], KALEC_POINT_2[3], KALEC_POINT_2[4])
	kalec:SetHeadFacingToTarget(jaina2, HEAD_OFFSET)
	Wait(1.5)
	RunToLocation(kalec, KALEC_WALK_SPEED, KALEC_POINT_1[1], KALEC_POINT_1[2], KALEC_POINT_1[3], KALEC_POINT_1[4])
	kalec:SetHeadFacingToTarget(jaina2, HEAD_OFFSET)
	Wait(1.5)
end
