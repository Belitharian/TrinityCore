--! Dalaran 5.1: zto - Jaina and Anduin Convo - Kaelthas assistants
WaitForTrigger("scene start")

for i=1, #kaelthasAssistant do
	kaelthasAssistant[i]:SetFacingToAbs(Vector:New(5938.86, 506.132, 650.178))
	PlayLoopingSplitBodyAnim(kaelthasAssistant[i], Animations.EmoteReadLoop )
end 