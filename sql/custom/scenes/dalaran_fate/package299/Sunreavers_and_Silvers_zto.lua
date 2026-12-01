--! Dalaran 5.1: zto - Jaina and Anduin Convo - Sunreavers and Silvers (zto)
WaitForTrigger("scene start")

for i=1, #sunreavers do
	Wait(0.5)
	local rand = math.random(#rpEmotes)
	PlayLoopingSplitBodyAnim(sunreavers[i], rpEmotes[rand] )
end

for i=1, #silvers do
	local rand = math.random(#rpEmotes)
	PlayLoopingSplitBodyAnim(silvers[i], rpEmotes[rand] )
end 