-- Kael thas et ses nobles (souvenir) : d apres « ... - Kaelthas assistants ».
-- Emerald : les deux nobles sont a genoux, a leurs points releves en jeu, et
-- Kael thas lance le sort 1300545 pendant son plan.
WaitForTrigger("scene start")

for i=1, #kaelthasAssistant do
	kaelthasAssistant[i]:PlayLoopingFullBodyAnim(Animations.KneelLoop)
end

WaitForTrigger("Camera - Kelthuzad Cam")
while not Triggers["Camera - Jaina Close Up 1"] do
	kaelthas:CastSpell(1300545, kaelthas)
	Wait(4)
end
