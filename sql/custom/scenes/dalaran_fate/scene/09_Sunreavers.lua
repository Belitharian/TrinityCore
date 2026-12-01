-- Saccage-Soleil et Concordat argente : copie de « ... - Sunreavers and
-- Silvers (zto) ». Emerald : Aethas discute avec eux.
WaitForTrigger("scene start")

PlayLoopingSplitBodyAnim(aethas, Animations.EmoteTalk )

for i=1, #sunreavers do
	Wait(0.5)
	local rand = math.random(#rpEmotes)
	PlayLoopingSplitBodyAnim(sunreavers[i], rpEmotes[rand] )
end

for i=1, #silvers do
	local rand = math.random(#rpEmotes)
	PlayLoopingSplitBodyAnim(silvers[i], rpEmotes[rand] )
end
